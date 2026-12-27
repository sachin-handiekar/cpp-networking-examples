# C++ Networking: Where Does a Message End? (Part 3)

The code for [this article](https://sachinhandiekar.com/blog/cpp-networking-part-3-message-framing).

| File | What it is |
| --- | --- |
| [problem.cpp](problem.cpp) | Three messages that arrive as one |
| [server.cpp](server.cpp) | The server |
| [client.cpp](client.cpp) | The client |
| [solutions/exercise-1-lines.cpp](solutions/exercise-1-lines.cpp) | Solution: exercise 1 lines |
| [solutions/exercise-2-time-limit.cpp](solutions/exercise-2-time-limit.cpp) | Solution: exercise 2 time limit |

## Build

Run these in this folder:

```bash
g++ -std=c++20 -O2 -Wall -Wextra -pthread problem.cpp socket.cpp -o problem.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread server.cpp socket.cpp message.cpp -o server.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread client.cpp socket.cpp message.cpp -o client.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread -I. solutions/exercise-1-lines.cpp socket.cpp -o exercise-1-lines.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread -I. solutions/exercise-2-time-limit.cpp socket.cpp message.cpp -o exercise-2-time-limit.out
```

## Run

Start `./server.out` in one terminal, then `./client.out` in another.
