#include "framing.h"

#include <cstdint>
#include <stdexcept>

std::string encode(std::string_view text) {
    const auto size{static_cast<std::uint32_t>(text.size())};
    std::string packet{};
    for (const int shift : {24, 16, 8, 0}) {
        packet.push_back(static_cast<char>(size >> shift & 0xFF));
    }
    packet.append(text);
    return packet;
}

std::optional<std::string> takeMessage(std::string& buffer, std::size_t limit) {
    if (buffer.size() < 4) {
        return std::nullopt;  // Even the length isn't complete yet.
    }
    std::uint32_t size{0};
    for (std::size_t i{0}; i < 4; ++i) {
        size = size << 8 | static_cast<unsigned char>(buffer[i]);
    }
    if (size > limit) {
        throw std::length_error{"Message too long"};
    }
    if (buffer.size() < 4 + std::size_t{size}) {
        return std::nullopt;  // The rest is still on its way.
    }
    std::string message{buffer.substr(4, size)};
    buffer.erase(0, 4 + std::size_t{size});
    return message;
}
