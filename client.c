/*
============================================================
                 CHAT CLIENT (client.c)
============================================================
Version:
version 1.0 Alpha

Author:
Name: Megh Bhut 
Email: <meghbhut90@gmail.com>

Description:
------------
This file implements a chat client that connects to the 
server using TCP (WinSock2). It allows a user to send and 
receive messages in real time using a dedicated thread.

Key Features:
-------------
- Connects to server via IPv4 (user inputs IP)
- User chooses a display name shown before each message
- Uses a separate thread to receive messages continuously
- Prevents blocking while typing messages
- Displays received messages in green using ANSI escape codes
- Cleanly handles server disconnection

How it Works:
-------------
1. Initialize WinSock
2. Ask user for:
    • Display name
    • Server IP address
3. Connect to server on port 8080
4. Create a receiving thread (receive_messages())
    • Continuously listens for incoming messages
    • Prints them without interrupting typing
5. Main thread:
    • Reads user input
    • Sends formatted text "<name>: <message>"
6. Typing "exit" closes the connection

Important Functions:
--------------------
receive_messages() :
    Runs in a thread to print messages from server.

Dependencies:
-------------
- WinSock2 (ws2_32.lib)
- Windows threads (process.h)

Compilation Example (MinGW):
----------------------------
gcc client.c -o client.exe -lws2_32

Notes:
------
ANSI colors may not display on some older Windows consoles.
Works best on Windows 10+.

============================================================
*/

#include <stdio.h>
#include <string.h>
#include <winsock2.h>
#include <windows.h>
#include <process.h>

#define RESET "\033[0m"
#define GREEN "\033[32m"

#define BUFFER_SIZE 512

char name[50];
SOCKET sock;

unsigned __stdcall receive_messages()
{
    char buffer[BUFFER_SIZE];
    int bytes_received;

    while ((bytes_received = recv(sock, buffer, BUFFER_SIZE - 1, 0)) > 0)
    {
        buffer[bytes_received] = '\0';

        // Remove any trailing newline from buffer
        buffer[strcspn(buffer, "\r\n")] = '\0';

        printf(GREEN "\n%s\n" RESET, buffer);

        printf("> ");
        fflush(stdout);
    }
    printf("\nDisconnected from server.\n");
    closesocket(sock);
    WSACleanup();
    exit(0);
}

int main()
{
    WSADATA wsa;
    struct sockaddr_in server_addr;
    char message[BUFFER_SIZE];
    char full_message[BUFFER_SIZE];

    printf("Enter your name: ");
    fgets(name, sizeof(name), stdin);
    name[strcspn(name, "\r\n")] = '\0'; // Remove newline

    printf("Initializing Winsock...\n");
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        printf("Failed. Error Code : %d\n", WSAGetLastError());
        return 1;
    }

    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) == INVALID_SOCKET)
    {
        printf("Could not create socket : %d\n", WSAGetLastError());
        return 1;
    }
    char server_ip[50];
    printf("Enter server IP: ");
    fgets(server_ip, sizeof(server_ip), stdin);
    server_ip[strcspn(server_ip, "\n")] = 0;

    server_addr.sin_addr.s_addr = inet_addr(server_ip);
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080); // match your server port

    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        printf("Connect error. Code: %d\n", WSAGetLastError());
        return 1;
    }

    printf("Connected to server.\n");

    // Start receive thread
    HANDLE thread = (HANDLE)_beginthreadex(NULL, 0, receive_messages, NULL, 0, NULL);
    if (thread == NULL)
    {
        printf("Failed to create thread\n");
        return 1;
    }
    CloseHandle(thread);

    while (1)
    {
        // printf("> ");
        fgets(message, sizeof(message), stdin);
        message[strcspn(message, "\r\n")] = '\0';

        if (strcmp(message, "exit") == 0)
            break;

        snprintf(full_message, sizeof(full_message), "%s: %s", name, message);
        send(sock, full_message, (int)strlen(full_message), 0);
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}