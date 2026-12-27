#include <sys/epoll.h>

#include <array>
#include <cerrno>
#include <cstdint>
#include <system_error>

#include "poller.h"

namespace {

void control(int queue, int action, int descriptor, std::uint32_t events) {
    epoll_event request{};
    request.events = events;
    request.data.fd = descriptor;
    if (epoll_ctl(queue, action, descriptor, &request) == -1) {
        throw std::system_error{errno, std::generic_category(), "epoll_ctl"};
    }
}

}  // namespace

Poller::Poller() : queue_{epoll_create1(0)} {
    if (queue_.descriptor() == -1) {
        throw std::system_error{errno, std::generic_category(), "epoll_create1"};
    }
}

void Poller::add(const Socket& socket) {
    control(queue_.descriptor(), EPOLL_CTL_ADD, socket.descriptor(), EPOLLIN);
}

void Poller::change(const Socket& socket, bool wantsRead, bool wantsWrite) {
    std::uint32_t events{0};
    if (wantsRead) {
        events |= EPOLLIN;
    }
    if (wantsWrite) {
        events |= EPOLLOUT;
    }
    control(queue_.descriptor(), EPOLL_CTL_MOD, socket.descriptor(), events);
}

std::vector<Event> Poller::wait() {
    std::array<epoll_event, 64> ready{};
    const int count{epoll_wait(queue_.descriptor(), ready.data(), static_cast<int>(ready.size()), -1)};
    if (count == -1 && errno != EINTR) {
        throw std::system_error{errno, std::generic_category(), "epoll_wait"};
    }

    std::vector<Event> events{};
    for (int i{0}; i < count; ++i) {
        const epoll_event& item{ready[static_cast<std::size_t>(i)]};
        // After an error or a hang-up, reading tells us what happened.
        events.push_back({item.data.fd, (item.events & (EPOLLIN | EPOLLHUP | EPOLLERR)) != 0,
                          (item.events & EPOLLOUT) != 0});
    }
    return events;
}
