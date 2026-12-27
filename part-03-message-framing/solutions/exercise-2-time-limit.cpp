#include <sys/socket.h>
#include <sys/time.h>

#include <cerrno>
#include <csignal>
#include <exception>
#include <iostream>
#include <optional>
#include <string>
#include <system_error>

#include "message.h"
#include "socket.h"

// Makes recv fail if nothing arrives for this many seconds.
void setReceiveTimeout(const Socket& socket, int seconds) {
    timeval limit{};
    limit.tv_sec = seconds;
    if (setsockopt(socket.descriptor(), SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof(limit)) == -1) {
        throw std::system_error{errno, std::generic_category(), "setsockopt"};
    }
}

// Answers each message until the client leaves.
void serve(const Socket& client) {
    while (const std::optional<std::string> message{receiveMessage(client)}) {
        std::cout << "Received " << message->size() << " bytes" << std::endl;
        sendMessage(client, "You said: " + *message);
    }
    std::cout << "The client left." << std::endl;
}

int main() {
    std::signal(SIGPIPE, SIG_IGN);

    try {
        const Socket listener{listenOn("5050")};
        std::cout << "Waiting on port 5050..." << std::endl;

        while (true) {
            const Socket client{acceptClient(listener)};
            try {
                setReceiveTimeout(client, 10);
                serve(client);
            } catch (const std::exception& error) {
                std::cerr << "Dropped a client: " << error.what() << std::endl;
            }
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
