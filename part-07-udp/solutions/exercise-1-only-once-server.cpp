#include <netinet/in.h>
#include <sys/socket.h>

#include <array>
#include <cstdio>
#include <exception>
#include <iostream>
#include <map>
#include <string>
#include <utility>
#include <cstdint>
#include <optional>
#include <random>
#include <string_view>

#include "udp.h"

// The last request from each client, and the answer we gave.
using ClientKey = std::pair<std::uint32_t, std::uint16_t>;  // Address and port
std::map<ClientKey, Packet> lastAnswers{};
int visits{0};

std::string answer(const sockaddr_in& sender, const Packet& request) {
    const ClientKey client{sender.sin_addr.s_addr, sender.sin_port};
    const auto last{lastAnswers.find(client)};
    if (last != lastAnswers.end() && last->second.number == request.number) {
        return last->second.text;  // Seen it before, so don't count it again
    }
    ++visits;
    const std::string text{"Visit number " + std::to_string(visits)};
    lastAnswers[client] = Packet{request.number, text};
    return text;
}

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
            const std::string reply{encode(request->number, answer(sender, *request))};
            if (percent(random) <= 30) {
                std::cout << "Pretending that reply " << request->number << " was lost" << std::endl;
                continue;
            }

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
