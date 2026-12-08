CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -pedantic -O2
COMMON = ../task_12

all: myshell

myshell: shell.c $(COMMON)/parseline.c $(COMMON)/promptline.c $(COMMON)/shell.h
	$(CC) $(CFLAGS) -I$(COMMON) -o myshell shell.c $(COMMON)/parseline.c $(COMMON)/promptline.c

clean:
	rm -f myshell

.PHONY: all clean
