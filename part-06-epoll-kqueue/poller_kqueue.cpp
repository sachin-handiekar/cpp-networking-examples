#include <sys/event.h>

#include <array>
#include <cerrno>
#include <cstdint>
#include <system_error>

#include "poller.h"

namespace {

// kqueue watches reading and writing separately.
void control(int queue, int descriptor, bool read, bool write) {
    const auto id{static_cast<std::uintptr_t>(descriptor)};
    std::array<struct kevent, 2> requests{};
    EV_SET(&requests[0], id, EVFILT_READ, EV_ADD | (read ? EV_ENABLE : EV_DISABLE), 0, 0, nullptr);
    EV_SET(&requests[1], id, EVFILT_WRITE, EV_ADD | (write ? EV_ENABLE : EV_DISABLE), 0, 0, nullptr);
    if (kevent(queue, requests.data(), 2, nullptr, 0, nullptr) == -1) {
        throw std::system_error{errno, std::generic_category(), "kevent"};
    }
}

}  // namespace

Poller::Poller() : queue_{kqueue()} {
    if (queue_.descriptor() == -1) {
        throw std::system_error{errno, std::generic_category(), "kqueue"};
    }
}

void Poller::add(const Socket& socket) {
    control(queue_.descriptor(), socket.descriptor(), true, false);
}

void Poller::change(const Socket& socket, bool wantsRead, bool wantsWrite) {
    control(queue_.descriptor(), socket.descriptor(), wantsRead, wantsWrite);
}

std::vector<Event> Poller::wait() {
    std::array<struct kevent, 64> ready{};
    const int count{kevent(queue_.descriptor(), nullptr, 0, ready.data(),
                           static_cast<int>(ready.size()), nullptr)};
    if (count == -1 && errno != EINTR) {
        throw std::system_error{errno, std::generic_category(), "kevent"};
    }

    std::vector<Event> events{};
    for (int i{0}; i < count; ++i) {
        const struct kevent& item{ready[static_cast<std::size_t>(i)]};
        events.push_back({static_cast<int>(item.ident), item.filter == EVFILT_READ,
                          item.filter == EVFILT_WRITE});
    }
    return events;
}
