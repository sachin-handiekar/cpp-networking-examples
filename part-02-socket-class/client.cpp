#include <exception>
#include <iostream>

#include "socket.h"

int main() {
    try {
        const Socket server{connectTo("localhost", "5050")};
        std::cout << receiveAll(server);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
