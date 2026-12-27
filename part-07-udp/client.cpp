#include <sys/socket.h>
#include <sys/time.h>

#include <array>
#include <cerrno>
#include <cstdint>
#include <exception>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

#include "udp.h"

constexpr int maxTries{5};

void setReceiveTimeout(const Socket& socket, int milliseconds) {
    timeval limit{};
    limit.tv_sec = milliseconds / 1000;
    limit.tv_usec = milliseconds % 1000 * 1000;
    if (setsockopt(socket.descriptor(), SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof(limit)) == -1) {
        throw std::system_error{errno, std::generic_category(), "setsockopt"};
    }
}

// Waits for the reply with this number. Returns nothing if time runs out.
std::optional<std::string> waitForReply(const Socket& server, std::uint32_t number) {
    std::array<char, 1500> buffer{};
    while (true) {
        const ssize_t received{recv(server.descriptor(), buffer.data(), buffer.size(), 0)};
        if (received == -1) {
            if (errno == EINTR) {
                continue;
            }
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                return std::nullopt;  // Nothing came in time
            }
            throw std::system_error{errno, std::generic_category(), "recv"};
        }
        const std::optional<Packet> reply{
            decode(std::string_view{buffer.data(), static_cast<std::size_t>(received)})};
        if (reply && reply->number == number) {
            return reply->text;
        }
        // Otherwise it's a late reply to an earlier request, so keep waiting.
    }
}

std::optional<std::string> ask(const Socket& server, std::uint32_t number, const std::string& text) {
    const std::string packet{encode(number, text)};
    for (int attempt{1}; attempt <= maxTries; ++attempt) {
        if (send(server.descriptor(), packet.data(), packet.size(), 0) == -1) {
            throw std::system_error{errno, std::generic_category(), "send"};
        }
        if (const std::optional<std::string> reply{waitForReply(server, number)}) {
            return reply;
        }
        std::cout << "No answer to " << number << " (try " << attempt << ")\n";
    }
    return std::nullopt;
}

int main() {
    try {
        const Socket server{udpClient(5050)};
        setReceiveTimeout(server, 200);

        for (std::uint32_t number{1}; number <= 5; ++number) {
            const std::optional<std::string> reply{
                ask(server, number, "message " + std::to_string(number))};
            std::cout << (reply ? *reply : "Gave up.") << "\n";
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
