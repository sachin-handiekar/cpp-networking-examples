#include <pthread.h>
#include <sys/socket.h>

#include <sys/time.h>
#include <atomic>
#include <cerrno>
#include <system_error>
#include <chrono>
#include <csignal>
#include <exception>
#include <functional>
#include <iostream>
#include <list>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>

#include "message.h"
#include "socket.h"

constexpr std::size_t maxClients{100};

std::atomic<long long> messageCount{0};

// Gives up on a client that sends nothing, or reads nothing, for this long.
void setTimeouts(const Socket& socket, int seconds) {
    timeval limit{};
    limit.tv_sec = seconds;
    for (const int option : {SO_RCVTIMEO, SO_SNDTIMEO}) {
        if (setsockopt(socket.descriptor(), SOL_SOCKET, option, &limit, sizeof(limit)) == -1) {
            throw std::system_error{errno, std::generic_category(), "setsockopt"};
        }
    }
}

// Prints one whole line at a time, whichever thread calls it.
void log(const std::string& text) {
    static std::mutex mutex{};
    const std::lock_guard lock{mutex};
    std::cout << text << std::endl;
}

// One connected client, and the thread that serves it.
struct Client {
    explicit Client(Socket connection) : socket{std::move(connection)} {}

    Socket socket;
    std::atomic<bool> finished{false};
    std::jthread thread{};  // Last, so it's joined before the socket closes
};

// Runs in the client's own thread.
void serve(Client& client) {
    try {
        setTimeouts(client.socket, 30);
        while (const std::optional<std::string> message{receiveMessage(client.socket)}) {
            ++messageCount;
            if (*message == "/stats") {
                sendMessage(client.socket, "Messages so far: " + std::to_string(messageCount));
            } else {
                sendMessage(client.socket, "You said: " + *message);
            }
        }
        log("A client left.");
    } catch (const std::exception& error) {
        log(std::string{"Dropped a client: "} + error.what());
    }
    shutdown(client.socket.descriptor(), SHUT_RDWR);  // Hang up now
    client.finished = true;
}

// Accepts clients until stopping is true, then says goodbye to all of them.
void acceptClients(const Socket& listener, const std::atomic<bool>& stopping) {
    std::list<Client> clients{};
    while (!stopping) {
        try {
            Socket connection{acceptClient(listener)};
            clients.remove_if([](const Client& client) { return client.finished.load(); });
            if (stopping) {
                break;
            }
            if (clients.size() >= maxClients) {
                log("Full, so a client was turned away.");
                continue;  // connection closes itself here
            }
            Client& client{clients.emplace_back(std::move(connection))};
            try {
                client.thread = std::jthread{serve, std::ref(client)};
            } catch (...) {
                clients.pop_back();  // It has no thread, so forget it
                throw;
            }
            log("Clients: " + std::to_string(clients.size()));
        } catch (const std::exception& error) {
            log(std::string{"Couldn't take a client: "} + error.what());
            std::this_thread::sleep_for(std::chrono::milliseconds{100});
        }
    }

    for (const Client& client : clients) {
        shutdown(client.socket.descriptor(), SHUT_RDWR);  // Wakes its thread
    }
}  // Destroying the list joins every thread

int main() {
    std::signal(SIGPIPE, SIG_IGN);

    // Keep Ctrl+C for the sigwait below. New threads inherit this.
    sigset_t signals{};
    sigemptyset(&signals);
    sigaddset(&signals, SIGINT);
    sigaddset(&signals, SIGTERM);
    pthread_sigmask(SIG_BLOCK, &signals, nullptr);

    try {
        const Socket listener{listenOn("5050")};
        std::atomic<bool> stopping{false};
        std::jthread accepting{acceptClients, std::cref(listener), std::cref(stopping)};
        log("Waiting on port 5050. Press Ctrl+C to stop.");

        int signal{0};
        sigwait(&signals, &signal);  // Sleeps until Ctrl+C

        log("Stopping...");
        stopping = true;
        try {
            const Socket wake{connectTo("127.0.0.1", "5050")};  // Wakes accept
        } catch (const std::exception&) {
            // Nothing to do: the accepting thread will see stopping anyway.
        }
        accepting.join();
        log("Stopped.");
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
