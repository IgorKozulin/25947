CC = gcc
CFLAGS = -std=c99 -Wall -Wextra
LDLIBS = $(shell uname -s | sed -n 's/SunOS/-lsocket -lnsl/p')

all: server client

server: server.c socket_common.h
	$(CC) $(CFLAGS) server.c -o server $(LDLIBS)

client: client.c socket_common.h
	$(CC) $(CFLAGS) client.c -o client $(LDLIBS)
