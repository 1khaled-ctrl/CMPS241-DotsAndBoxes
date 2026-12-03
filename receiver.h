#ifndef RECEIVER_H_
#define RECEIVER_H_

#include <pthread.h>

// The mailbox shared by the two threads:
// - the receiver thread reads the other player's messages from the socket and puts the move here,
// - the main thread (the game loop) takes the move from here when it is the other player's turn.
// The fields below "lock" are shared data, so they are only read or changed while holding the lock.
struct inbox
{
    int fd;                  // the socket to the other player
    pthread_t thread;        // the receiver thread
    int isHost;              // 1 on the host: after QUIT it keeps reading until the guest closes (see receiver.c)
    pthread_mutex_t lock;    // protects the fields below (the critical section)
    int hasMove;             // 1 = a move is waiting to be taken by the game loop
    int r1, c1, r2, c2;      // the waiting move
    int peerGone;            // 1 = the other player quit or the connection was lost
};

typedef struct inbox Inbox;

int startReceiver(Inbox *in, int fd, int isHost);
int waitForPeerMove(Inbox *in, int *r1, int *c1, int *r2, int *c2);
int isPeerGone(Inbox *in);
void stopReceiver(Inbox *in);

#endif  // RECEIVER_H_
