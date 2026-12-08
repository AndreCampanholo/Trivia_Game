CC     = gcc
CFLAGS = -Wall -Wextra -pthread -Iinclude
SRC    = $(wildcard src/*.c)
HDR    = $(wildcard include/*.h)

# No Windows (MSYS2/MinGW), o GNU Make já define a variável de ambiente
# OS=Windows_NT, então o binário final ganha a extensão .exe automaticamente.
ifeq ($(OS),Windows_NT)
	BIN = trivia.exe
else
	BIN = trivia
endif

all: $(BIN)

$(BIN): $(SRC) $(HDR)
	$(CC) $(CFLAGS) -o $@ $(SRC)

clean:
	rm -f trivia trivia.exe

.PHONY: all clean