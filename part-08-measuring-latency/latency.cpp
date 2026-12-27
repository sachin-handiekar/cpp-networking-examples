#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>

#include <array>
#include <cerrno>
#include <cstddef>
#include <exception>
#include <iostream>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>

#include "socket.h"
#include "timing.h"

// Fills the whole buffer. With spin, it never sleeps: it asks again and again.
// Returns false if the other side has finished.
bool receiveExactly(const Socket& socket, std::span<char> buffer, bool spin) {
    while (!buffer.empty()) {
        const ssize_t received{
            recv(socket.descriptor(), buffer.data(), buffer.size(), spin ? MSG_DONTWAIT : 0)};
        if (received == 0) {
            return false;
        }
        if (received == -1) {
            if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK) {
                continue;
            }
            throw std::system_error{errno, std::generic_category(), "recv"};
        }
        buffer = buffer.subspan(static_cast<std::size_t>(received));
    }
    return true;
}

void setNoDelay(const Socket& socket) {
    const int yes{1};
    if (setsockopt(socket.descriptor(), IPPROTO_TCP, TCP_NODELAY, &yes, sizeof(yes)) == -1) {
        throw std::system_error{errno, std::generic_category(), "TCP_NODELAY"};
    }
}

struct Options {
    bool twoSends{false};  // Send the message in two parts
    bool noDelay{false};   // Turn on TCP_NODELAY
    bool spin{false};      // Never sleep while waiting
};

// Sends 32 bytes there and back, many times.
void test(const std::string& name, int runs, const Options& options) {
    const Socket listener{listenOn("5050")};
    const Socket client{connectTo("127.0.0.1", "5050")};
    const Socket server{acceptClient(listener)};
    if (options.noDelay) {
        setNoDelay(client);
        setNoDelay(server);
    }

    const std::jthread echo{[&]() {
        std::array<char, 32> message{};
        while (receiveExactly(server, message, options.spin)) {
            sendAll(server, {message.data(), message.size()});
        }
    }};

    const std::array<char, 32> message{};
    std::array<char, 32> reply{};
    report(name, measure(runs, [&]() {
               const std::string_view data{message.data(), message.size()};
               if (options.twoSends) {
                   sendAll(client, data.substr(0, 4));
                   sendAll(client, data.substr(4));
               } else {
                   sendAll(client, data);
               }
               if (!receiveExactly(client, reply, options.spin)) {
                   throw std::runtime_error{"The server left"};
               }
           }));
    shutdown(client.descriptor(), SHUT_RDWR);  // Lets the echo thread finish
}

int main() {
    try {
        printHeading();
        test("one send", 50000, {});
        test("two sends", 200, {.twoSends = true});
        test("  with NODELAY", 50000, {.twoSends = true, .noDelay = true});
        test("spinning", 50000, {.noDelay = true, .spin = true});
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
