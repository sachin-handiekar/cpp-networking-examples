# C++ Networking: An Event Loop with epoll and kqueue (Part 6)

The code for [this article](https://sachinhandiekar.com/blog/cpp-networking-part-6-epoll-kqueue).

| File | What it is |
| --- | --- |
| [server.cpp](server.cpp) | The server |
| [compare.cpp](compare.cpp) | Time `poll` against `epoll` or `kqueue` |
| [CMakeLists.txt](CMakeLists.txt) | The build file from the article |

## Build

Run these in this folder:

```bash
g++ -std=c++20 -O2 -Wall -Wextra -pthread server.cpp socket.cpp framing.cpp poller_epoll.cpp -o server.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread compare.cpp socket.cpp poller_epoll.cpp -o compare.out
```

On macOS, use `poller_kqueue.cpp` in place of `poller_epoll.cpp`.

To talk to the server, use the client from [Part 3](../part-03-message-framing/). The message format is the same.

## Run

Start `./server.out` in one terminal, then a client in another.
