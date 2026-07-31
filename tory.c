#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <memory.h>
#include <netdb.h>
#include <dlfcn.h>
#include <errno.h>

char GLOBAL_ADDR[256];
char GLOBAL_PORT[6];
int APPLICATION_SOCKET;
socklen_t APPLICATION_SOCKADDRLEN;
struct sockaddr_storage APPLICATION_SOCKADDR;

int sfd;
struct sockaddr_in MY_SOCKADDR;
int type;

int getpeername(int sockfd, struct sockaddr *restrict addr, socklen_t *restrict addrlen)
{
    int (*original_getpeername)(int, struct sockaddr *, socklen_t *);
    original_getpeername = dlsym(RTLD_NEXT, "getpeername");
    memcpy(addr, (struct sockaddr_in *)&APPLICATION_SOCKADDR, APPLICATION_SOCKADDRLEN);
    *addrlen = APPLICATION_SOCKADDRLEN;
    return 0;
}

int getaddrinfo(const char *restrict node, const char *restrict service, const struct addrinfo *restrict hints, struct addrinfo **restrict res)
{
    fprintf(stderr, "getaddrinfo called\n");
    strcpy(GLOBAL_ADDR, node);
    strcpy(GLOBAL_PORT, service);
    int (*original_getaddrinfo)(const char *restrict, const char *restrict, const struct addrinfo *restrict, struct addrinfo **restrict);
    original_getaddrinfo = dlsym(RTLD_NEXT, "getaddrinfo");

    struct in6_addr buf;
    struct in_addr buf1;
    if (inet_pton(AF_INET, node, &buf) == 1)
        type = 0; // ipv4 from start
    else if (inet_pton(AF_INET6, node, &buf1) == 1)
        type = 1; // ipv6
    else
        type = 2; // domain

    return original_getaddrinfo(node, service, hints, res);
}

int connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen)
{
    fprintf(stderr, "Don't need to do that\n");
    APPLICATION_SOCKET = sockfd;
    memcpy(&APPLICATION_SOCKADDR, addr, addrlen);
    APPLICATION_SOCKADDRLEN = addrlen;

    sfd = socket(AF_INET, SOCK_STREAM, 0);
    int (*original_connect)(int, const struct sockaddr *, socklen_t);
    original_connect = dlsym(RTLD_NEXT, "connect");

    struct sockaddr_in sock;
    sock.sin_family = AF_INET;
    sock.sin_port = htons(9050);
    sock.sin_addr.s_addr = inet_addr("127.0.0.1");
    MY_SOCKADDR = sock;
    if (original_connect(sfd, (struct sockaddr *)&sock, sizeof(sock)) < 0)
    {
        errno = ECONNREFUSED;
        return -1;
    }
    char handshake_c[] = {0x05, 0x01, 0x00};

    if (write(sfd, handshake_c, 3) < 0)
    {
        perror("Fucked");
        close(sfd);
        close(sockfd);
        exit(1);
    }

    char handshake_tr[2];
    if (read(sfd, handshake_tr, 2) < 0)
    {
        perror("Fucked 1");
        close(sfd);
        close(sockfd);
        exit(1);
    }

    if (handshake_tr[0] == 0x05 && handshake_tr[1] == 0x00)
        fprintf(stderr, "Fuck yeah we entered sub negotiation shit\n");
    else
    {
        fprintf(stderr, "Not fuck yeah exit\n");
        exit(1);
    }

    int length = 6;
    if (type == 0)
    { // ipv4 yea i know fucking !type works too, fuck you
        fprintf(stderr, "ipv4\n");
        length += 4;
        char chunk[length];
        chunk[0] = 0x05; // ver
        chunk[1] = 0x01; // cmd
        chunk[2] = 0x00; // rsv
        chunk[3] = 0x01; // atyp
        char *token = strtok(GLOBAL_ADDR, ".");
        for (int i = 4; token != NULL; i++)
        {
            chunk[i] = atoi(token);
            token = strtok(NULL, ".");
        }
        uint16_t port = (uint16_t)atoi(GLOBAL_PORT);
        token[8] = (port >> 8) & 0xFF;
        token[9] = port & 0xFF;
        if (write(sfd, chunk, length) < 0)
        {
            perror("Fucked 2");
            close(sfd);
            close(sockfd);
            exit(1);
        }
    }
    else if (type == 1)
    { // ipv6
        fprintf(stderr, "ipv6\n");
        length += 16;
        char chunk[length];
        chunk[0] = 0x05; // ver
        chunk[1] = 0x01; // cmd
        chunk[2] = 0x00; // rsv
        chunk[3] = 0x04; // atyp
        char *token = strtok(NULL, ":");
        for (int i = 4; token != NULL; i += 2)
        {
            unsigned thing = (unsigned)atoi(token);
            chunk[i] = thing >> 8;
            chunk[i + 1] = thing;
            token = strtok(GLOBAL_ADDR, ":");
        }
        uint16_t port = (uint16_t)atoi(GLOBAL_PORT);
        chunk[20] = (port >> 8) & 0xFF;
        chunk[21] = port & 0xFF;
        if (write(sfd, chunk, length) < 0)
        {
            perror("Fucked 2");
            close(sfd);
            close(sockfd);
            exit(1);
        }
    }
    else if (type == 2)
    { // domain
        fprintf(stderr, "domain obviously\n");
        fprintf(stderr, "what is domain? %s\n", GLOBAL_ADDR);
        length += (strlen(GLOBAL_ADDR) + 1);
        char chunk[length];
        chunk[0] = 0x05; // ver
        chunk[1] = 0x01; // cmd
        chunk[2] = 0x00; // rsv
        chunk[3] = 0x03; // atyp
        chunk[4] = strlen(GLOBAL_ADDR);
        int i = 0;
        for (; i < strlen(GLOBAL_ADDR); i++)
            chunk[i + 5] = GLOBAL_ADDR[i];
        uint16_t port = (uint16_t)atoi(GLOBAL_PORT);
        chunk[i + 5] = (port >> 8) & 0xFF;
        chunk[i + 6] = port & 0xFF;
        if (write(sfd, chunk, length) < 0)
        {
            perror("Fucked 2");
            close(sfd);
            close(sockfd);
            exit(1);
        }
    }

    char lastshit[10];
    fprintf(stderr, "after that shit\n");
    if (read(sfd, lastshit, 10) < 0)
    {
        perror("Fucked 3");
        close(sfd);
        close(sockfd);
        exit(1);
    }

    fprintf(stderr, "waiting for recv\n");
    if (lastshit[1] == 0x00)
        fprintf(stderr, "Successfully protocol fucked");
    else
        fprintf(stderr, "packet sucks %d", lastshit[1]);
    dup2(sfd, sockfd);
    return 0;
}