## Windows C Chat Application (Server + Client) (Version 1 Alpha)

- A lightweight multi-client chat system written in C using WinSock2 and Windows threads.
- This project includes a chat server and client, supporting up to 10 simultaneous users.
---

## Features
### Server

- Handles up to 10 connected clients

- Creates a dedicated thread per client

- Broadcasts messages to all other clients

- Safely manages clients using CRITICAL_SECTION

- Removes disconnected clients automatically
---

### Client

- Connects to server by IP

- User chooses a chat name

- Non-blocking message reception with a thread

- Incoming messages display in green

- Supports simple command: exit to disconnect
---

## Project Structure
/chat-app
│── server.c
│── client.c
│── README.md
---

## Requirements

- Windows OS

- WinSock2

- C compiler (MinGW or MSVC recommended)
---

## Build Instructions
Using MinGW:
```bash
gcc server.c -o server.exe -lws2_32
gcc client.c -o client.exe -lws2_32
```

Using MSVC:
```bash
cl server.c ws2_32.lib
cl client.c ws2_32.lib
```
---

## How to Run
1. Start the server:
`server.exe`

2. Start a client:
`client.exe`


Client will ask for:

Enter your name:
Enter server IP:


Then you can start chatting.
---

## How It Works

- Messages are sent in the format:

<Name>: <Message>


- Server receives a message

- Server broadcasts it to every other client

- Clients show incoming messages asynchronously
---

## Example
```bash
Client:
Enter your name: Alex
Enter server IP: 127.0.0.1
Connected to server.

John: Hello Alex!

> Hi John!

Server:
[+] New client connected.
Message from client: Alex: Hi John!
```
---

## Limitations

- No encryption (plaintext TCP)

- Max 10 connected clients

- Console-based only

- No message history
---

## Future Improvements

- Encryption (TLS / SSL)

- GUI interface

- Chat rooms

- Increase client limit

- Message timestamps
---

## Author
    Name:- Megh Bhut
    Email:- meghbhut90@gmail.com
---