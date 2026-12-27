#include <sys/socket.h>
#include <sys/time.h>

#include <array>
#include <chrono>
#include <cstdint>
#include <exception>
#include <iostream>
#include <string>
#include <thread>

#include "udp.h"

constexpr std::uint32_t packetCount{100000};

int main() {
    try {
        const Socket receiver{udpServer(5050)};
        const Socket sender{udpClient(5050)};

        // Stop receiving after half a second of silence.
        timeval limit{};
        limit.tv_usec = 500000;
        setsockopt(receiver.descriptor(), SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof(limit));

        std::uint32_t received{0};
        std::uint32_t outOfOrder{0};
        std::jthread receiving{[&]() {
            std::array<char, 1500> buffer{};
            std::uint32_t highest{0};
            while (true) {
                const ssize_t size{recv(receiver.descriptor(), buffer.data(), buffer.size(), 0)};
                if (size == -1) {
                    return;
                }
                const auto packet{decode({buffer.data(), static_cast<std::size_t>(size)})};
                if (!packet) {
                    continue;
                }
                ++received;
                if (packet->number < highest) {
                    ++outOfOrder;
                } else {
                    highest = packet->number;
                }
                // Pretend to do a little work with each one.
                const auto until{std::chrono::steady_clock::now() + std::chrono::microseconds{20}};
                while (std::chrono::steady_clock::now() < until) {
                }
            }
        }};

        const std::string text(1000, 'x');
        std::uint32_t accepted{0};
        for (std::uint32_t number{1}; number <= packetCount; ++number) {
            // Leave a gap, so that the receiver can keep up.
            const auto next{std::chrono::steady_clock::now() + std::chrono::microseconds{40}};
            while (std::chrono::steady_clock::now() < next) {
            }
            const std::string packet{encode(number, text)};
            if (send(sender.descriptor(), packet.data(), packet.size(), 0) != -1) {
                ++accepted;
            }
        }
        receiving.join();

        std::cout << "send reported success for " << accepted << "\n"
                  << "received:     " << received << "\n"
                  << "lost:         " << accepted - received << "\n"
                  << "out of order: " << outOfOrder << "\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
