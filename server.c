/*
============================================================
                CHAT SERVER (server.c)
============================================================
Version:
version 1.0 Alpha

Author:
Name: Megh Bhut 
Email: <meghbhut90@gmail.com>

Description:
------------
This file implements a multi-client chat server using 
WinSock2 and Windows threading. The server accepts up to 
10 concurrent clients and relays all messages from one 
client to all others.

Key Features:
-------------
- Supports up to MAX_CLIENTS (default: 10)
- Each client runs on its own thread using _beginthreadex()
- Messages received from a client are broadcast to all others
- Thread-safe access to client list using CRITICAL_SECTION
- Automatically removes disconnected clients
- Uses standard TCP on port 8080

How it Works:
-------------
1. Initialize WinSock
2. Create a server socket and bind to port 8080
3. Listen for incoming client connections
4. On new connection:
    • Find an empty slot in clients[]
    • Store the client socket
    • Create a thread running manage_clients()
5. manage_clients():
    • Receives messages from the assigned client
    • Broadcasts them to all others via send_to_others()
    • Removes the client on disconnect
6. Server continues running indefinitely

Important Functions:
--------------------
manage_clients() :
    Thread function that handles a single connected client.
send_to_others() :
    Broadcasts a message to all active clients except sender.

Dependencies:
-------------
- WinSock2 (ws2_32.lib)
- Windows threads and synchronization

Compilation Example (MinGW):
----------------------------
gcc server.c -o server.exe -lws2_32

============================================================
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <windows.h>
#include <process.h>

#define MAX_CLIENTS 10
#define BUFFER_SIZE 1024
#define PORT 8080

SOCKET clients[MAX_CLIENTS];
HANDLE threads[MAX_CLIENTS];
CRITICAL_SECTION clients_lock;

unsigned __stdcall manage_clients(LPVOID client_socket_ptr);

void send_to_others(const char *message, SOCKET sender)
{
    EnterCriticalSection(&clients_lock);
    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        if (clients[i] != 0)
        {
            // Don't send back to the sender
            if (clients[i] == sender)
                continue;

            send(clients[i], message, (int)strlen(message), 0);
        }
    }
    LeaveCriticalSection(&clients_lock);
}

int main()
{
    WSADATA wsa;
    SOCKET server_socket, client_socket;
    struct sockaddr_in server, client;
    int c = sizeof(struct sockaddr_in);

    printf("[Server] Initializing Winsock...\n");
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        printf("Winsock initialization failed. Error Code: %d\n", WSAGetLastError());
        return 1;
    }

    InitializeCriticalSection(&clients_lock);

    // Create socket
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET)
    {
        printf("Socket creation failed. Error Code: %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    // Bind socket
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    if (bind(server_socket, (struct sockaddr *)&server, sizeof(server)) == SOCKET_ERROR)
    {
        printf("Bind failed. Error Code: %d\n", WSAGetLastError());
        closesocket(server_socket);
        WSACleanup();
        return 1;
    }

    listen(server_socket, MAX_CLIENTS);
    printf("[Server] Listening on port %d...\n", PORT);

    // Accept incoming clients
    while ((client_socket = accept(server_socket, (struct sockaddr *)&client, &c)) != INVALID_SOCKET)
    {
        printf("[+] New client connected.\n");

        EnterCriticalSection(&clients_lock);
        int assigned = 0;
        for (int i = 0; i < MAX_CLIENTS; i++)
        {
            if (clients[i] == 0)
            {
                clients[i] = client_socket;

                // Allocate socket pointer for thread
                SOCKET *client_socket_ptr = malloc(sizeof(SOCKET));
                *client_socket_ptr = client_socket;

                threads[i] = (HANDLE)_beginthreadex(NULL, 0, manage_clients, client_socket_ptr, 0, NULL);
                assigned = 1;
                break;
            }
        }
        LeaveCriticalSection(&clients_lock);

        if (!assigned)
        {
            const char *msg = "Server full. Try again later.\n";
            send(client_socket, msg, (int)strlen(msg), 0);
            closesocket(client_socket);
        }
    }

    DeleteCriticalSection(&clients_lock);
    closesocket(server_socket);
    WSACleanup();
    return 0;
}

unsigned __stdcall manage_clients(LPVOID client_socket_ptr)
{
    SOCKET client_socket = *(SOCKET *)client_socket_ptr;
    char buffer[BUFFER_SIZE];
    int bytes_received;

    while ((bytes_received = recv(client_socket, buffer, BUFFER_SIZE - 1, 0)) > 0)
    {
        buffer[bytes_received] = '\0';
        printf("Message from client: %s\n", buffer);

        // Send to everyone except sender
        send_to_others(buffer, client_socket);
    }

    // Remove client when disconnected
    EnterCriticalSection(&clients_lock);
    for (int i = 0; i < MAX_CLIENTS; i++)
    {
        if (clients[i] == client_socket)
        {
            clients[i] = 0;
            break;
        }
    }
    LeaveCriticalSection(&clients_lock);

    printf("[-] A client disconnected.\n");
    closesocket(client_socket);
    free(client_socket_ptr);
    return 0;
}