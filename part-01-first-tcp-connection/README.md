# C++ Networking: Your First TCP Connection (Part 1)

The code for [this article](https://sachinhandiekar.com/blog/cpp-networking-part-1-first-tcp-connection).

| File | What it is |
| --- | --- |
| [server.cpp](server.cpp) | The server |
| [client.cpp](client.cpp) | The client |
| [solutions/exercise-1-keep-going.cpp](solutions/exercise-1-keep-going.cpp) | Solution: exercise 1 keep going |
| [solutions/exercise-2-whos-calling.cpp](solutions/exercise-2-whos-calling.cpp) | Solution: exercise 2 whos calling |

## Build

Run these in this folder:

```bash
g++ -std=c++20 -O2 -Wall -Wextra -pthread server.cpp -o server.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread client.cpp -o client.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread -I. solutions/exercise-1-keep-going.cpp -o exercise-1-keep-going.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread -I. solutions/exercise-2-whos-calling.cpp -o exercise-2-whos-calling.out
```

## Run

Start `./server.out` in one terminal, then `./client.out` in another.
