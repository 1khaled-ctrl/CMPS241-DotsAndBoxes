#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "netgame.h"
#include "board.h"
#include "display.h"
#include "input.h"
#include "net.h"
#include "receiver.h"

#define TEXT_SIZE 64

// Returns the player whose turn comes next.
static char otherPlayer(char player)
{
    if (player == 'A')
    {
        return 'B';
    }
    return 'A';
}

// Reads one line from the keyboard into text, without the '\n'. Returns 0 if ok, -1 if the input was closed.
static int readText(char *text, int size)
{
    if (fgets(text, size, stdin) == NULL)
    {
        return -1;
    }
    text[strcspn(text, "\r\n")] = '\0';
    return 0;
}

// Asks for the port. Pressing Enter keeps the default port. Returns -1 if the input was closed.
static int askPort()
{
    char text[TEXT_SIZE];
    char extra;
    int port;

    while (1)
    {
        printf("Port (press Enter for %d): ", DEFAULT_PORT);
        fflush(stdout);
        if (readText(text, sizeof(text)) < 0)
        {
            return -1;
        }
        if (text[0] == '\0')
        {
            return DEFAULT_PORT;
        }
        if (sscanf(text, "%d %c", &port, &extra) == 1 && port >= 1024 && port <= 65535) // ports under 1024 need root
        {
            return port;
        }
        printf("The port must be a number from 1024 to 65535.\n");
    }
}

// Opens the connection: the host waits for the guest, the guest connects to the host's IP.
// Returns the socket, or -1 if it failed.
static int connectToPeer(int isHost)
{
    int port = askPort();
    if (port < 0)
    {
        return -1;
    }

    if (isHost)
    {
        printf("Tell the other player this machine's IP address (see it with: ip addr) and the port %d.\n", port);
        return netHost(port);
    }

    char ip[TEXT_SIZE];
    printf("IP address of the host (for example 192.168.56.101): ");
    fflush(stdout);
    if (readText(ip, sizeof(ip)) < 0)
    {
        return -1;
    }
    return netJoin(ip, port);
}

// Our turn: reads a valid move from the keyboard and sends it to the other player.
// Returns 1 if a move was played, 0 if we stopped (closed input) or the other player is gone.
static int playLocalTurn(const Board *board, Inbox *in, char me, int *r1, int *c1, int *r2, int *c2)
{
    while (1)
    {
        printf("Your turn (Player %c). Enter the row and column of the first dot (e.g., A0 -> 0 0) and second dot:\n", me);
        fflush(stdout);

        InputStatus input = readMove(r1, c1, r2, c2);
        if (input == INPUT_END)
        {
            printf("\nNo more input. Leaving the game.\n");
            return 0;
        }
        if (isPeerGone(in)) // the receiver thread saw the other player leave while we were typing
        {
            printf("The other player left the game.\n");
            return 0;
        }
        if (input == INPUT_BAD)
        {
            printf("Invalid input: type 4 numbers, for example: 0 0 0 1\n");
            continue;
        }

        MoveStatus status = checkMove(board, *r1, *c1, *r2, *c2);
        if (status != MOVE_OK)
        {
            printMoveError(status);
            continue;
        }

        char message[NET_LINE_SIZE];
        snprintf(message, sizeof(message), "MOVE %d %d %d %d", *r1, *c1, *r2, *c2);
        if (netSendLine(in->fd, message) < 0)
        {
            printf("Connection lost: the move could not be sent.\n");
            return 0;
        }
        return 1;
    }
}

// The other player's turn: waits for their move from the receiver thread and checks it with the same rules.
// Returns 1 if a valid move arrived, 0 if the other player is gone or sent a wrong move.
static int playRemoteTurn(const Board *board, Inbox *in, char them, int *r1, int *c1, int *r2, int *c2)
{
    printf("Waiting for Player %c to play...\n", them);
    fflush(stdout);

    if (!waitForPeerMove(in, r1, c1, r2, c2))
    {
        printf("The other player left the game.\n");
        return 0;
    }
    if (checkMove(board, *r1, *c1, *r2, *c2) != MOVE_OK) // we never trust the network: a move is checked on both sides
    {
        printf("The other player sent an invalid move (%d %d -> %d %d). Ending the game.\n", *r1, *c1, *r2, *c2);
        return 0;
    }
    printf("Player %c plays: %d %d -> %d %d\n", them, *r1, *c1, *r2, *c2);
    return 1;
}

// Runs the network game. Each machine keeps its own copy of the board and applies every move,
// its own moves and the ones received, so both boards stay the same. Same rules as Sprint 1:
// a player who closes a box plays again.
int playNetworkGame(int isHost)
{
    int fd = connectToPeer(isHost);
    if (fd < 0)
    {
        printf("Could not start the network game.\n");
        return EXIT_FAILURE;
    }

    Inbox inbox;
    if (startReceiver(&inbox, fd, isHost) != 0)
    {
        printf("Could not start the receiver thread.\n");
        netClose(fd);
        return EXIT_FAILURE;
    }

    char me = isHost ? 'A' : 'B';
    char player = 'A';
    int finished = 1;
    int r1, c1, r2, c2;
    Board board;

    printf("You are Player %c. Player A plays first.\n", me);
    initBoard(&board);
    printBoard(&board);

    while (!isGameOver(&board))
    {
        int played;
        if (player == me)
        {
            played = playLocalTurn(&board, &inbox, me, &r1, &c1, &r2, &c2);
        }
        else
        {
            played = playRemoteTurn(&board, &inbox, player, &r1, &c1, &r2, &c2);
        }
        if (!played)
        {
            finished = 0;
            break;
        }

        int completed = applyMove(&board, r1, c1, r2, c2, player);
        printScores(&board);
        printBoard(&board);

        if (completed == 0)
        {
            player = otherPlayer(player);
        }
    }

    if (finished)
    {
        printWinner(&board);
        if (board.scoreA != board.scoreB)
        {
            char winner = board.scoreA > board.scoreB ? 'A' : 'B';
            printf(winner == me ? "You won!\n" : "You lost.\n");
        }
    }

    // We always say goodbye with QUIT (game over, we left, or a wrong move), even if the other player already
    // sent theirs: each side waits for the other's QUIT, so skipping it would make both sides wait forever
    // (a deadlock, Lecture 25). Then we wait for OUR receiver thread to end.
    netSendLine(fd, "QUIT");
    stopReceiver(&inbox); // pthread_join: wait for the receiver thread before closing the socket it reads from
    netClose(fd);
    return finished ? EXIT_SUCCESS : EXIT_FAILURE;
}
