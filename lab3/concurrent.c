// Name: Hayden Le
// Date: 4/15/25
// Title: Lab 3 - step 4
// Description: Modification of Step 1 for concurrent TCP server

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <pthread.h>

#define BUFFER_SIZE 1024
//#define PORT 8080

void *multi_client(void *arg)
{
    int connection_fd = *(int *)arg;
    free(arg);

    char buffer[BUFFER_SIZE];
    char filename[BUFFER_SIZE];
    FILE* dst_file;

    // read file from client
    int info_read = read(connection_fd, filename, sizeof(filename));
    if (info_read <= 0)
    {
        perror("Read failed");
        close(connection_fd);
        pthread_exit(NULL);
    }
    filename[info_read] = '\0';
    printf("Receiving file: %s\n", filename);

    // create dst file
    dst_file = fopen(filename, "w");
    if (dst_file == NULL)
    {
        perror("Create file failed");
        close(connection_fd);
        pthread_exit(NULL);
    }

    // read file info and write info
    while ((info_read = read(connection_fd, buffer, sizeof(buffer))) > 0)
    {
        fwrite(buffer, sizeof(char), info_read, dst_file);
    }
    printf("Writing competed...\n");

    fclose(dst_file);
    close(connection_fd);
    pthread_exit(NULL);
}

int main(int argc, char *argv[]) 
{
    int socket_fd;
    int connection_fd;
    struct sockaddr_in address;
    int addr_len = sizeof(address);
    char buffer[BUFFER_SIZE];
    FILE *dst_file;

    // check for correct arg
    if (argc < 2) // name of the program is counted as an argument
    {
        printf("Port number not specified!\n");
        return 1;
    }
    int port = atoi(argv[1]);
    printf("Starting concurrent Server on port %d...\n", port);

    // create socket
    socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd == 0) 
    {
        perror("Socket creation failed");
        exit(0);
    }
    printf("Opening socket...\n");

    // setup structure
    address.sin_family = AF_INET; // IPv4
    address.sin_addr.s_addr = htons(INADDR_ANY); // port in arg
    address.sin_port = htons(port); // any IP addr

    // bind socket
    if (bind(socket_fd, (struct sockaddr *)&address, sizeof(address)) < 0) 
    {
        perror("Bind failed");
        close(socket_fd);
        exit(0);
    }
    printf("Binding socket...\n");

    // listen for client
    if (listen(socket_fd, 10) < 0) 
    {
        perror("listen() failed");
        close(socket_fd);
        exit(0);
    }
    printf("Listening on socket...\n");

    // accept connections into socket concurrently
    while (1)
    {
        int *connection_fd = malloc(sizeof(int)); // allocate mem for each client
        if (!connection_fd)
        {
            perror("Mem alloc failed");
            continue;
        }

        // accept
        *connection_fd = accept(socket_fd, NULL, NULL);
        if (*connection_fd < 0)
        {
            perror("Accept failed");
            free(connection_fd);
            continue;
        }
        printf("New client accepted...\n");

        pthread_t tid;
        if (pthread_create(&tid, NULL, multi_client, connection_fd) != 0)
        {
            perror("Thread failed");
            free(connection_fd);
        }

        pthread_detach(tid);
    }


    close(socket_fd);

    printf("Done.\n");
    return 0;
}