#ifndef DISPLAY_H_
#define DISPLAY_H_
// it sperates the user interface from the actual logic of game
#include "board.h"

void printBoard(const Board *b);
void printScores(const Board *b);
void printMoveError(MoveStatus status);
void printWinner(const Board *b);

#endif  // DISPLAY_H_
