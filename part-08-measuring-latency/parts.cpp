#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <iostream>
#include <thread>
#include <vector>

#include "timing.h"

int main() {
    // 1. Two threads that share a variable. The operating system isn't involved.
    std::atomic<int> turn{0};
    std::atomic<bool> stop{false};
    std::jthread other{[&]() {
        while (!stop) {
            if (turn.load(std::memory_order_acquire) == 1) {
                turn.store(0, std::memory_order_release);
            }
        }
    }};
    constexpr int batch{100};
    const auto perRun{[](std::vector<double> times) {
        for (double& time : times) {
            time = time * 1000 / batch;  // Nanoseconds for one
        }
        std::sort(times.begin(), times.end());
        return percentile(times, 0.5);
    }};
    const double shared{perRun(measure(2000, [&]() {
        for (int i{0}; i < batch; ++i) {
            turn.store(1, std::memory_order_release);
            while (turn.load(std::memory_order_acquire) != 0) {
            }
        }
    }))};
    stop = true;
    other.join();

    // 2. The smallest possible trip into the operating system.
    const double call{perRun(measure(2000, []() {
        for (int i{0}; i < batch; ++i) {
            [[maybe_unused]] const pid_t parent{getppid()};
        }
    }))};

    // 3. Copying 32 bytes into and out of a socket, on one thread.
    std::array<int, 2> pair{};
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, pair.data()) == -1) {
        return 1;
    }
    std::array<char, 32> data{};
    const double copy{perRun(measure(2000, [&]() {
        for (int i{0}; i < batch; ++i) {
            if (send(pair[0], data.data(), data.size(), 0) == -1 ||
                recv(pair[1], data.data(), data.size(), 0) == -1) {
                return;
            }
        }
    }))};
    close(pair[0]);
    close(pair[1]);

    std::cout << "there and back in shared memory: " << shared << " ns\n"
              << "one system call:                 " << call << " ns\n"
              << "send and recv, without waiting:  " << copy << " ns\n";
    return 0;
}
