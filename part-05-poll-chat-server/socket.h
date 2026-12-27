#pragma once

#include <string>
#include <string_view>

// Owns one socket, and closes it when destroyed.
class Socket {
public:
    explicit Socket(int descriptor) : descriptor_{descriptor} {}
    ~Socket();

    // A socket has one owner, so it can be moved but not copied.
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;
    Socket(Socket&& other) noexcept;
    Socket& operator=(Socket&& other) noexcept;

    int descriptor() const { return descriptor_; }

private:
    int descriptor_;
};

// Connects to a server by name or address, such as "localhost" or "127.0.0.1".
Socket connectTo(const std::string& host, const std::string& port);

// Listens on this computer only.
Socket listenOn(const std::string& port);

// Waits for the next client.
Socket acceptClient(const Socket& listener);

// Sends everything, however many calls it takes.
void sendAll(const Socket& socket, std::string_view data);

// Reads until the other side closes the connection.
std::string receiveAll(const Socket& socket);
