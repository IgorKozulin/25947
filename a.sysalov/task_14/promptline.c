#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include "shell.h"

int promptline(const char *prompt, char *line, int size)
{
    if (isatty(STDIN_FILENO)) {
        fputs(prompt, stdout);
        fflush(stdout);
    }
    int length = 0;
    int overflow = 0;
    int ended_by_newline = 0;
    while (1) {
        char symbol;
        ssize_t result = read(STDIN_FILENO, &symbol, 1);
        if (result == -1 && errno == EINTR) {
            reap_children();
            continue;
        }
        if (result == -1) {
            perror("read");
            return -1;
        }
        if (result == 0) break;
        if (symbol == '\n') {
            ended_by_newline = 1;
            break;
        }
        if (length < size - 1) line[length++] = symbol;
        else overflow = 1;
    }
    line[length] = '\0';
    if (overflow) {
        fprintf(stderr, "Command line is too long.\n");
        return -2;
    }
    /* An empty line is different from EOF. */
    return length + ended_by_newline;
}
