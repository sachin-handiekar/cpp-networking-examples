#include <csignal>
#include <exception>
#include <iostream>
#include <optional>
#include <string>

#include "message.h"
#include "socket.h"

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
