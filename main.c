#include <stdio.h>
#include <stdlib.h>
#include "board.h"
#include "display.h"
#include "input.h"
#include "bot.h"
#include "netgame.h"

#define MODE_TWO_PLAYERS 1
#define MODE_BOT 2
#define MODE_HOST 3
#define MODE_JOIN 4

// Returns the player whose turn comes next.
static char otherPlayer(char player)
{
    if (player == 'A')
    {
        return 'B';
    }
    return 'A';
}

// Asks the player to choose the game mode. Returns 1 to 4 (see the MODE_ numbers above).
static int askMode()
{
    char line[8];
    char extra;

    printf("Select mode:\n");
    printf("  1 - Two players (same machine)\n");
    printf("  2 - Play against bot\n");
    printf("  3 - Network game: host (you are Player A)\n");
    printf("  4 - Network game: join (you are Player B)\n");
    printf("Enter 1, 2, 3 or 4: ");

    while (1)
    {
        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            return MODE_TWO_PLAYERS;
        }
        int choice;
        if (sscanf(line, "%d %c", &choice, &extra) == 1 && choice >= MODE_TWO_PLAYERS && choice <= MODE_JOIN)
        {
            return choice;
        }
        printf("Please enter 1, 2, 3 or 4: ");
    }
}

// Runs the game: players take turns drawing lines until every box is taken, then the winner is announced.
// A player who closes a box plays again. In bot mode, Player B is the bot.
int main()
{
    Board board;
    char player = 'A';
    int r1, c1, r2, c2;

    int mode = askMode();
    if (mode == MODE_HOST || mode == MODE_JOIN)
    {
        return playNetworkGame(mode == MODE_HOST); // Sprint 3: the two players are on two different machines
    }
    int botMode = (mode == MODE_BOT);

    initBoard(&board);
    printBoard(&board);

    while (!isGameOver(&board))
    {
        if (botMode && player == 'B')
        {
            printf("Bot's turn.\n");
            botMove(&board, &r1, &c1, &r2, &c2);
            printf("Bot plays: %d %d -> %d %d\n", r1, c1, r2, c2);
        }
        else
        {
            printf("Player %c's turn. Enter the row and column of the first dot (e.g., A0 -> 0 0) and second dot:\n", player);

            InputStatus input = readMove(&r1, &c1, &r2, &c2);
            if (input == INPUT_END)
            {
                printf("\nNo more input. The game was stopped.\n");
                return EXIT_FAILURE;
            }
            if (input == INPUT_BAD)
            {
                printf("Invalid input: type 4 numbers, for example: 0 0 0 1\n");
                continue;
            }

            MoveStatus status = checkMove(&board, r1, c1, r2, c2);
            if (status != MOVE_OK)
            {
                printMoveError(status);
                continue;
            }
        }

        int completed = applyMove(&board, r1, c1, r2, c2, player);
        printScores(&board);
        printBoard(&board);

        if (completed == 0) // If completed == 0, otherPlayer() switches the turn. Otherwise, the same player plays again.
        {
            player = otherPlayer(player);
        }
        //Otherwise, the same player goes again
    }

    printWinner(&board);
    return EXIT_SUCCESS;
}
