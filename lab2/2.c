/*
* Name: Hayden Le
* Date: 4/8/25
* Title: Lab2 – step 2
* Description: 3 DNS Servers times
*/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

int main() 
{
    int RTT0 = 3;
    int RTT1 = 20;
    int RTT2 = 26;
    int RTTHTTP = 47;
    int n; // parallel connections

    printf("Enter n amount of parallel connections: ");
    scanf("%d", &n);

    // part a
    int temp = RTT0 + RTT1 + RTT2 + (2*RTTHTTP);
    printf("Time passed: %d ms\n", temp);

    // part b
    temp = RTT0 + RTT1 + RTT2 + (6*2*RTTHTTP) + (2*RTTHTTP);
    printf("Time passed with 6 additional objects: %d ms\n", temp);

    // part c
    printf("Non-persistent parallel: ");
    double temporary = 6.0/n;
    temporary = ceil(temporary);
    temp = RTT0 + RTT1 + RTT2 + (2*RTTHTTP) + (2*RTTHTTP*temporary);
    printf("%d ms\n", temp);

    printf("Persistent parallel: ");
    temp = RTT0 + RTT1 + RTT2 + (RTTHTTP*temporary) + (2*RTTHTTP);
    printf("%d ms\n", temp); 
}
