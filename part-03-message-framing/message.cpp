#include "message.h"

#include <sys/socket.h>

#include <array>
#include <cerrno>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <system_error>

namespace {

// Fills the buffer, unless the connection closes first. Returns how much it read.
std::size_t receiveUpTo(const Socket& socket, std::span<char> buffer) {
    std::size_t total{0};
    while (total < buffer.size()) {
        const std::span<char> rest{buffer.subspan(total)};
        const ssize_t received{recv(socket.descriptor(), rest.data(), rest.size(), 0)};
        if (received == 0) {
            break;  // The other side closed the connection.
        }
        if (received == -1) {
            if (errno == EINTR) {
                continue;
            }
            throw std::system_error{errno, std::generic_category(), "recv"};
        }
        total += static_cast<std::size_t>(received);
    }
    return total;
}

}  // namespace

void sendMessage(const Socket& socket, std::string_view message) {
    if (message.size() > maxMessageSize) {
        throw std::length_error{"Message too long to send"};
    }
    const auto size{static_cast<std::uint32_t>(message.size())};

    // The length, with the biggest byte first.
    std::string packet{};
    packet.reserve(4 + message.size());
    packet.push_back(static_cast<char>(size >> 24 & 0xFF));
    packet.push_back(static_cast<char>(size >> 16 & 0xFF));
    packet.push_back(static_cast<char>(size >> 8 & 0xFF));
    packet.push_back(static_cast<char>(size & 0xFF));
    packet.append(message);
    sendAll(socket, packet);
}

std::optional<std::string> receiveMessage(const Socket& socket) {
    // 1. Read the length: exactly 4 bytes.
    std::array<char, 4> header{};
    const std::size_t headerSize{receiveUpTo(socket, header)};
    if (headerSize == 0) {
        return std::nullopt;  // Closed between messages, which is fine.
    }
    if (headerSize < header.size()) {
        throw std::runtime_error{"Connection closed in the middle of a message"};
    }

    std::uint32_t size{0};
    for (const char byte : header) {
        size = size << 8 | static_cast<unsigned char>(byte);
    }

    // 2. Check it before using it.
    if (size > maxMessageSize) {
        throw std::length_error{"Message too long: " + std::to_string(size) + " bytes"};
    }

    // 3. Read exactly that much.
    std::string message(size, '\0');
    if (receiveUpTo(socket, message) < message.size()) {
        throw std::runtime_error{"Connection closed in the middle of a message"};
    }
    return message;
}
