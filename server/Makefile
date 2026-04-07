CC=gcc
CFLAGS=-pthread

all: server

server: server.c game.c log.c
	$(CC) server.c game.c log.c -o server $(CFLAGS)

clean:
	rm -f server