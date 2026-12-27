#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <exception>
#include <iostream>
#include <optional>
#include <string>
#include <system_error>

#include "framing.h"
#include "socket.h"

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: ./client NAME\n";
        return 1;
    }

    try {
        const Socket server{connectTo("localhost", "5050")};
        sendAll(server, encode(argv[1]));

        std::string typed{};     // From the keyboard, until Enter
        std::string incoming{};  // From the server
        std::array<char, 4096> buffer{};
        while (true) {
            std::array<pollfd, 2> watched{{{STDIN_FILENO, POLLIN, 0},
                                           {server.descriptor(), POLLIN, 0}}};
            if (poll(watched.data(), static_cast<nfds_t>(watched.size()), -1) == -1) {
                if (errno == EINTR) {
                    continue;
                }
                throw std::system_error{errno, std::generic_category(), "poll"};
            }

            if (watched[1].revents != 0) {
                const ssize_t received{recv(server.descriptor(), buffer.data(), buffer.size(), 0)};
                if (received <= 0) {
                    std::cout << "The server has gone.\n";
                    return 0;
                }
                incoming.append(buffer.data(), static_cast<std::size_t>(received));
                while (const std::optional<std::string> line{takeMessage(incoming, 2000)}) {
                    std::cout << *line << std::endl;
                }
            }

            if (watched[0].revents != 0) {
                const ssize_t count{read(STDIN_FILENO, buffer.data(), buffer.size())};
                if (count <= 0) {
                    return 0;  // Ctrl+D
                }
                typed.append(buffer.data(), static_cast<std::size_t>(count));
                for (std::size_t end{typed.find('\n')}; end != std::string::npos;
                     end = typed.find('\n')) {
                    sendAll(server, encode(typed.substr(0, end)));
                    typed.erase(0, end + 1);
                }
            }
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
