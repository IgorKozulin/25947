#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include "shell.h"

int promptline(char *prompt, char *line, int sizline)
{
    int n = 0;
    size_t sent = 0;
    size_t length = strlen(prompt);

    while (sent < length) {
        ssize_t count = write(STDOUT_FILENO, prompt + sent, length - sent);

        if (count == -1 && errno == EINTR) {
            continue;
        }
        if (count <= 0) {
            perror("write prompt");
            return -1;
        }

        sent += (size_t)count;
    }

    for (;;) {
        char c;
        ssize_t count = read(STDIN_FILENO, &c, 1);

        if (count == -1 && errno == EINTR) {
            continue;
        }
        if (count == -1) {
            perror("read");
            return -1;
        }
        if (count == 0) {
            line[n] = '\0';
            return n;
        }

        if (c == '\n' && n > 0 && line[n - 1] == '\\') {
            line[n - 1] = ' ';
            continue;
        }

        if (n >= sizline - 1) {
            while (c != '\n') {
                count = read(STDIN_FILENO, &c, 1);

                if (count == -1 && errno == EINTR) {
                    continue;
                }
                if (count <= 0) {
                    break;
                }
            }

            fputs("Line too long\n", stderr);
            errno = EOVERFLOW;
            return -1;
        }

        line[n++] = c;

        if (c == '\n') {
            line[n] = '\0';
            return n;
        }
    }
}
