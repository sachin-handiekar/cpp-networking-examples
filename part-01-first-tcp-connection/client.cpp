#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <array>
#include <cstdio>
#include <iostream>

int main() {
    // 1. Ask for a socket, just like the server.
    const int server{socket(AF_INET, SOCK_STREAM, 0)};
    if (server == -1) {
        std::perror("socket");
        return 1;
    }

    // 2. Say who to call: this computer, port 5050.
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(5050);
    if (inet_pton(AF_INET, "127.0.0.1", &address.sin_addr) != 1) {
        std::cerr << "That isn't a valid address.\n";
        close(server);
        return 1;
    }

    // 3. Connect.
    if (connect(server, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) == -1) {
        std::perror("connect");
        close(server);
        return 1;
    }

    // 4. Read until the server hangs up.
    std::array<char, 1024> buffer{};
    while (true) {
        const ssize_t received{recv(server, buffer.data(), buffer.size(), 0)};
        if (received == -1) {
            std::perror("recv");
            close(server);
            return 1;
        }
        if (received == 0) {
            break;  // The server closed the connection.
        }
        std::cout.write(buffer.data(), received);
    }

    close(server);
    return 0;
}
