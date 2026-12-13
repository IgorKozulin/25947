#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include "shell.h"

int promptline(char *prompt, char *line, int sizline)
{
    int n = 0;
    ssize_t result;

    write(1, prompt, strlen(prompt));

    while (1) {
        if (n >= sizline - 1)
            return n;

        result = read(0, line + n, sizline - n - 1);

        if (result < 0) {
            if (errno == EINTR)
                continue;

            perror("read");
            return -1;
        }

        if (result == 0) {
            line[n] = '\0';
            return n;
        }

        n += result;
        line[n] = '\0';

        if (n >= 2 &&
            line[n - 2] == '\\' &&
            line[n - 1] == '\n') {

            line[n - 1] = ' ';
            line[n - 2] = ' ';

            continue;
        }

        return n;
    }
}