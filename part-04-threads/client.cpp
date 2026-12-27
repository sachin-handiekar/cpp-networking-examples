#include <exception>
#include <iostream>
#include <optional>
#include <string>

#include "message.h"
#include "socket.h"

int main() {
    try {
        const Socket server{connectTo("localhost", "5050")};

        std::string line{};
        while (std::cout << "> " && std::getline(std::cin, line)) {
            sendMessage(server, line);
            const std::optional<std::string> reply{receiveMessage(server)};
            if (!reply) {
                std::cerr << "The server left.\n";
                return 1;
            }
            std::cout << *reply << "\n";
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
