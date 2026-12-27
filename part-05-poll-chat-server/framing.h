#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

// Puts a 4-byte length in front of the text.
std::string encode(std::string_view text);

// Takes one whole message from the front of the buffer, if there is one.
// Throws if the message claims to be longer than the limit.
std::optional<std::string> takeMessage(std::string& buffer, std::size_t limit);
