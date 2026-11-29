#include <stdio.h>
#include <stdlib.h>
#include "board.h"
#include "bot.h"

#define GAMES 200
#define SEED 12345

// Counts how many sides of a box are already drawn.
static int sidesOfBox(const Board *b, int r, int c)
{
    return b->hLines[r][c] + b->hLines[r + 1][c] + b->vLines[r][c] + b->vLines[r][c + 1];
}

// Tells if a box next to the line from r1,c1 to r2,c2 already has the given number of sides.
static int touchesBoxWithSides(const Board *b, int r1, int c1, int r2, int c2, int sides)
{
    if (r1 == r2)
    {
        if (r1 > 0 && sidesOfBox(b, r1 - 1, c1) == sides)
        {
            return 1;
        }
        if (r1 < BOX_ROWS && sidesOfBox(b, r1, c1) == sides)
        {
            return 1;
        }
        return 0;
    }
    if (c1 > 0 && sidesOfBox(b, r1, c1 - 1) == sides)
    {
        return 1;
    }
    if (c1 < BOX_COLS && sidesOfBox(b, r1, c1) == sides)
    {
        return 1;
    }
    return 0;
}

// The simple player: takes a box when it can, otherwise draws a random safe line, otherwise any random line.
static void simpleMove(const Board *b, int *r1, int *c1, int *r2, int *c2)
{
    int moves[49][4];
    int count = 0;
    int rule, i, r, c;

    for (r = 0; r < DOT_ROWS; r++)
    {
        for (c = 0; c < BOX_COLS; c++)
        {
            if (!b->hLines[r][c])
            {
                moves[count][0] = r;
                moves[count][1] = c;
                moves[count][2] = r;
                moves[count][3] = c + 1;
                count++;
            }
        }
    }
    for (r = 0; r < BOX_ROWS; r++)
    {
        for (c = 0; c < DOT_COLS; c++)
        {
            if (!b->vLines[r][c])
            {
                moves[count][0] = r;
                moves[count][1] = c;
                moves[count][2] = r + 1;
                moves[count][3] = c;
                count++;
            }
        }
    }

    for (rule = 1; rule <= 3; rule++)
    {
        int good[49];
        int found = 0;

        for (i = 0; i < count; i++)
        {
            int *m = moves[i];
            if ((rule == 1 && touchesBoxWithSides(b, m[0], m[1], m[2], m[3], 3))
                || (rule == 2 && !touchesBoxWithSides(b, m[0], m[1], m[2], m[3], 2))
                || rule == 3)
            {
                good[found] = i;
                found++;
            }
        }
        if (found > 0)
        {
            int *m = moves[good[rand() % found]];
            *r1 = m[0];
            *c1 = m[1];
            *r2 = m[2];
            *c2 = m[3];
            return;
        }
    }
}

// Plays one game. botIsA says which side the bot plays. Returns the bot's boxes minus the simple player's boxes.
static int playGame(int botIsA)
{
    Board board;
    char player = 'A';
    int r1, c1, r2, c2;

    initBoard(&board);
    while (!isGameOver(&board))
    {
        int botTurn = (player == 'A') == botIsA;

        if (botTurn)
        {
            botMove(&board, &r1, &c1, &r2, &c2);
        }
        else
        {
            simpleMove(&board, &r1, &c1, &r2, &c2);
        }
        if (applyMove(&board, r1, c1, r2, c2, player) == 0)
        {
            player = (player == 'A') ? 'B' : 'A';
        }
    }
    if (botIsA)
    {
        return board.scoreA - board.scoreB;
    }
    return board.scoreB - board.scoreA;
}

// Plays GAMES games against the simple player, the bot starting every other game, and prints the results.
int main()
{
    int wins = 0, ties = 0, losses = 0, total = 0;
    int game;

    srand(SEED);
    for (game = 0; game < GAMES; game++)
    {
        int result = playGame(game % 2 == 0);

        total += result;
        if (result > 0)
        {
            wins++;
        }
        else if (result == 0)
        {
            ties++;
        }
        else
        {
            losses++;
        }
    }
    printf("Bot against the simple player, %d games:\n", GAMES);
    printf("  %d wins, %d ties, %d losses\n", wins, ties, losses);
    printf("  average result: %+.2f boxes per game\n", (double)total / GAMES);
    return 0;
}
