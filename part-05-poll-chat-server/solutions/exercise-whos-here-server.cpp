#include <fcntl.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <csignal>
#include <exception>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "framing.h"
#include "socket.h"

constexpr std::size_t maxClients{100};
constexpr std::size_t maxName{20};
constexpr std::size_t maxText{1000};
constexpr std::size_t maxWaiting{256 * 1024};  // Unsent bytes for each client

struct Client {
    explicit Client(Socket connection) : socket{std::move(connection)} {}

    Socket socket;
    std::string name{};      // Empty until the first message arrives
    std::string incoming{};  // Received, but not yet a whole message
    std::string outgoing{};  // Waiting to be sent
    bool leaving{false};
};

// The signal handler writes here to wake the server up.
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

// Did the call fail only because it would have had to wait?
bool wouldWait() {
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR;
}

// Control characters could play tricks on other people's terminals.
std::string clean(std::string text) {
    std::ranges::replace_if(
        text, [](unsigned char c) { return c < 32 || c == 127; }, '?');
    return text;
}

// Adds a line to what each person is waiting to receive. Sends nothing yet.
void tellEveryone(std::vector<Client>& clients, const std::string& line) {
    std::cout << line << std::endl;
    const std::string packet{encode(line)};
    for (Client& client : clients) {
        if (client.name.empty() || client.leaving) {
            continue;
        }
        if (client.outgoing.size() + packet.size() > maxWaiting) {
            client.leaving = true;  // Too slow: it isn't reading.
        } else {
            client.outgoing += packet;
        }
    }
}

bool isTaken(const std::vector<Client>& clients, const std::string& name) {
    return std::ranges::any_of(clients,
                               [&name](const Client& client) { return client.name == name; });
}

void handleMessage(std::vector<Client>& clients, Client& client, const std::string& text) {
    if (!client.name.empty()) {
        if (text == "/who") {
            std::string people{"Here now:"};
            for (const Client& other : clients) {
                if (!other.name.empty()) {
                    people += " " + other.name;
                }
            }
            client.outgoing += encode(people);
        } else {
            tellEveryone(clients, client.name + ": " + clean(text));
        }
    } else if (text.empty() || text.size() > maxName || isTaken(clients, clean(text))) {
        client.leaving = true;
    } else {
        client.name = clean(text);
        tellEveryone(clients, "* " + client.name + " joined");
    }
}

void readFrom(std::vector<Client>& clients, Client& client) {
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
        while (!client.leaving) {
            const std::optional<std::string> message{takeMessage(client.incoming, maxText)};
            if (!message) {
                break;
            }
            handleMessage(clients, client, *message);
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

void takeNewClient(std::vector<Client>& clients, const Socket& listener) {
    try {
        Socket connection{acceptClient(listener)};
        makeNonBlocking(connection);
        if (clients.size() < maxClients) {
            clients.emplace_back(std::move(connection));
        }
    } catch (const std::exception& error) {
        std::cerr << "Couldn't take a client: " << error.what() << "\n";
    }
}

void removeLeaving(std::vector<Client>& clients) {
    std::vector<std::string> names{};
    for (const Client& client : clients) {
        if (client.leaving && !client.name.empty()) {
            names.push_back(client.name);
        }
    }
    std::erase_if(clients, [](const Client& client) { return client.leaving; });
    for (const std::string& name : names) {
        tellEveryone(clients, "* " + name + " left");
    }
}

void run(const Socket& listener, const Socket& wakeReader) {
    std::vector<Client> clients{};
    while (true) {
        // 1. List everything we're waiting for.
        std::vector<pollfd> watched{};
        watched.push_back({wakeReader.descriptor(), POLLIN, 0});
        watched.push_back({listener.descriptor(), POLLIN, 0});
        for (const Client& client : clients) {
            const bool hasOutput{!client.outgoing.empty()};
            watched.push_back({client.socket.descriptor(),
                               static_cast<short>(hasOutput ? POLLIN | POLLOUT : POLLIN), 0});
        }

        // 2. Sleep until at least one of them is ready.
        if (poll(watched.data(), static_cast<nfds_t>(watched.size()), -1) == -1) {
            if (errno == EINTR) {
                continue;
            }
            throw std::system_error{errno, std::generic_category(), "poll"};
        }

        // 3. Deal with the ones that are.
        if (watched[0].revents != 0) {
            return;  // Ctrl+C
        }
        for (std::size_t i{0}; i < clients.size(); ++i) {
            const short ready{watched[i + 2].revents};
            if ((ready & POLLOUT) != 0) {
                writeTo(clients[i]);
            }
            if ((ready & (POLLIN | POLLHUP | POLLERR)) != 0) {
                readFrom(clients, clients[i]);
            }
        }
        if ((watched[1].revents & POLLIN) != 0) {
            takeNewClient(clients, listener);
        }
        removeLeaving(clients);
    }
}

int main() {
    std::signal(SIGPIPE, SIG_IGN);

    try {
        // Whatever goes into one end of a pipe comes out of the other.
        std::array<int, 2> ends{};
        if (pipe(ends.data()) == -1) {
            throw std::system_error{errno, std::generic_category(), "pipe"};
        }
        const Socket wakeReader{ends[0]};  // Our class can own any descriptor
        const Socket writer{ends[1]};
        wakeWriter = writer.descriptor();
        std::signal(SIGINT, onStopSignal);
        std::signal(SIGTERM, onStopSignal);

        const Socket listener{listenOn("5050")};
        makeNonBlocking(listener);
        std::cout << "Chat server on port 5050. Press Ctrl+C to stop." << std::endl;
        run(listener, wakeReader);
        std::cout << "Stopped." << std::endl;
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
