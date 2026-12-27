# C++ Networking from the Ground Up: code examples

Working code for the [C++ Networking from the Ground Up](https://sachinhandiekar.com/blog/series/cpp-networking) articles, from a first TCP connection to an event loop that serves thousands of clients. It uses the operating system's own sockets, and no libraries.

Each folder is complete. If a part uses files from an earlier one, they're copied into its folder.

## Contents

| Part | Code | Article |
| --- | --- | --- |
| 1 | [Your First TCP Connection](part-01-first-tcp-connection/) | [Read](https://sachinhandiekar.com/blog/cpp-networking-part-1-first-tcp-connection) |
| 2 | [A Socket Class That Cleans Up](part-02-socket-class/) | [Read](https://sachinhandiekar.com/blog/cpp-networking-part-2-socket-class) |
| 3 | [Where Does a Message End?](part-03-message-framing/) | [Read](https://sachinhandiekar.com/blog/cpp-networking-part-3-message-framing) |
| 4 | [Many Clients with Threads](part-04-threads/) | [Read](https://sachinhandiekar.com/blog/cpp-networking-part-4-threads) |
| 5 | [One Thread, Many Clients with poll](part-05-poll-chat-server/) | [Read](https://sachinhandiekar.com/blog/cpp-networking-part-5-poll-chat-server) |
| 6 | [An Event Loop with epoll and kqueue](part-06-epoll-kqueue/) | [Read](https://sachinhandiekar.com/blog/cpp-networking-part-6-epoll-kqueue) |
| 7 | [UDP, and What It Doesn't Promise](part-07-udp/) | [Read](https://sachinhandiekar.com/blog/cpp-networking-part-7-udp) |
| 8 | [Measuring Latency](part-08-measuring-latency/) | [Read](https://sachinhandiekar.com/blog/cpp-networking-part-8-measuring-latency) |

## Build everything

You need a C++20 compiler and [CMake](https://cmake.org/), on macOS or Linux. On Windows, use WSL.

```bash
cmake -S . -B build
cmake --build build --parallel
```

The programs are in `build/`, in a folder for each part. Each part's README shows how to compile it without CMake.

## Before you run them

- The servers use port 5050 and accept connections only from your own computer. Run one at a time.
- Stop a server with Ctrl+C.
- They're written for learning. For real services, add encryption, and consider a well-tested library.

## Licence

You can use this code under the [MIT licence](LICENSE).
