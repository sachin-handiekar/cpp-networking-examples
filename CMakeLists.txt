cmake_minimum_required(VERSION 3.20)
project(CppNetworkingExamples LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

find_package(Threads REQUIRED)
add_compile_options(-Wall -Wextra)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(poller poller_epoll.cpp)
else()
    set(poller poller_kqueue.cpp)
endif()

# Builds one program into build/<part>/, with the files that its part shares.
function(add_example part source)
    get_filename_component(name ${source} NAME_WE)
    set(target ${part}-${name})
    set(shared ${ARGN})
    list(TRANSFORM shared PREPEND ${part}/)
    add_executable(${target} ${part}/${source} ${shared})
    target_include_directories(${target} PRIVATE ${part})
    target_link_libraries(${target} PRIVATE Threads::Threads)
    set_target_properties(${target} PROPERTIES
        OUTPUT_NAME ${name}
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/${part}
    )
endfunction()

# Part 1
add_example(part-01-first-tcp-connection server.cpp)
add_example(part-01-first-tcp-connection client.cpp)
add_example(part-01-first-tcp-connection solutions/exercise-1-keep-going.cpp)
add_example(part-01-first-tcp-connection solutions/exercise-2-whos-calling.cpp)

# Part 2
add_example(part-02-socket-class server.cpp socket.cpp)
add_example(part-02-socket-class client.cpp socket.cpp)
add_example(part-02-socket-class solutions/exercise-1-look-up-a-name.cpp)
add_example(part-02-socket-class solutions/exercise-2-fetch-a-page.cpp socket.cpp)

# Part 3
add_example(part-03-message-framing problem.cpp socket.cpp)
add_example(part-03-message-framing server.cpp socket.cpp message.cpp)
add_example(part-03-message-framing client.cpp socket.cpp message.cpp)
add_example(part-03-message-framing solutions/exercise-1-lines.cpp socket.cpp)
add_example(part-03-message-framing solutions/exercise-2-time-limit.cpp socket.cpp message.cpp)

# Part 4
add_example(part-04-threads server.cpp socket.cpp message.cpp)
add_example(part-04-threads client.cpp socket.cpp message.cpp)
add_example(part-04-threads solutions/exercises-1-and-2-server.cpp socket.cpp message.cpp)

# Part 5
add_example(part-05-poll-chat-server server.cpp socket.cpp framing.cpp)
add_example(part-05-poll-chat-server client.cpp socket.cpp framing.cpp)
add_example(part-05-poll-chat-server solutions/exercise-whos-here-server.cpp socket.cpp framing.cpp)

# Part 6
add_example(part-06-epoll-kqueue server.cpp socket.cpp framing.cpp ${poller})
add_example(part-06-epoll-kqueue compare.cpp socket.cpp ${poller})

# Part 7
add_example(part-07-udp borders.cpp socket.cpp udp.cpp)
add_example(part-07-udp flood.cpp socket.cpp udp.cpp)
add_example(part-07-udp server.cpp socket.cpp udp.cpp)
add_example(part-07-udp client.cpp socket.cpp udp.cpp)
add_example(part-07-udp solutions/exercise-1-only-once-server.cpp socket.cpp udp.cpp)
add_example(part-07-udp solutions/exercise-2-slow-down.cpp socket.cpp udp.cpp)

# Part 8
add_example(part-08-measuring-latency latency.cpp socket.cpp)
add_example(part-08-measuring-latency parts.cpp)
add_example(part-08-measuring-latency solutions/exercise-polite-tester.cpp)
