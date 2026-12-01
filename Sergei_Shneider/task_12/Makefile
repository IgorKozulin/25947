CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -DDEBUG

myshell: shell.c promptline.c parseline.c shell.h
	$(CC) $(CFLAGS) -o myshell shell.c promptline.c parseline.c

clean:
	rm -f myshell

.PHONY: clean
