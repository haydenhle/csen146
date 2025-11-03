// Name: Hayden Le
// Date: 4/29/25
// Title: Lab5 - client.c
// Desc: UDP stop and wait client

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <sys/time.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <stdbool.h>

// Header
typedef struct 
{
    int sequence_ack; // sequence number for ACK
    int length; // len data in bytes
    int check; // checksum calc by byte
    int fin; // 1 for the last packet
} HEADER;

// Packet
typedef struct 
{
    HEADER header;
    char data[10];
} PACKET;

// checksum calculation function
int checksum(PACKET *pack) 
{
    (*pack).header.check = 0;
    char *head = (char *)pack;
    char sum = 0;

    for (int i = 0; i < sizeof(PACKET); i++) {
        sum = sum ^ (*head);
        ++head;
    }

    return (int)sum;
}

// send packets function
void send_packet(int socket_fd, struct sockaddr_in *saddress, socklen_t addr_size, PACKET *send_pack) 
{
    bool corrupt = rand() % 10 < 2;
    if (corrupt) {
        send_pack->header.check = 0;
        printf("[Client]: Sending CORRUPT packet with ACK = %d\n", send_pack->header.sequence_ack);
    } else {
        send_pack->header.check = checksum(send_pack);
        printf("[Client]: Sending VALID packet with ACK = %d\n", send_pack->header.sequence_ack);
    }
    sendto(socket_fd, send_pack, sizeof(PACKET), 0, (struct sockaddr *)saddress, addr_size);
}

int main(int argc, char *argv[]) 
{
    srand(time(NULL));

    int socket_fd, state, fin_count;
    PACKET send_pack, ack_pack;
    struct sockaddr_in saddress;
    socklen_t addr_size;
    
    if (argc != 5) 
    {
        printf("Usage: %s <port> <ip> <read filename> <write filename>\n", argv[0]);
        return 1;
    }

    // set address
    saddress.sin_family = AF_INET;
    saddress.sin_port = htons(atoi(argv[1]));
    inet_pton(AF_INET, argv[2], &saddress.sin_addr.s_addr);
    memset(saddress.sin_zero, '\0', sizeof(saddress.sin_zero));
    addr_size = sizeof(saddress);

    // create socket
    socket_fd = socket(PF_INET, SOCK_DGRAM, 0);

    // select
    struct timeval tv;
    int rv;
    fd_set readfds;
    fcntl(socket_fd, F_SETFL, O_NONBLOCK);
    state = 0;

    // send filename 
    strcpy(send_pack.data, argv[4]);
    send_pack.header.sequence_ack = state;
    send_pack.header.length = sizeof(send_pack.data);
    send_pack.header.fin = 0;

    // send packet and wait for acknowledge
    do 
    {
        send_pack.header.sequence_ack = state;
        send_packet(socket_fd, &saddress, addr_size, &send_pack);

        // wait for acknowledgment with a timeout
        FD_ZERO(&readfds);
        FD_SET(socket_fd, &readfds);
        tv.tv_sec = 2;
        tv.tv_usec = 0;
        rv = select(socket_fd + 1, &readfds, NULL, NULL, &tv);

        if (rv) 
        {
            recvfrom(socket_fd, &ack_pack, sizeof(PACKET), 0, NULL, NULL);
            if (ack_pack.header.sequence_ack == state) 
            {
                state = (state + 1) % 2;
                break;
            }
        } 
        else 
        {
            printf("[Client]: Timeout, resending packet...\n");
        }
    } while (1);

    // open file
    FILE *src = fopen(argv[3], "rb");

    // send packets
    while (1) {
        send_pack.header.length = fread(send_pack.data, sizeof(char), 10, src);
        if (send_pack.header.length == 0) 
        {
            break;
        }
        send_pack.header.fin = 0;
    
        while (1) {
            send_pack.header.sequence_ack = state;
            send_packet(socket_fd, &saddress, addr_size, &send_pack);
    
            FD_ZERO(&readfds);
            FD_SET(socket_fd, &readfds);
            tv.tv_sec = 2;
            tv.tv_usec = 0;
            rv = select(socket_fd + 1, &readfds, NULL, NULL, &tv);
    
            if (rv) {
                recvfrom(socket_fd, &ack_pack, sizeof(PACKET), 0, NULL, NULL);
                if (ack_pack.header.sequence_ack == state) break;
            } else {
                printf("[Client]: Timeout, resending packet...\n");
            }
        }
        state = (state + 1) % 2;
    }

    // send close packet
    send_pack.header.length = 0;
    send_pack.header.sequence_ack = state;
    send_pack.header.fin = 1;
    fin_count = 0;

    do 
    {
        send_packet(socket_fd, &saddress, addr_size, &send_pack);
        fin_count++;
        if (fin_count == 3) break;

        // wait for acknowledgment with a timeout
        FD_ZERO(&readfds);
        FD_SET(socket_fd, &readfds);
        tv.tv_sec = 2;
        tv.tv_usec = 0;
        rv = select(socket_fd + 1, &readfds, NULL, NULL, &tv);

        if (rv) 
        {
            recvfrom(socket_fd, &ack_pack, sizeof(PACKET), 0, NULL, NULL);
            printf("[Client]: Received ACK with ACK = %d\n", ack_pack.header.sequence_ack);
            if (ack_pack.header.sequence_ack == state) break;
        } 
        else 
        {
            printf("[Client]: Timeout, resending close packet...\n");
        }
    } while (1);

    close(socket_fd);
    fclose(src);

    return 0;
}

