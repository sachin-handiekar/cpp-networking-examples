#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "socket.h"

// The longest message we accept: 1 MiB.
inline constexpr std::uint32_t maxMessageSize{1024 * 1024};

// Sends the length as 4 bytes, then the message.
void sendMessage(const Socket& socket, std::string_view message);

// Reads one whole message. Returns nothing if the other side has finished.
std::optional<std::string> receiveMessage(const Socket& socket);
