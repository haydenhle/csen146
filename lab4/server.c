// Name: Hayden Le
// Date: 4/22/25
// Lab 4 - step 1
// Desc: UDP server that receives a file from a client

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>

#define BUFFER_SIZE 1024
//#define PORT 8080

int main(int argc, char *argv[])
{
    int socket_fd;
    struct sockaddr_in saddress;
    struct sockaddr_in caddress;
    char buffer[BUFFER_SIZE];
    FILE *fp;
    char *dst_file = "receieved_file.dat";

    // Check if port number is provided
    if (argc != 2) 
    {
        fprintf(stderr, "Usage: ./%s <port>\n", argv[0]);
        exit(0);
    }

    // assign port from arg to int
    int PORT = atoi(argv[1]);

    // create socket
    socket_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (socket_fd == 0) 
    {
        perror("Socket creation failed");
        exit(0);
    }
    printf("Opening socket...\n");

    // setup server addresses
    memset(&saddress, 0, sizeof(saddress));
    memset(&caddress, 0, sizeof(caddress));

    saddress.sin_family = AF_INET; // IPv4
    saddress.sin_addr.s_addr = INADDR_ANY; // any IP addr
    saddress.sin_port = htons(PORT); // port in arg

    // bind socket
    if (bind(socket_fd, (const struct sockaddr *)&saddress, sizeof(saddress)) < 0) 
    {
        perror("Bind failed");
        close(socket_fd);
        exit(0);
    }
    printf("Binding socket...\n");

    // open file
    fp = fopen(dst_file, "wb");
    if (fp == NULL)
    {
        perror("File open failed");
        close(socket_fd);
        exit(0);
    }

    printf("UDP server listening on port %d...\n", PORT);
    socklen_t len = sizeof(caddress);

    int packet_count = 0;
    while (1)
    {
        ssize_t n = recvfrom(socket_fd, buffer, BUFFER_SIZE, 0, (struct sockaddr *)&caddress, &len);
        if (n < 0)
        {
            perror("Recieve from failed");
            break;
        }

        // check for EOF signal
        if (strncmp(buffer, "EOF", 3) == 0)
        {
            printf("[Server] EOF Received\n");
            break;
        }

        fwrite(buffer, sizeof(char), n, fp);
        printf("[Server] Received packet %d (%ld bytes)\n", ++packet_count, n);
    }

    fclose(fp);
    close(socket_fd);
    printf("File received and saved as %s\n", dst_file);
    return 0;
}