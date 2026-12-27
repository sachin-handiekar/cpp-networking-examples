#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

// Runs work many times, and returns how long each run took, in microseconds.
template <typename Work>
std::vector<double> measure(int runs, Work work) {
    for (int i{0}; i < runs / 10; ++i) {
        work();  // Warm up first, and don't count these
    }
    std::vector<double> times{};
    times.reserve(static_cast<std::size_t>(runs));
    for (int i{0}; i < runs; ++i) {
        const auto start{std::chrono::steady_clock::now()};
        work();
        const std::chrono::duration<double, std::micro> taken{std::chrono::steady_clock::now() - start};
        times.push_back(taken.count());
    }
    return times;
}

// The value that this fraction of the times is at or below. Needs sorted times.
inline double percentile(const std::vector<double>& sorted, double fraction) {
    return sorted[static_cast<std::size_t>(fraction * static_cast<double>(sorted.size() - 1))];
}

inline void report(const std::string& name, std::vector<double> times) {
    std::sort(times.begin(), times.end());
    double total{0.0};
    for (const double time : times) {
        total += time;
    }
    std::cout << std::fixed << std::setprecision(1) << std::left << std::setw(16) << name << std::right;
    for (const double value : {total / static_cast<double>(times.size()), percentile(times, 0.5),
                               percentile(times, 0.99), percentile(times, 0.999), times.back()}) {
        std::cout << std::setw(10) << value;
    }
    std::cout << "\n";
}

inline void printHeading() {
    std::cout << "microseconds       average    median       99%     99.9%   slowest\n";
}
