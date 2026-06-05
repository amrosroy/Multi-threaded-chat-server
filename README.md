# Multi-Threaded TCP Chat Server

A multi-threaded chat server built in C++ using POSIX sockets and the C++ Standard Library.

## Features

- Multi-client support
- Concurrent client handling using `std::thread`
- Thread-safe shared resources using `std::mutex`
- Unique username validation
- Public message broadcasting
- Private messaging using `/msg`
- Online user listing using `/users`
- Join and leave notifications
- Graceful disconnect using `/exit`

## Technologies Used

- C++
- POSIX Sockets
- Linux
- Multithreading (`std::thread`)
- Synchronization (`std::mutex`, `std::lock_guard`)
- STL Containers (`vector`, `unordered_map`)

## Commands

### Show Online Users

```text
/users
```

### Send Private Message

```text
/msg username message
```

Example:

```text
/msg Rahul Hello
```

### Exit Chat

```text
/exit
```

## Compilation

### Server

```bash
g++ server_mt.cpp -o server_mt -pthread
```

### Client

```bash
g++ client.cpp -o client -pthread
```

## Running

Start the server:

```bash
./server_mt
```

Start clients in separate terminals:

```bash
./client
```

## Example Session

```text
Amros joined the chat
Rahul joined the chat

Amros: Hello everyone
Rahul: Hi

[Private] Rahul: How are you?

Rahul left the chat
```

## Concepts Demonstrated

### Operating Systems

- Threads
- Mutexes
- Race Conditions
- Critical Sections
- Synchronization

### Computer Networks

- TCP Communication
- Socket Programming
- Client-Server Architecture

### C++

- STL Containers
- Multithreading
- String Processing

## Future Improvements

- Chat rooms
- File transfer
- Message encryption
- Persistent chat history
- Event-driven I/O using `epoll`

## Author

Amros Roy