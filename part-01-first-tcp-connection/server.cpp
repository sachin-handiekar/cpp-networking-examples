#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstdio>
#include <iostream>
#include <string>

int main() {
    // 1. Ask the operating system for a socket.
    const int listener{socket(AF_INET, SOCK_STREAM, 0)};
    if (listener == -1) {
        std::perror("socket");
        return 1;
    }

    // Lets us restart the server without waiting for the port.
    const int yes{1};
    if (setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) == -1) {
        std::perror("setsockopt");
        close(listener);
        return 1;
    }

    // 2. Choose the address and port: this computer only, port 5050.
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(5050);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(listener, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) == -1) {
        std::perror("bind");
        close(listener);
        return 1;
    }

    // 3. Start listening for connections.
    if (listen(listener, 16) == -1) {
        std::perror("listen");
        close(listener);
        return 1;
    }
    std::cout << "Waiting on port 5050..." << std::endl;

    // 4. Wait for one client. This gives us a second socket.
    const int client{accept(listener, nullptr, nullptr)};
    if (client == -1) {
        std::perror("accept");
        close(listener);
        return 1;
    }
    std::cout << "A client connected." << std::endl;

    // 5. Send a message, then hang up.
    const std::string message{"Hello from the server!\n"};
    if (send(client, message.data(), message.size(), 0) == -1) {
        std::perror("send");
    }

    close(client);
    close(listener);
    return 0;
}
