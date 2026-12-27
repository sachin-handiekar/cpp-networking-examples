# C++ Networking: UDP, and What It Doesn't Promise (Part 7)

The code for [this article](https://sachinhandiekar.com/blog/cpp-networking-part-7-udp).

| File | What it is |
| --- | --- |
| [borders.cpp](borders.cpp) | Three messages that stay separate |
| [flood.cpp](flood.cpp) | Watch packets disappear |
| [server.cpp](server.cpp) | The server |
| [client.cpp](client.cpp) | The client |
| [solutions/exercise-1-only-once-server.cpp](solutions/exercise-1-only-once-server.cpp) | Solution: exercise 1 only once |
| [solutions/exercise-2-slow-down.cpp](solutions/exercise-2-slow-down.cpp) | Solution: exercise 2 slow down |

## Build

Run these in this folder:

```bash
g++ -std=c++20 -O2 -Wall -Wextra -pthread borders.cpp socket.cpp udp.cpp -o borders.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread flood.cpp socket.cpp udp.cpp -o flood.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread server.cpp socket.cpp udp.cpp -o server.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread client.cpp socket.cpp udp.cpp -o client.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread -I. solutions/exercise-1-only-once-server.cpp socket.cpp udp.cpp -o exercise-1-only-once-server.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread -I. solutions/exercise-2-slow-down.cpp socket.cpp udp.cpp -o exercise-2-slow-down.out
```

## Run

Start `./server.out` in one terminal, then `./client.out` in another.
