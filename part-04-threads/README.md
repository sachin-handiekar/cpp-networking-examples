# C++ Networking: Many Clients with Threads (Part 4)

The code for [this article](https://sachinhandiekar.com/blog/cpp-networking-part-4-threads).

| File | What it is |
| --- | --- |
| [server.cpp](server.cpp) | The server |
| [client.cpp](client.cpp) | The client |
| [solutions/exercises-1-and-2-server.cpp](solutions/exercises-1-and-2-server.cpp) | Solution: exercises 1 and 2 |

## Build

Run these in this folder:

```bash
g++ -std=c++20 -O2 -Wall -Wextra -pthread server.cpp socket.cpp message.cpp -o server.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread client.cpp socket.cpp message.cpp -o client.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread -I. solutions/exercises-1-and-2-server.cpp socket.cpp message.cpp -o exercises-1-and-2-server.out
```

## Run

Start `./server.out` in one terminal, then `./client.out` in another.
