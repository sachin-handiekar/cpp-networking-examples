#include <poll.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <iostream>
#include <vector>

#include "poller.h"

// The median time for one call, in microseconds.
template <typename Work>
double medianMicroseconds(Work work) {
    std::vector<double> times{};
    for (int i{0}; i < 2001; ++i) {
        const auto start{std::chrono::steady_clock::now()};
        work();
        const std::chrono::duration<double, std::micro> taken{std::chrono::steady_clock::now() - start};
        times.push_back(taken.count());
    }
    std::sort(times.begin(), times.end());
    return times[times.size() / 2];
}

int main() {
    // Allow this program to open enough sockets.
    rlimit limit{};
    getrlimit(RLIMIT_NOFILE, &limit);
    limit.rlim_cur = std::min<rlim_t>(limit.rlim_max, 24000);
    setrlimit(RLIMIT_NOFILE, &limit);

    for (const std::size_t count : {10U, 100U, 1000U, 10000U}) {
        std::vector<Socket> sockets{};
        std::vector<pollfd> watched{};
        Poller poller{};
        for (std::size_t i{0}; i < count; ++i) {
            std::array<int, 2> pair{};
            if (socketpair(AF_UNIX, SOCK_STREAM, 0, pair.data()) == -1) {
                std::cerr << "Couldn't open enough sockets\n";
                return 1;
            }
            sockets.emplace_back(pair[0]);
            sockets.emplace_back(pair[1]);
            watched.push_back({pair[0], POLLIN, 0});
            poller.add(sockets[sockets.size() - 2]);
        }

        // Only one of them has something to say.
        const char byte{'x'};
        if (write(sockets.back().descriptor(), &byte, 1) != 1) {
            return 1;
        }
        const double pollTime{medianMicroseconds(
            [&]() { poll(watched.data(), static_cast<nfds_t>(watched.size()), -1); })};
        const double pollerTime{medianMicroseconds([&]() { poller.wait(); })};
        std::cout << count << " sockets: poll " << pollTime << " us, poller " << pollerTime << " us\n";
    }
    return 0;
}
