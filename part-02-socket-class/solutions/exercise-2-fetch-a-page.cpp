#include <exception>
#include <iostream>

#include "socket.h"

int main() {
    try {
        const Socket server{connectTo("example.com", "80")};
        sendAll(server, "GET / HTTP/1.0\r\nHost: example.com\r\n\r\n");
        std::cout << receiveAll(server);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
