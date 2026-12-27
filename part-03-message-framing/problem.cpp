#include <sys/socket.h>

#include <array>
#include <chrono>
#include <iostream>
#include <string>
#include <thread>

#include "socket.h"

int main() {
    const Socket listener{listenOn("5050")};
    const Socket sender{connectTo("127.0.0.1", "5050")};
    const Socket receiver{acceptClient(listener)};

    // Three separate messages...
    sendAll(sender, "Hello");
    sendAll(sender, "How are you?");
    sendAll(sender, "Bye");
    std::this_thread::sleep_for(std::chrono::milliseconds{100});

    // ...and one read.
    std::array<char, 1024> buffer{};
    const ssize_t received{recv(receiver.descriptor(), buffer.data(), buffer.size(), 0)};
    if (received > 0) {
        std::cout << "Got: " << std::string(buffer.data(), static_cast<std::size_t>(received)) << "\n";
    }
    return 0;
}
