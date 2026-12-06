#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "shell.h"

int promptline(char *prompt, char *line, int sizline)
{
    int n = 0;

    if (sizline < 2)
        return -1;

    if (write(STDOUT_FILENO, prompt, strlen(prompt)) == -1) {
        perror("write");
        return -1;
    }

    for (;;) {
        char ch;
        ssize_t result = read(STDIN_FILENO, &ch, 1);

        if (result == 0)
            break;

        if (result == -1) {
            if (errno == EINTR)
                continue;
            perror("read");
            return -1;
        }

        if (ch == '\n' && n > 0 && line[n - 1] == '\\') {
            line[n - 1] = ' ';
            continue;
        }

        if (n == sizline - 1) {
            fputs("Input line is too long\n", stderr);
            return -1;
        }

        line[n++] = ch;
        if (ch == '\n')
            break;
    }

    line[n] = '\0';
    return n;
}
