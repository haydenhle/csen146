// Name: Hayden Le
// Date: 4/15/25
// Title: Lab 3 - step 1
// Description: C program for a TCP client that connects to the server. In this case
//              The client connects to the server and requests a file to download from the server.
//              The server accepts the connection and transfers the file to the client

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

#define BUFFER_SIZE 1024
#define SIZE 10

int main(int argc, char *argv[])
{
    int socket_fd;
    struct sockaddr_in address;
    int addr_len = sizeof(address);
    char sock_buff[BUFFER_SIZE]; // read from socket
    char src_buff[BUFFER_SIZE]; // read from source
    FILE *source_file;

    // check for correct arg
    if (argc < 5) // name of the program is counted as an argument
    {
        printf("Usage: ./%s <server ip address> <server port number> <source file><destination file>\n", argv[0]);
        return 1;
    }

    // initialize at 0
    memset (sock_buff, '0', sizeof (sock_buff));
    memset (src_buff, '0', sizeof (src_buff));
    memset (&address, '0', sizeof (address));

    // enter command line args
    const char *server_ip = argv[1];
    int server_port = atoi(argv[2]);
    const char *src_file = argv[3];
    const char *dst_file = argv[4];
    
    // create socket
    if ((socket_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    {
        perror("Creating socket failed");
        return 1;
    }

    // setup structure
    address.sin_family = AF_INET;
    address.sin_port = htons(server_port);

    // convert IPv4 address
    if(inet_pton(AF_INET, server_ip, &address.sin_addr) <= 0){
        perror("inet_pton error");
        close(socket_fd);
        return 1;
    }

    // connect to the server
    if(connect(socket_fd, (struct sockaddr *)&address, sizeof(address))<0){
        perror("connect to server error");
        close(socket_fd);
        return 1;
    }

    // open source file for read
    source_file = fopen(src_file, "r");
    if (source_file == NULL)
    {
        perror("Open file failed");
        close(socket_fd);
        return 1;
    }

    // get dst_file
    size_t dst_file_len = strlen(dst_file);
    if (write(socket_fd, dst_file, dst_file_len+1) < 0)
    {
        perror("Writing file failed");
        fclose(source_file);
        close(socket_fd);
        return 1;
    }

    // read src and send to server
    size_t info_read;
    while ((info_read = fread(src_buff, 1, SIZE, source_file)) > 0)
    {
        size_t info_sent = write(socket_fd, src_buff, info_read);
        if (info_sent < 0)
        {
            perror("Writing to file failed");
            fclose(source_file);
            close(socket_fd);
            return 1;
        }
        memset(src_file, '0', SIZE);
    }

    fclose(source_file);
    close(socket_fd);
    return 0;
}