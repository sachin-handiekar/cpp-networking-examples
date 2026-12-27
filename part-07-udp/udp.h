#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "socket.h"

// A numbered packet: 4 bytes of number, then the text.
struct Packet {
    std::uint32_t number{0};
    std::string text{};
};

std::string encode(std::uint32_t number, std::string_view text);
std::optional<Packet> decode(std::string_view data);  // Nothing if it's too short

// A UDP socket that receives on this port, on this computer only.
Socket udpServer(std::uint16_t port);

// A UDP socket that sends to that port, on this computer.
Socket udpClient(std::uint16_t port);
