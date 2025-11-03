// Name: Hayden Le
// Date: 4/15/25
// Title: Lab 3 - step 1
// Description: C program for a TCP server that accepts a client connection for one file transfer

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

#define BUFFER_SIZE 1024
//#define PORT 8080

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
    printf("Starting Server...\n");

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
    address.sin_port = htons(atoi(argv[1])); // any IP addr

    // bind socket
    if (bind(socket_fd, (struct sockaddr *)&address, sizeof(address)) < 0) 
    {
        perror("Bind failed");
        exit(0);
    }
    printf("Binding socket...\n");

    // listen for client
    if (listen(socket_fd, 10) < 0) 
    {
        perror("listen() failed");
        exit(0);
    }
    printf("Listening on socket...\n");

    // accept connections into socket
    connection_fd = accept(socket_fd, (struct sockaddr *)NULL, NULL);
    if (connection_fd < 0)
    {
        perror("Accepting connections failed");
        exit(0);
    }
    printf("Accepting Connections on Port: %s\n", argv[1]);

    // read file
    char file[sizeof(buffer)];
    int info_read = read(connection_fd, file, sizeof(file));
    if (info_read < 0)
    {
        perror("Reading file from socket failed");
        exit(0);
    }
    printf("Reading info...\n");

    // create dst in write
    dst_file = fopen(file, "w");
    if (dst_file == NULL)
    {
        perror("Creating dst file failed");
        exit(0);
    }
    printf("Creating dst file...\n");

    // read and write from socket to buffer
    while ((info_read = read(connection_fd, buffer, sizeof(buffer))) > 0)
    {
        fwrite(buffer, sizeof(char), info_read, dst_file);
    }
    printf("Writing info...\n");

    fclose(dst_file);
    close(connection_fd);
    close(socket_fd);

    printf("Done.\n");
    return 0;
}