#include <netinet/in.h>
#include <sys/socket.h>

#include <array>
#include <cstdio>
#include <exception>
#include <iostream>
#include <optional>
#include <random>
#include <string_view>

#include "udp.h"

int main() {
    try {
        const Socket server{udpServer(5050)};
        std::cout << "Waiting for packets on port 5050..." << std::endl;

        std::mt19937 random{std::random_device{}()};
        std::uniform_int_distribution<int> percent{1, 100};

        std::array<char, 1500> buffer{};
        while (true) {
            // One call gives one whole packet, and says who sent it.
            sockaddr_in sender{};
            socklen_t senderSize{sizeof(sender)};
            const ssize_t received{recvfrom(server.descriptor(), buffer.data(), buffer.size(), 0,
                                            reinterpret_cast<sockaddr*>(&sender), &senderSize)};
            if (received == -1) {
                std::perror("recvfrom");
                continue;
            }

            const std::optional<Packet> request{
                decode(std::string_view{buffer.data(), static_cast<std::size_t>(received)})};
            if (!request) {
                continue;  // Too short to be one of ours
            }
            if (percent(random) <= 30) {
                std::cout << "Pretending that packet " << request->number << " was lost" << std::endl;
                continue;
            }

            const std::string reply{encode(request->number, "You said: " + request->text)};
            if (sendto(server.descriptor(), reply.data(), reply.size(), 0,
                       reinterpret_cast<const sockaddr*>(&sender), senderSize) == -1) {
                std::perror("sendto");
            }
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
