CC = gcc
CFLAGS = -O2 -Wall -Wextra -D_POSIX_C_SOURCE=200112L
LDFLAGS = -lsocket -lnsl -lrt

all: server client

server: server.c
	$(CC) $(CFLAGS) server.c -o server $(LDFLAGS)

client: client.c
	$(CC) $(CFLAGS) client.c -o client $(LDFLAGS)

clean:
	rm -f server client socket

