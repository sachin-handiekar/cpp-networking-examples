#include <netdb.h>
#include <sys/socket.h>

#include <iostream>

int main(int argc, char* argv[]) {
    const char* host{argc > 1 ? argv[1] : "localhost"};

    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    addrinfo* list{nullptr};
    const int result{getaddrinfo(host, "80", &hints, &list)};
    if (result != 0) {
        std::cerr << gai_strerror(result) << "\n";
        return 1;
    }

    for (const addrinfo* item{list}; item != nullptr; item = item->ai_next) {
        char text[NI_MAXHOST]{};
        if (getnameinfo(item->ai_addr, item->ai_addrlen, text, sizeof(text), nullptr, 0,
                        NI_NUMERICHOST) == 0) {
            std::cout << text << "\n";
        }
    }
    freeaddrinfo(list);
    return 0;
}
