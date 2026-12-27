#include <csignal>
#include <exception>
#include <iostream>

#include "socket.h"

int main() {
    // If a client leaves early, make send fail instead of ending the program.
    std::signal(SIGPIPE, SIG_IGN);

    try {
        const Socket listener{listenOn("5050")};
        std::cout << "Waiting on port 5050..." << std::endl;

        while (true) {
            const Socket client{acceptClient(listener)};
            std::cout << "A client connected." << std::endl;
            try {
                sendAll(client, "Hello from the server!\n");
            } catch (const std::exception& error) {
                std::cerr << "Lost a client: " << error.what() << "\n";
            }
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
