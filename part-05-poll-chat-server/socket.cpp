#include "socket.h"

#include <netdb.h>
#include <sys/socket.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <memory>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace {

// Turns an error code from the operating system into an exception.
[[noreturn]] void throwError(int code, const std::string& what) {
    throw std::system_error{code, std::generic_category(), what};
}

struct AddressDeleter {
    void operator()(addrinfo* list) const { freeaddrinfo(list); }
};
using AddressList = std::unique_ptr<addrinfo, AddressDeleter>;

// Finds the addresses for a name and port. There may be several.
AddressList findAddresses(const std::string& host, const std::string& port) {
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;      // IPv4 or IPv6
    hints.ai_socktype = SOCK_STREAM;  // TCP

    addrinfo* list{nullptr};
    const int result{getaddrinfo(host.c_str(), port.c_str(), &hints, &list)};
    if (result != 0) {
        throw std::runtime_error{"Can't find " + host + ": " + gai_strerror(result)};
    }
    return AddressList{list};
}

}  // namespace

Socket::~Socket() {
    if (descriptor_ != -1) {
        close(descriptor_);
    }
}

Socket::Socket(Socket&& other) noexcept : descriptor_{std::exchange(other.descriptor_, -1)} {}

Socket& Socket::operator=(Socket&& other) noexcept {
    std::swap(descriptor_, other.descriptor_);
    return *this;
}

Socket connectTo(const std::string& host, const std::string& port) {
    const AddressList addresses{findAddresses(host, port)};

    // Try each address until one answers.
    int lastError{0};
    for (const addrinfo* item{addresses.get()}; item != nullptr; item = item->ai_next) {
        Socket candidate{socket(item->ai_family, item->ai_socktype, item->ai_protocol)};
        if (candidate.descriptor() == -1) {
            lastError = errno;
            continue;
        }
        if (connect(candidate.descriptor(), item->ai_addr, item->ai_addrlen) == 0) {
            return candidate;
        }
        lastError = errno;
    }
    throwError(lastError, "Can't connect to " + host + " port " + port);
}

Socket listenOn(const std::string& port) {
    const AddressList addresses{findAddresses("127.0.0.1", port)};

    Socket listener{socket(addresses->ai_family, addresses->ai_socktype, addresses->ai_protocol)};
    if (listener.descriptor() == -1) {
        throwError(errno, "socket");
    }
    const int yes{1};
    if (setsockopt(listener.descriptor(), SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) == -1) {
        throwError(errno, "setsockopt");
    }
    if (bind(listener.descriptor(), addresses->ai_addr, addresses->ai_addrlen) == -1) {
        throwError(errno, "Can't use port " + port);
    }
    if (listen(listener.descriptor(), SOMAXCONN) == -1) {
        throwError(errno, "listen");
    }
    return listener;
}

Socket acceptClient(const Socket& listener) {
    while (true) {
        const int descriptor{accept(listener.descriptor(), nullptr, nullptr)};
        if (descriptor != -1) {
            return Socket{descriptor};
        }
        if (errno != EINTR) {  // EINTR: interrupted by a signal, so try again
            throwError(errno, "accept");
        }
    }
}

void sendAll(const Socket& socket, std::string_view data) {
    while (!data.empty()) {
        const ssize_t sent{send(socket.descriptor(), data.data(), data.size(), 0)};
        if (sent == -1) {
            if (errno == EINTR) {
                continue;
            }
            throwError(errno, "send");
        }
        data.remove_prefix(static_cast<std::size_t>(sent));
    }
}

std::string receiveAll(const Socket& socket) {
    std::string result{};
    std::array<char, 4096> buffer{};
    while (true) {
        const ssize_t received{recv(socket.descriptor(), buffer.data(), buffer.size(), 0)};
        if (received == 0) {
            return result;
        }
        if (received == -1) {
            if (errno == EINTR) {
                continue;
            }
            throwError(errno, "recv");
        }
        result.append(buffer.data(), static_cast<std::size_t>(received));
    }
}
