# C++ Networking: Measuring Latency (Part 8)

The code for [this article](https://sachinhandiekar.com/blog/cpp-networking-part-8-measuring-latency).

| File | What it is |
| --- | --- |
| [latency.cpp](latency.cpp) | Round trips, measured four ways |
| [parts.cpp](parts.cpp) | Where the time goes |
| [solutions/exercise-polite-tester.cpp](solutions/exercise-polite-tester.cpp) | Solution: exercise polite tester |

## Build

Run these in this folder:

```bash
g++ -std=c++20 -O2 -Wall -Wextra -pthread latency.cpp socket.cpp -o latency.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread parts.cpp -o parts.out
g++ -std=c++20 -O2 -Wall -Wextra -pthread -I. solutions/exercise-polite-tester.cpp -o exercise-polite-tester.out
```
