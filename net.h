#ifndef NET_H_
#define NET_H_

#include <stddef.h>

#define DEFAULT_PORT 5555 // is the port used to connect
#define NET_LINE_SIZE 64 // is the buffer size for short messages

int netHost(int port); // create the connection
int netJoin(const char *ip, int port);
int netSendLine(int fd, const char *line); //send and receive messages through it   
int netRecvLine(int fd, char *buf, size_t size);
void netClose(int fd); //closes the connection

#endif  // NET_H_
