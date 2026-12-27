#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <csignal>
#include <exception>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <system_error>
#include <unordered_map>
#include <utility>
#include <vector>

#include "framing.h"
#include "poller.h"
#include "socket.h"

constexpr std::size_t maxClients{10000};
constexpr std::size_t maxText{1000};
constexpr std::size_t pauseAbove{64 * 1024};  // Unsent bytes for one client

struct Client {
    explicit Client(Socket connection) : socket{std::move(connection)} {}

    Socket socket;
    std::string incoming{};
    std::string outgoing{};
    bool reading{true};   // What the poller is watching for now
    bool writing{false};
    bool leaving{false};
};

int wakeWriter{-1};

extern "C" void onStopSignal(int) {
    const int savedError{errno};
    const char byte{1};
    [[maybe_unused]] const ssize_t written{write(wakeWriter, &byte, 1)};
    errno = savedError;
}

void makeNonBlocking(const Socket& socket) {
    const int flags{fcntl(socket.descriptor(), F_GETFL)};
    if (flags == -1 || fcntl(socket.descriptor(), F_SETFL, flags | O_NONBLOCK) == -1) {
        throw std::system_error{errno, std::generic_category(), "fcntl"};
    }
}

bool wouldWait() {
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR;
}

void readFrom(Client& client) {
    std::array<char, 4096> buffer{};
    const ssize_t received{recv(client.socket.descriptor(), buffer.data(), buffer.size(), 0)};
    if (received == -1 && wouldWait()) {
        return;
    }
    if (received <= 0) {
        client.leaving = true;
        return;
    }
    client.incoming.append(buffer.data(), static_cast<std::size_t>(received));
    try {
        while (const std::optional<std::string> message{takeMessage(client.incoming, maxText)}) {
            client.outgoing += encode("You said: " + *message);
        }
    } catch (const std::length_error&) {
        client.leaving = true;
    }
}

void writeTo(Client& client) {
    const ssize_t sent{send(client.socket.descriptor(), client.outgoing.data(),
                            client.outgoing.size(), 0)};
    if (sent >= 0) {
        client.outgoing.erase(0, static_cast<std::size_t>(sent));
    } else if (!wouldWait()) {
        client.leaving = true;
    }
}

class Server {
public:
    Server(const Socket& listener, const Socket& wakeReader)
        : listener_{listener}, wakeReader_{wakeReader} {
        poller_.add(listener_);
        poller_.add(wakeReader_);
    }

    void run() {
        while (true) {
            std::vector<int> leaving{};
            for (const Event& event : poller_.wait()) {
                if (event.descriptor == wakeReader_.descriptor()) {
                    return;  // Ctrl+C
                }
                if (event.descriptor == listener_.descriptor()) {
                    takeNewClient();
                } else if (Client& client{clients_.at(event.descriptor)}; !client.leaving) {
                    handle(client, event);
                    if (client.leaving) {
                        leaving.push_back(event.descriptor);
                    }
                }
            }
            remove(leaving);
        }
    }

private:
    void handle(Client& client, const Event& event) {
        if (event.readable) {
            readFrom(client);
        }
        if (!client.leaving && !client.outgoing.empty()) {
            writeTo(client);  // There's usually room, so try at once
        }

        // Tell the poller only if something has changed.
        const bool wantsRead{client.outgoing.size() < pauseAbove};
        const bool wantsWrite{!client.outgoing.empty()};
        if (wantsRead != client.reading || wantsWrite != client.writing) {
            poller_.change(client.socket, wantsRead, wantsWrite);
            client.reading = wantsRead;
            client.writing = wantsWrite;
        }
    }

    void takeNewClient() {
        try {
            Socket connection{acceptClient(listener_)};
            makeNonBlocking(connection);
            poller_.add(connection);
            const int id{connection.descriptor()};
            clients_.emplace(id, std::move(connection));
        } catch (const std::system_error& error) {
            const int code{error.code().value()};
            if (code == EAGAIN || code == EWOULDBLOCK || code == ECONNABORTED) {
                return;  // That client has already gone.
            }
            std::cerr << "Couldn't take a client: " << error.what() << "\n";
            acceptMore(clients_.empty());
            return;
        }
        acceptMore(clients_.size() < maxClients);
    }

    void remove(const std::vector<int>& leaving) {
        for (const int id : leaving) {
            clients_.erase(id);  // Closing a socket also stops the watching
        }
        if (!leaving.empty()) {
            acceptMore(true);
        }
    }

    // When we're full, new clients wait in the operating system's queue.
    void acceptMore(bool wanted) {
        if (wanted != accepting_) {
            poller_.change(listener_, wanted, false);
            accepting_ = wanted;
        }
    }

    const Socket& listener_;
    const Socket& wakeReader_;
    Poller poller_{};
    std::unordered_map<int, Client> clients_{};
    bool accepting_{true};
};

int main() {
    std::signal(SIGPIPE, SIG_IGN);

    try {
        std::array<int, 2> ends{};
        if (pipe(ends.data()) == -1) {
            throw std::system_error{errno, std::generic_category(), "pipe"};
        }
        const Socket wakeReader{ends[0]};
        const Socket writer{ends[1]};
        wakeWriter = writer.descriptor();
        std::signal(SIGINT, onStopSignal);
        std::signal(SIGTERM, onStopSignal);

        const Socket listener{listenOn("5050")};
        makeNonBlocking(listener);
        std::cout << "Waiting on port 5050. Press Ctrl+C to stop." << std::endl;
        Server server{listener, wakeReader};
        server.run();
        std::cout << "Stopped." << std::endl;
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
