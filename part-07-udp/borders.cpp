#include <sys/socket.h>

#include <array>
#include <iostream>

#include "udp.h"

int main() {
    const Socket receiver{udpServer(5050)};
    const Socket sender{udpClient(5050)};

    // The same three messages as in Part 3.
    for (const std::string& text : {std::string{"Hello"}, std::string{"How are you?"}, std::string{"Bye"}}) {
        send(sender.descriptor(), text.data(), text.size(), 0);
    }

    std::array<char, 1500> buffer{};
    for (int i{0}; i < 3; ++i) {
        const ssize_t received{recv(receiver.descriptor(), buffer.data(), buffer.size(), 0)};
        if (received >= 0) {
            std::cout << "Got: " << std::string(buffer.data(), static_cast<std::size_t>(received)) << "\n";
        }
    }
    return 0;
}
