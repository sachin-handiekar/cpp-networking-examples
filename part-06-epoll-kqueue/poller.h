#pragma once

#include <vector>

#include "socket.h"

struct Event {
    int descriptor;
    bool readable;
    bool writable;
};

// Remembers a set of sockets, and tells you which ones are ready.
class Poller {
public:
    Poller();

    void add(const Socket& socket);  // Watches for reading only, to begin with
    void change(const Socket& socket, bool wantsRead, bool wantsWrite);
    std::vector<Event> wait();       // Sleeps until something is ready

private:
    Socket queue_;  // epoll and kqueue are descriptors too, so this closes them
};
