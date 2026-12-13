CC = gcc
CFLAGS = -O2 -Wall -Wextra -DDEBUG

all: myshell

myshell: shell.c promptline.c parseline.c shell.h
	$(CC) $(CFLAGS) shell.c promptline.c parseline.c -o myshell

clean:
	rm -f myshell *.o

