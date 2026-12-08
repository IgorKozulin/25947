CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -pedantic -O2

all: myshell

myshell: shell.c parseline.c promptline.c shell.h
	$(CC) $(CFLAGS) -o myshell shell.c parseline.c promptline.c

clean:
	rm -f myshell

.PHONY: all clean
