CC     = gcc
CFLAGS = -Wall -Wextra -pthread -Iinclude
SRC    = $(wildcard src/*.c)
HDR    = $(wildcard include/*.h)
BIN    = trivia

all: $(BIN)

$(BIN): $(SRC) $(HDR)
	$(CC) $(CFLAGS) -o $@ $(SRC)

.PHONY: all