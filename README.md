# Dots and Boxes — CMPS 241 Project (Sprint 3)

A Dots and Boxes game written in C, for two players on one machine, one player
against a hard-level bot, or two players on **two different machines over the
network** (Sprint 3). It runs in the terminal, on Alpine Linux inside a
virtual machine.

**Team:** Khaled Saber · leonardo Khayyat

## Build and run

```sh
make            # builds the game
./dotsandboxes  # plays the game
make test       # builds and runs the unit tests
make match      # plays the bot against a simple player, 200 games, and prints the result
make nettest    # plays a full network game between two processes on this machine (localhost)
make clean      # deletes the .o files and the programs
```

## How to play

- On start, pick a mode:
  - `1` two players on the same machine,
  - `2` play against the bot,
  - `3` network game, **host** (you are Player A and play first),
  - `4` network game, **join** (you are Player B): type the host's IP address.
- The board has 4 rows x 5 columns of boxes (5 rows x 6 columns of dots).
- Players A and B take turns. A move is 4 numbers: the row and column of the
  first dot, then the row and column of the second dot. Example: `0 3 1 3`
  draws a vertical line from dot (0,3) down to dot (1,3).
- The two dots must be next to each other, and the line must not be drawn yet.
- If your line completes a box, your letter goes inside it, you get 1 point
  and you play again.
- When all 20 boxes are claimed, the player with more boxes wins.

## Network game (Sprint 3)

1. On machine 1 choose `3` (host) and press Enter for the default port 5555.
   Tell the other player this machine's IP (`ip addr`, or `hostname -I`).
2. On machine 2 choose `4` (join), press Enter for the port, and type the
   host's IP address (for example `192.168.56.101`).
3. Both screens show the same board. On your turn you type a move; on the
   other player's turn you see "Waiting for Player X to play...".

How it works (Lectures 17, 18, 24, 25):

- **TCP sockets** (`net.c`): the host does `socket → bind → listen → accept`
  (like the Lecture 18 echo server), the guest does `socket → connect` (like
  the Lecture 18 TCP client; it retries 10 times, 1 second apart). Data goes
  through `write()` and `read()`.
- **Protocol**: one text line per message, `MOVE r1 c1 r2 c2` or `QUIT`.
  `read()` can return less than asked and TCP has no message borders, so we
  read until `\n`. Each machine keeps its own copy of the board and applies
  every move, so the two boards stay the same. A received move is checked
  again with `checkMove`: we never trust the network.
- **Multithreading with locks** (`receiver.c`): a receiver thread
  (`pthread_create`) reads the socket during the whole game and puts the other
  player's move in a shared "inbox". The inbox is protected by a
  `pthread_mutex_t` (critical section, Lecture 25). The game loop checks the
  inbox with the lock and sleeps 50 ms between checks, so it does not waste
  the CPU like pure busy waiting. The receiver thread also notices at once
  when the other player quits or the connection drops.
- **Clean end**: both sides always send `QUIT`, then `pthread_join` the
  receiver thread. The guest closes first and the host waits for `read()` to
  return 0, so the host's port is free again right away for the next game.

See `docs/network_setup.md` for the VM network settings.

## Files

| File | What it does |
|---|---|
| `board.h`, `board.c` | Board data (lines, box owners, scores) and the rules: check a move, draw a line, complete boxes |
| `display.h`, `display.c` | Printing the board, the scores, error messages and the winner |
| `input.h`, `input.c` | Reading a move safely with `fgets` + `sscanf` |
| `bot.h`, `bot.c` | The hard-level bot: completes boxes, avoids giving them away, and searches ahead near the end of the game |
| `bot_match.c` | Plays the bot against a simple player 200 times and prints wins/ties/losses (`make match`) |
| `net.h`, `net.c` | TCP sockets: host a game, join a game, send and receive one line of text |
| `receiver.h`, `receiver.c` | The receiver thread and the inbox shared with the game loop, protected by a mutex |
| `netgame.h`, `netgame.c` | The network game loop: whose turn it is, send our move, wait for the other player's move |
| `main.c` | The mode menu and the local game loop: turns, extra turn after completing a box, end of the game |
| `test_board.c` | Unit tests for the rules (uses `assert`) |
| `Makefile` | Builds the game, the tests, the bot match and the network test |
| `tests/net_selftest.sh` | Plays a full network game on localhost (`make nettest`), optionally under Valgrind or Helgrind |
| `tests/net_moves_host.txt`, `tests/net_moves_guest.txt` | The moves of each player for the network test |
| `docs/network_setup.md` | How to connect the two VMs so they can play over the network |
| `docs/alpine_setup.md` | How we set up the Alpine VM so it starts the game at boot |
| `docs/bot_game_moves.txt` | A captured game used to reproduce the GDB/Valgrind sessions in the report |

## Checking and debugging

```sh
valgrind --leak-check=full ./dotsandboxes   # memory errors and leaks
gdb ./dotsandboxes                          # step through the code
sh tests/net_selftest.sh valgrind           # network game, both players under Valgrind
sh tests/net_selftest.sh helgrind           # network game under Helgrind (Valgrind's thread checker: data races)
```

In GDB, `info threads` shows the two threads of a network game (the game loop
and the receiver thread), and `thread 2` + `bt` shows the receiver blocked in
`read()`.

## Complexity of checking for a completed box

A new line can only complete the boxes that touch it: at most 2 boxes
(above and below a horizontal line, left and right of a vertical line).
`applyMove` checks only those 2 boxes, 4 sides each, so the check takes
constant time, **O(1)** per move, instead of scanning the whole board
(O(rows x columns)).

## Complexity of the network part

- Sending a move: one line of at most ~20 bytes, **O(1)**.
- Receiving a move: `netRecvLine` reads one byte at a time until `\n`, so it is
  O(length of the line), which is at most ~20 bytes: **O(1)** per move.
- Checking the received move and completed boxes: **O(1)** (same as above).
- A whole game has 49 lines, so 49 messages: **O(L)** for L lines on the board.
