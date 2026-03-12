// Joseph Nahas N01111405

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h> // Include pthreads
#ifdef _WIN32
#define _WIN32_WINNT 0x0601
#include <winsock2.h>
#include <ws2tcpip.h>
#define sleep(x) Sleep(1000 * (x))
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#endif

#define PORT 8080

// Structure to pass multiple arguments to the thread
typedef struct
{
    SOCKET socket;
    int id;
} client_data_t;

void *handle_client(void *arg)
{
    client_data_t *data = (client_data_t *)arg;
    SOCKET client_socket = data->socket;
    int client_id = data->id;

    char *message = "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 13\r\nConnection: close\r\n\r\nHello Client!";

    printf("[Server] Handling client %d in a new thread...\n", client_id);

    // The bottleneck is still here, but now it only blocks THIS thread
    printf("[Server] Thread %d processing for 5 seconds...\n", client_id);
    sleep(5);

    send(client_socket, message, (int)strlen(message), 0);
    printf("[Server] Response sent to client %d. Closing connection.\n", client_id);

#ifdef _WIN32
    closesocket(client_socket);
#else
    close(client_socket);
#endif

    free(data); // Free the memory allocated in main
    return NULL;
}

int main()
{
#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif

    SOCKET server_socket, client_socket;
    struct sockaddr_in server_addr, client_addr;
    int addr_len = sizeof(client_addr);
    int client_count = 0;

    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr));
    listen(server_socket, 5);

    printf("Server listening on port %d (MULTITHREADED MODE)...\n", PORT);

    while (1)
    {
        client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &addr_len);
        if (client_socket != INVALID_SOCKET)
        {
            client_count++;

            // Package the data for the thread
            client_data_t *data = malloc(sizeof(client_data_t));
            data->socket = client_socket;
            data->id = client_count;

            // Create the thread
            pthread_t thread_id;
            if (pthread_create(&thread_id, NULL, handle_client, (void *)data) == 0)
            {
                // Detach the thread so it cleans up itself when finished
                pthread_detach(thread_id);
            }
            else
            {
                printf("Failed to create thread for client %d\n", client_count);
                free(data);
#ifdef _WIN32
                closesocket(client_socket);
#else
                close(client_socket);
#endif
            }
        }
    }

    WSACleanup();
    return 0;
}