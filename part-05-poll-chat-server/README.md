# C++ Networking: One Thread, Many Clients with poll (Part 5)

The code for [this article](https://sachinhandiekar.com/blog/cpp-networking-part-5-poll-chat-server).

| File | What it is |
| --- | --- |
| [server.cpp](server.cpp) | The server |
| [client.cpp](client.cpp) | The client |
| [solutions/exercise-whos-here-server.cpp](solutions/exercise-whos-here-server.cpp) | Solution: exercise whos here |

## Build

Run these in this folder:

```bash
g++ -std=c++20 -O2 -Wall -Wextra -pthread server.cpp socket.cpp framing.cpp -o server.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread client.cpp socket.cpp framing.cpp -o client.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread -I. solutions/exercise-whos-here-server.cpp socket.cpp framing.cpp -o exercise-whos-here-server.out
```

## Run

Start `./server.out` in one terminal, then `./client.out Ana` in a second and `./client.out Ben` in a third.
