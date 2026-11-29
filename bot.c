#include <stdlib.h>
#include <string.h>
#include "bot.h"

#define TOTAL_LINES (DOT_ROWS * BOX_COLS + BOX_ROWS * DOT_COLS)
#define SEARCH_LIMIT 20
#define NOT_SOLVED 127

// One line of the board, given by its two dots (the first dot is the top one or the left one).
typedef struct line
{
    int r1;
    int c1;
    int r2;
    int c2;
} Line;

// What the end-game search needs: how many lines are left, the boxes next to each of these lines,
// the lines that each box still needs, and a table that remembers every position already solved.
typedef struct search
{
    int count;
    int lineBoxes[SEARCH_LIMIT][2];
    int boxNeeds[TOTAL_BOXES];
    signed char *solved;
} Search;

static int bestResult(Search *s, int drawn);

// Counts how many sides of a box are already drawn.
static int sidesOfBox(const Board *b, int r, int c)
{
    return b->hLines[r][c] + b->hLines[r + 1][c] + b->vLines[r][c] + b->vLines[r][c + 1];
}

// Finds the boxes on the two sides of a line (only 1 box for a line on the edge). Returns how many.
static int boxesNextTo(Line m, int boxR[2], int boxC[2])
{
    int n = 0;

    if (m.r1 == m.r2)
    {
        if (m.r1 > 0)
        {
            boxR[n] = m.r1 - 1;
            boxC[n] = m.c1;
            n++;
        }
        if (m.r1 < BOX_ROWS)
        {
            boxR[n] = m.r1;
            boxC[n] = m.c1;
            n++;
        }
    }
    else
    {
        if (m.c1 > 0)
        {
            boxR[n] = m.r1;
            boxC[n] = m.c1 - 1;
            n++;
        }
        if (m.c1 < BOX_COLS)
        {
            boxR[n] = m.r1;
            boxC[n] = m.c1;
            n++;
        }
    }
    return n;
}

// Tells if a box next to the line already has the given number of sides.
static int touchesBoxWithSides(const Board *b, Line m, int sides)
{
    int boxR[2];
    int boxC[2];
    int n = boxesNextTo(m, boxR, boxC);
    int i;

    for (i = 0; i < n; i++)
    {
        if (sidesOfBox(b, boxR[i], boxC[i]) == sides)
        {
            return 1;
        }
    }
    return 0;
}

// Lists every line that is not drawn yet: the horizontal lines row by row, then the vertical lines. Returns how many.
static int freeLines(const Board *b, Line list[])
{
    int r, c;
    int count = 0;

    for (r = 0; r < DOT_ROWS; r++)
    {
        for (c = 0; c < BOX_COLS; c++)
        {
            if (!b->hLines[r][c])
            {
                Line m = {r, c, r, c + 1};
                list[count] = m;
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
                Line m = {r, c, r + 1, c};
                list[count] = m;
                count++;
            }
        }
    }
    return count;
}

// Draws the line on a copy of the board, then lets the opponent close every box he can.
// Returns how many boxes the opponent gets.
static int boxesGivenAway(const Board *b, Line m)
{
    Board copy = *b;
    Line list[TOTAL_LINES];
    int given = 0;
    int found = 1;
    int count, i;

    applyMove(&copy, m.r1, m.c1, m.r2, m.c2, 'B');
    while (found)
    {
        found = 0;
        count = freeLines(&copy, list);
        for (i = 0; i < count; i++)
        {
            if (touchesBoxWithSides(&copy, list[i], 3))
            {
                given += applyMove(&copy, list[i].r1, list[i].c1, list[i].r2, list[i].c2, 'A');
                found = 1;
                break;
            }
        }
    }
    return given;
}

// Picks a move with three rules: close a box if possible, otherwise draw a safe line
// (one that does not make a box with 3 sides), otherwise draw the line that gives the opponent the fewest boxes.
static Line ruleMove(const Board *b, const Line list[], int count)
{
    Line best = list[0];
    int fewest;
    int i;

    for (i = 0; i < count; i++)
    {
        if (touchesBoxWithSides(b, list[i], 3))
        {
            return list[i];
        }
    }
    for (i = 0; i < count; i++)
    {
        if (!touchesBoxWithSides(b, list[i], 2))
        {
            return list[i];
        }
    }
    fewest = boxesGivenAway(b, list[0]);
    for (i = 1; i < count; i++)
    {
        int given = boxesGivenAway(b, list[i]);
        if (given < fewest)
        {
            fewest = given;
            best = list[i];
        }
    }
    return best;
}

