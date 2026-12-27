#include <sys/socket.h>

#include <array>
#include <cerrno>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <system_error>

#include "socket.h"

class LineReader {
public:
    explicit LineReader(const Socket& socket) : socket_{socket} {}

    // Returns the next line without its '\n', or nothing at the end.
    std::optional<std::string> next() {
        while (true) {
            const std::size_t end{waiting_.find('\n')};
            if (end != std::string::npos) {
                const std::string line{waiting_.substr(0, end)};
                waiting_.erase(0, end + 1);
                return line;
            }
            if (waiting_.size() > maxLine) {
                throw std::length_error{"Line too long"};
            }

            std::array<char, 1024> buffer{};
            const ssize_t received{recv(socket_.descriptor(), buffer.data(), buffer.size(), 0)};
            if (received == 0) {
                return std::nullopt;
            }
            if (received == -1) {
                if (errno == EINTR) {
                    continue;
                }
                throw std::system_error{errno, std::generic_category(), "recv"};
            }
            waiting_.append(buffer.data(), static_cast<std::size_t>(received));
        }
    }

private:
    static constexpr std::size_t maxLine{4096};
    const Socket& socket_;   // Must outlive this reader
    std::string waiting_{};  // Bytes we've read, but not used yet
};

int main() {
    try {
        const Socket listener{listenOn("5050")};
        const Socket client{acceptClient(listener)};
        LineReader reader{client};
        while (const std::optional<std::string> line{reader.next()}) {
            std::cout << "[" << *line << "]\n";
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
