// Name: Hayden Le
// Date: 4/22/25
// Lab 4 - step 2
// Desc: UDP client that sends a file to server

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>

#define BUFFER_SIZE 1024

int main(int argc, char *argv[])
{
    int socket_fd;
    struct sockaddr_in saddress;
    char buffer[BUFFER_SIZE];
    FILE *fp;

    if (argc != 4)
    {
        fprintf(stderr, "Usage: ./%s <server_ip> <port> <filename>\n", argv[0]);
        exit(0);
    }

    // set command line args
    char *server_ip = argv[1];
    int PORT = atoi(argv[2]);
    char *filename = argv[3];

    // create socket
    if ((socket_fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        perror("Creating socket failed");
        return 1;
    }

    // setup server address
    memset(&saddress, 0, sizeof(saddress));
    saddress.sin_family = AF_INET; // IPv4
    saddress.sin_port = htons(PORT); // port in arg
    saddress.sin_addr.s_addr = inet_addr(server_ip); // IP in arg

    // open file to read
    fp = fopen(filename, "rb");
    if (fp == NULL)
    {
        perror("Open file failed");
        close(socket_fd);
        return 1;
    }

    printf("Sending file %s to %s:%d", filename, server_ip, PORT);

    // send file data
    size_t n;
    int packet_count = 0;
    while ((n = fread(buffer, sizeof(char), BUFFER_SIZE, fp)) > 0)
    {
        ssize_t sent = sendto(socket_fd, buffer, n, 0, (const struct sockaddr *)&saddress, sizeof(saddress));
        if (sent < 0) {
            perror("Send failed");
            break;
        }

        printf("[Client] Sent packet %d (%ld bytes)\n", ++packet_count, sent);
    }

    // add EOF to let it know to stop
    strcpy(buffer, "EOF");
    sendto(socket_fd, buffer, strlen(buffer), 0, (const struct sockaddr *)&saddress, sizeof(saddress));
    printf("[Client] Sent EOF to server\n");

    fclose(fp);
    close(socket_fd);
    printf("File sent success...\n");
    return 0;
}