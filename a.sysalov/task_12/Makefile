CC = gcc
CFLAGS = -O2 -Wall -Wextra
TARGET = shell
SRC = shell.c parseline.c promptline.c

all: $(TARGET)

$(TARGET): $(SRC) shell.h
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET)

.PHONY: all clean
