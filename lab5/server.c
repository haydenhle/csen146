// Name: Hayden Le
// Date: 4/29/25
// Title: Lab5 - server.c
// Desc: UDP stop and wait server

#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

typedef struct 
{
    int sequence_ack;  // sequence number for data and for ACK
    int length;  // length of the data in bytes (zero for ACK)
    int check;  // checksum calculated by byte
    int fin;  // 1 for the last packet
} HEADER;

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

    for (int i = 0; i < sizeof(PACKET); i++) 
    {
        sum = sum ^ (*head);
        ++head;
    }

    return (int)sum;
}

int main(int argc, char *argv[]) 
{
    srand(time(NULL)); 

    int socket_fd, check, state;
    FILE *dst;
    PACKET receive_pack, ack_pack;
    struct sockaddr_in saddress;
    struct sockaddr_storage sstorage;
    socklen_t addr_size;

    if (argc != 2) 
    {
        printf("Usage: ./%s <port>\n");
        return 1;
    }

    // initialize
    saddress.sin_family = AF_INET;
    saddress.sin_port = htons((short)atoi(argv[1]));
    saddress.sin_addr.s_addr = htonl(INADDR_ANY);
    memset((char *)saddress.sin_zero, '\0', sizeof(saddress.sin_zero));
    addr_size = sizeof(sstorage);
    state = 0;

    // create socket
    if ((socket_fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) 
    {
        printf("Socket creation failed\n");
        return 1;
    }
    printf("Opening socket...\n");

    // bind
    if (bind(socket_fd, (struct sockaddr *)&saddress, sizeof(saddress)) != 0) 
    {
        printf("Bind failed\n");
        return 1;
    }
    printf("Binding socket...\n");

    // open and receive file
    do {
        recvfrom(socket_fd, &receive_pack, sizeof(PACKET), 0, (struct sockaddr *)&sstorage, &addr_size);
        check = receive_pack.header.check;

        // if not corrupted
        if (check == checksum(&receive_pack) && receive_pack.header.sequence_ack == state) {
            dst = fopen(receive_pack.data, "wb");

            ack_pack.header.sequence_ack = state;
            if (rand() % 10 < 2) {
                printf("[Server]: Simulated ACK loss for filename packet ACK = %d\n", ack_pack.header.sequence_ack);
            } else {
                sendto(socket_fd, &ack_pack, sizeof(PACKET), 0, (struct sockaddr *)&sstorage, addr_size);
                printf("[Server]: Sent ACK = %d\n", ack_pack.header.sequence_ack);
            }
            printf("[Server]: Received valid filename packet with ACK = %d\n", receive_pack.header.sequence_ack);
            state = (state + 1) % 2;
            break;
        } else {
            ack_pack.header.sequence_ack = (state + 1) % 2;
            sendto(socket_fd, &ack_pack, sizeof(PACKET), 0, (struct sockaddr *)&sstorage, addr_size);
            printf("[Server]: Invalid packet or checksum, expected ACK = %d\n", state);
        }
    } while (1);

    // receive file data
    while (1) {
        recvfrom(socket_fd, &receive_pack, sizeof(PACKET), 0, (struct sockaddr *)&sstorage, &addr_size);
        check = receive_pack.header.check;

        // not corrupted
        if (check == checksum(&receive_pack) && receive_pack.header.sequence_ack == state) {
            ack_pack.header.sequence_ack = state;
            if (rand() % 10 < 2) {
                printf("[Server]: Simulated ACK loss for ACK = %d\n", ack_pack.header.sequence_ack);
            } else {
                sendto(socket_fd, &ack_pack, sizeof(PACKET), 0, (struct sockaddr *)&sstorage, addr_size);
                printf("[Server]: Sent ACK = %d\n", ack_pack.header.sequence_ack);
            }
            printf("[Server]: Received valid data packet with ACK = %d\n", receive_pack.header.sequence_ack);
            if (receive_pack.header.fin == 1) {
                printf("[Server]: Received FIN packet, ending transfer.\n");
                break;
            }
            state = (state + 1) % 2;
            fwrite(receive_pack.data, sizeof(char), receive_pack.header.length, dst);
        
        // bad or dupe
        } else {
            printf("[Server]: Failed checksum or wrong seq, expected ACK = %d\n", state);
            ack_pack.header.sequence_ack = (state + 1) % 2; 
            sendto(socket_fd, &ack_pack, sizeof(PACKET), 0, (struct sockaddr *)&sstorage, addr_size);
        }
    }

    close(socket_fd);
    fclose(dst);

    return 0;
}

