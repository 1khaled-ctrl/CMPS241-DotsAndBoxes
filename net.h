#ifndef NET_H_
#define NET_H_

#include <stddef.h>

#define DEFAULT_PORT 5555
#define NET_LINE_SIZE 64

int netHost(int port);
int netJoin(const char *ip, int port);
int netSendLine(int fd, const char *line);
int netRecvLine(int fd, char *buf, size_t size);
void netClose(int fd);

#endif  // NET_H_
