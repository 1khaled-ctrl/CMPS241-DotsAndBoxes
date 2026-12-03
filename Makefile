# Makefile for Dots and Boxes (CMPS 241 project)
#   make         builds the game: ./dotsandboxes
#   make test    builds and runs the unit tests
#   make match   builds and runs the bot vs. simple-player match (200 games)
#   make nettest plays a full network game between two processes on this machine (localhost)
#   make clean   deletes the .o files and the programs

CC = gcc
CFLAGS = -Wall -Werror -g -std=c11 -pthread -c
LDFLAGS = -pthread

SOURCES = main.c board.c display.c input.c bot.c net.c receiver.c netgame.c
OBJECTS = $(SOURCES:.c=.o)
OUTPUT = dotsandboxes
TEST_OUTPUT = test_board
MATCH_OUTPUT = bot_match

$(OUTPUT): $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^

main.o: main.c board.h display.h input.h bot.h netgame.h
	$(CC) $(CFLAGS) -o $@ $<

board.o: board.c board.h
	$(CC) $(CFLAGS) -o $@ $<

display.o: display.c display.h board.h
	$(CC) $(CFLAGS) -o $@ $<

input.o: input.c input.h
	$(CC) $(CFLAGS) -o $@ $<

bot.o: bot.c bot.h board.h
	$(CC) $(CFLAGS) -o $@ $<

net.o: net.c net.h
	$(CC) $(CFLAGS) -o $@ $<

receiver.o: receiver.c receiver.h net.h
	$(CC) $(CFLAGS) -o $@ $<

netgame.o: netgame.c netgame.h board.h display.h input.h net.h receiver.h
	$(CC) $(CFLAGS) -o $@ $<

test: $(TEST_OUTPUT)
	./$(TEST_OUTPUT)

$(TEST_OUTPUT): test_board.o board.o
	$(CC) -o $@ $^

test_board.o: test_board.c board.h
	$(CC) $(CFLAGS) -o $@ $<

nettest: $(OUTPUT)
	sh tests/net_selftest.sh

match: $(MATCH_OUTPUT)
	./$(MATCH_OUTPUT)

$(MATCH_OUTPUT): bot_match.o board.o bot.o
	$(CC) -o $@ $^

bot_match.o: bot_match.c board.h bot.h
	$(CC) $(CFLAGS) -o $@ $<

.PHONY: clean test match nettest
clean:
	rm -f *.o $(OUTPUT) $(TEST_OUTPUT) $(MATCH_OUTPUT) tests/host_output.txt tests/guest_output.txt
