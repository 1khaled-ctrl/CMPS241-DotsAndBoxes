#ifndef RECEIVER_H_
#define RECEIVER_H_

#include <pthread.h>

//2 threads : user interface and board updates, and one for receiving messages from the network. 
//The receiver thread continuously listens for messages from the other player and places incoming moves in the shared mailbox, called Inbox.
struct inbox
{
    int fd;                  // the socket to the other player
    pthread_t thread;        // the receiver thread
    int isHost;              // 1 on the host: after QUIT it keeps reading until the guest closes
    pthread_mutex_t lock;    // protects the fields below (the critical section)
    int hasMove;             // 1 = a move is waiting to be taken by the game loop
    int r1, c1, r2, c2;      // the waiting move
    int peerGone;            // 1 = the other player quit or the connection was lost
};

//Think of it as a lock that allows only one thread at a time to access a protected shared resource.
typedef struct inbox Inbox;

int startReceiver(Inbox *in, int fd, int isHost);
int waitForPeerMove(Inbox *in, int *r1, int *c1, int *r2, int *c2);
int isPeerGone(Inbox *in);
void stopReceiver(Inbox *in);

#endif  // RECEIVER_H_
