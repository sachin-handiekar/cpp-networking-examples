#include "udp.h"

#include <netinet/in.h>
#include <sys/socket.h>

#include <cerrno>
#include <system_error>

namespace {

sockaddr_in localAddress(std::uint16_t port) {
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    return address;
}

Socket makeUdpSocket() {
    Socket result{socket(AF_INET, SOCK_DGRAM, 0)};  // SOCK_DGRAM means UDP
    if (result.descriptor() == -1) {
        throw std::system_error{errno, std::generic_category(), "socket"};
    }
    return result;
}

}  // namespace

std::string encode(std::uint32_t number, std::string_view text) {
    std::string data{};
    for (const int shift : {24, 16, 8, 0}) {
        data.push_back(static_cast<char>(number >> shift & 0xFF));
    }
    data.append(text);
    return data;
}

std::optional<Packet> decode(std::string_view data) {
    if (data.size() < 4) {
        return std::nullopt;
    }
    std::uint32_t number{0};
    for (const char byte : data.substr(0, 4)) {
        number = number << 8 | static_cast<unsigned char>(byte);
    }
    return Packet{number, std::string{data.substr(4)}};
}

Socket udpServer(std::uint16_t port) {
    Socket server{makeUdpSocket()};
    const sockaddr_in address{localAddress(port)};
    if (bind(server.descriptor(), reinterpret_cast<const sockaddr*>(&address), sizeof(address)) == -1) {
        throw std::system_error{errno, std::generic_category(), "bind"};
    }
    return server;
}

Socket udpClient(std::uint16_t port) {
    Socket client{makeUdpSocket()};
    const sockaddr_in address{localAddress(port)};
    // Nothing is sent here. It only remembers where our packets should go.
    if (connect(client.descriptor(), reinterpret_cast<const sockaddr*>(&address), sizeof(address)) == -1) {
        throw std::system_error{errno, std::generic_category(), "connect"};
    }
    return client;
}
