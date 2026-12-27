#include <chrono>
#include <thread>
#include <vector>

#include "timing.h"

using Clock = std::chrono::steady_clock;

double microsecondsSince(Clock::time_point start) {
    return std::chrono::duration<double, std::micro>(Clock::now() - start).count();
}

// A pretend server. It's quick, except for one long pause.
void handleRequest(int number) {
    if (number == 500) {
        std::this_thread::sleep_for(std::chrono::milliseconds{100});
    }
}

int main() {
    constexpr std::chrono::milliseconds gap{1};  // One request each millisecond
    std::vector<double> fromSending{};
    std::vector<double> fromSchedule{};

    const auto start{Clock::now()};
    for (int number{0}; number < 1000; ++number) {
        const auto planned{start + number * gap};
        std::this_thread::sleep_until(planned);  // Returns at once if we're late
        const auto sent{Clock::now()};
        handleRequest(number);
        fromSending.push_back(microsecondsSince(sent));
        fromSchedule.push_back(microsecondsSince(planned));
    }

    printHeading();
    report("from sending", fromSending);
    report("from schedule", fromSchedule);
    return 0;
}
