cmake_minimum_required(VERSION 3.20)
project(EventLoop LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(poller poller_epoll.cpp)
else()
    set(poller poller_kqueue.cpp)  # macOS and the BSDs
endif()

add_executable(server server.cpp ${poller} framing.cpp socket.cpp)
