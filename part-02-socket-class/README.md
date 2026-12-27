# C++ Networking: A Socket Class That Cleans Up (Part 2)

The code for [this article](https://sachinhandiekar.com/blog/cpp-networking-part-2-socket-class).

| File | What it is |
| --- | --- |
| [server.cpp](server.cpp) | The server |
| [client.cpp](client.cpp) | The client |
| [solutions/exercise-1-look-up-a-name.cpp](solutions/exercise-1-look-up-a-name.cpp) | Solution: exercise 1 look up a name |
| [solutions/exercise-2-fetch-a-page.cpp](solutions/exercise-2-fetch-a-page.cpp) | Solution: exercise 2 fetch a page |

## Build

Run these in this folder:

```bash
g++ -std=c++20 -O2 -Wall -Wextra -pthread server.cpp socket.cpp -o server.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread client.cpp socket.cpp -o client.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread -I. solutions/exercise-1-look-up-a-name.cpp -o exercise-1-look-up-a-name.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread -I. solutions/exercise-2-fetch-a-page.cpp socket.cpp -o exercise-2-fetch-a-page.out
```

## Run

Start `./server.out` in one terminal, then `./client.out` in another.
