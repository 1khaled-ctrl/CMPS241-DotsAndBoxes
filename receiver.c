#define _DEFAULT_SOURCE // needed for usleep when we compile with -std=c11

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "receiver.h"
#include "net.h"

#define WAIT_STEP_US 50000 // while waiting, we check the inbox every 50 ms and sleep in between

//wait until the inbox is empty, then safely store the new move using a mutex
static void putMove(Inbox *in, int r1, int c1, int r2, int c2)
{
    while (1)
    { 
        pthread_mutex_lock(&in->lock); //lock the inbox so only one thread can use it at a time.
        if (!in->hasMove)
        {
            in->r1 = r1;
            in->c1 = c1;
            in->r2 = r2;
            in->c2 = c2;
            in->hasMove = 1;
             pthread_mutex_unlock(&in->lock); //release it so the other thread can use it.
            return;
        }
        pthread_mutex_unlock(&in->lock);
        usleep(WAIT_STEP_US);
    }
}

//Continuously receives the opponent's moves, stores them in the inbox, and detects disconnections.
static void *receiverLoop(void *arg)
{
    Inbox *in = arg;
    char line[NET_LINE_SIZE];

    while (netRecvLine(in->fd, line, sizeof(line)) == 0) // read() blocks here, but only this thread waits
    {
        int r1, c1, r2, c2;
        char extra;

        if (sscanf(line, "MOVE %d %d %d %d %c", &r1, &c1, &r2, &c2, &extra) == 4)
        {
            putMove(in, r1, c1, r2, c2);
        }
        else if (strcmp(line, "QUIT") == 0)
        {
            pthread_mutex_lock(&in->lock);
            in->peerGone = 1;
            pthread_mutex_unlock(&in->lock);
            if (!in->isHost)
            {
                break;
            }
            // The host keeps reading until read() returns 0 (end-of-file), meaning the guest closed first.
            // The side that closes first keeps the port blocked for about a minute (TCP TIME_WAIT); this way it
            // is the guest's random port and not the host's port 5555, so the host can start a new game at once.
        }
        // any other message is ignored
    }

    // we get here when the other player sent QUIT or closed the connection
    pthread_mutex_lock(&in->lock);
    in->peerGone = 1;
    pthread_mutex_unlock(&in->lock);
    return NULL;
}

//Initializes the inbox and mutex, then starts the receiver thread to receive incoming messages.
int startReceiver(Inbox *in, int fd, int isHost)
{
    in->fd = fd;
    in->isHost = isHost;
    in->hasMove = 0;
    in->peerGone = 0;
    pthread_mutex_init(&in->lock, NULL);

    if (pthread_create(&in->thread, NULL, receiverLoop, in) != 0)
    {
        pthread_mutex_destroy(&in->lock);
        return -1;
    }
    return 0;
}

//Waits for the opponent's move, safely retrieves it from the inbox, or returns 0 if the opponent disconnects.
int waitForPeerMove(Inbox *in, int *r1, int *c1, int *r2, int *c2)
{
    while (1)
    {
        pthread_mutex_lock(&in->lock);
        if (in->hasMove)
        {
            *r1 = in->r1;
            *c1 = in->c1;
            *r2 = in->r2;
            *c2 = in->c2;
            in->hasMove = 0;
            pthread_mutex_unlock(&in->lock);
            return 1;
        }
        if (in->peerGone)
        {
            pthread_mutex_unlock(&in->lock);
            return 0;
        }
        pthread_mutex_unlock(&in->lock); // never sleep while holding the lock: the receiver thread needs it
        usleep(WAIT_STEP_US);
    }
}

// Tells (safely, with the lock) if the other player left the game.
int isPeerGone(Inbox *in)
{
    pthread_mutex_lock(&in->lock);
    int gone = in->peerGone;
    pthread_mutex_unlock(&in->lock);
    return gone;
}

// Waits for the receiver thread to end (pthread_join), then destroys the lock.
// The thread ends when the other player sends QUIT (guest) or closes the connection (host). Both players send
// QUIT when they leave (see netgame.c), and the guest closes right after, so neither side waits forever.
void stopReceiver(Inbox *in)
{
    pthread_join(in->thread, NULL);
    pthread_mutex_destroy(&in->lock);
}
