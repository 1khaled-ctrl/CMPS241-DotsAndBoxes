#define _DEFAULT_SOURCE // needed for sleep and the socket functions when we compile with -std=c11

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "net.h"

#define JOIN_TRIES 10 // the guest tries to connect 10 times, 1 second apart, in case the host is not ready yet

// Server side (Lecture 18): socket -> bind -> listen -> accept.
// Waits for ONE player to connect and returns the socket to talk to them, or -1 if something fails.
int netHost(int port)
{
    // 1. Create socket: AF_INET = IPv4, SOCK_STREAM = TCP (the bytes arrive in order and none are lost)
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0)
    {
        perror("socket failed");
        return -1;
    }

    // 2. Bind the socket to the port, on all the IP addresses of this machine
    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY; // listen on all interfaces
    address.sin_port = htons(port);       // htons: the port must be in network byte order

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0)
    {
        perror("bind failed");
        printf("If the port is still busy from the last game, wait a minute or choose another port.\n");
        close(server_fd);
        return -1;
    }

    // 3. Listen: we only need 1 player in the waiting queue
    if (listen(server_fd, 1) < 0)
    {
        perror("listen failed");
        close(server_fd);
        return -1;
    }

    printf("Waiting for the other player to join on port %d...\n", port);
    fflush(stdout);

    // 4. Accept one client connection (blocks until the other player connects)
    socklen_t addrlen = sizeof(address);
    int client_fd = accept(server_fd, (struct sockaddr *)&address, &addrlen);
    close(server_fd); // we do not accept more players, so the listening socket is not needed anymore
    if (client_fd < 0)
    {
        perror("accept failed");
        return -1;
    }

    char ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &address.sin_addr, ip, sizeof(ip)); // the client's IP as text (Lecture 18)
    printf("Player connected from %s\n", ip);
    return client_fd;
}

// Client side (Lecture 17): socket -> connect. Tries again a few times if the host is not listening yet.
// Returns the socket, or -1 if it could not connect.
int netJoin(const char *ip, int port)
{
    struct sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);

    // Convert the IPv4 address from text ("192.168.1.5") to binary
    if (inet_pton(AF_INET, ip, &serv_addr.sin_addr) <= 0)
    {
        printf("This is not a valid IP address: %s\n", ip);
        return -1;
    }

    int tryNumber;
    for (tryNumber = 1; tryNumber <= JOIN_TRIES; tryNumber++)
    {
        int sockfd = socket(AF_INET, SOCK_STREAM, 0);
        if (sockfd < 0)
        {
            perror("socket creation failed");
            return -1;
        }
        if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) == 0)
        {
            printf("Connected to %s:%d\n", ip, port);
            return sockfd;
        }
        close(sockfd); // a socket that failed to connect cannot be reused, we make a new one at the next try
        printf("Could not reach the host (try %d of %d), trying again...\n", tryNumber, JOIN_TRIES);
        fflush(stdout);
        sleep(1);
    }
    return -1;
}

// Sends one line of text and adds the '\n' at the end.
// write() may write fewer bytes than we asked for, so we loop until everything is written.
// Returns 0 if everything was sent, -1 if the connection is closed.
int netSendLine(int fd, const char *line)
{
    char buf[NET_LINE_SIZE];
    int len = snprintf(buf, sizeof(buf), "%s\n", line);
    int sent = 0;

    while (sent < len)
    {
        ssize_t n = write(fd, buf + sent, len - sent);
        if (n <= 0)
        {
            return -1;
        }
        sent += n;
    }
    return 0;
}

// Reads one line (until '\n') from the socket into buf, without the '\n'.
// read() can return less data than we asked for, and TCP has no message borders (Lecture 17),
// so we read 1 byte at a time until we see the end of the line.
// Returns 0 if a line was read, -1 if the other side closed the connection.
int netRecvLine(int fd, char *buf, size_t size)
{
    size_t len = 0;
    char ch;

    while (1)
    {
        ssize_t n = read(fd, &ch, 1);
        if (n <= 0) // 0 = the other side closed the connection (end-of-file), -1 = error
        {
            return -1;
        }
        if (ch == '\n')
        {
            break;
        }
        if (len < size - 1) // keeps room for the '\0'; extra characters of a too long line are dropped
        {
            buf[len] = ch;
            len++;
        }
    }
    buf[len] = '\0';
    return 0;
}

// Closes the connection.
void netClose(int fd)
{
    if (fd >= 0)
    {
        close(fd);
    }
}