// Prepares the search: gives each line left a number from 0 to count - 1, finds the boxes next to each line,
// and for each box marks the lines it still needs (one bit per line).
static void prepareSearch(Search *s, const Line list[], int count)
{
    int i, j, box;

    s->count = count;
    for (box = 0; box < TOTAL_BOXES; box++)
    {
        s->boxNeeds[box] = 0;
    }
    for (i = 0; i < count; i++)
    {
        int boxR[2];
        int boxC[2];
        int n = boxesNextTo(list[i], boxR, boxC);

        for (j = 0; j < 2; j++)
        {
            if (j < n)
            {
                box = boxR[j] * BOX_COLS + boxC[j];
                s->lineBoxes[i][j] = box;
                s->boxNeeds[box] |= 1 << i;
            }
            else
            {
                s->lineBoxes[i][j] = -1;
            }
        }
    }
}

// Counts the boxes that line number i closes, when the lines marked in 'drawn' are already drawn.
static int boxesClosedBy(const Search *s, int drawn, int i)
{
    int after = drawn | (1 << i);
    int closed = 0;
    int j;

    for (j = 0; j < 2; j++)
    {
        int box = s->lineBoxes[i][j];
        if (box >= 0 && (after & s->boxNeeds[box]) == s->boxNeeds[box])
        {
            closed++;
        }
    }
    return closed;
}

// The result of drawing line number i for the player whose turn it is.
// A player who closes a box plays again; otherwise the opponent plays next, and his gain is our loss.
static int resultOfMove(Search *s, int drawn, int i)
{
    int closed = boxesClosedBy(s, drawn, i);

    if (closed > 0)
    {
        return closed + bestResult(s, drawn | (1 << i));
    }
    return -bestResult(s, drawn | (1 << i));
}

// Tries every way the rest of the game can go and returns the best result for the player whose turn it is:
// the boxes he will win minus the boxes he will lose from now on. Each solved position is written in the table,
// so no position is ever solved twice.
static int bestResult(Search *s, int drawn)
{
    int all = (1 << s->count) - 1;
    int best = -TOTAL_BOXES - 1;
    int i;

    if (drawn == all)
    {
        return 0;
    }
    if (s->solved[drawn] != NOT_SOLVED)
    {
        return s->solved[drawn];
    }
    for (i = 0; i < s->count; i++)
    {
        if (!(drawn & (1 << i)))
        {
            int result = resultOfMove(s, drawn, i);
            if (result > best)
            {
                best = result;
            }
        }
    }
    s->solved[drawn] = best;
    return best;
}

// Picks the move with the best result by trying every way the rest of the game can go.
static Line searchMove(const Board *b, const Line list[], int count)
{
    Search s;
    Line best = list[0];
    int bestScore = -TOTAL_BOXES - 1;
    int i;

    s.solved = malloc(1 << count);
    if (s.solved == NULL)
    {
        return ruleMove(b, list, count);
    }
    memset(s.solved, NOT_SOLVED, 1 << count);
    prepareSearch(&s, list, count);
    for (i = 0; i < count; i++)
    {
        int result = resultOfMove(&s, 0, i);
        if (result > bestScore)
        {
            bestScore = result;
            best = list[i];
        }
    }
    free(s.solved);
    return best;
}

// Picks the bot's move. While many lines are left it follows the three rules;
// when SEARCH_LIMIT lines or fewer are left, it tries every way the game can end and plays the best move.
void botMove(const Board *b, int *r1, int *c1, int *r2, int *c2)
{
    Line list[TOTAL_LINES];
    int count = freeLines(b, list);
    Line choice;

    if (count == 0)
    {
        return;
    }
    if (count <= SEARCH_LIMIT)
    {
        choice = searchMove(b, list, count);
    }
    else
    {
        choice = ruleMove(b, list, count);
    }
    *r1 = choice.r1;
    *c1 = choice.c1;
    *r2 = choice.r2;
    *c2 = choice.c2;
}
