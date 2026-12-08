#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include "shell.h"

int promptline(const char *prompt, char *line, int size)
{
    int length = 0;
    int too_long = 0;
    int previous = 0;
    char ch;
    ssize_t count;

    fputs(prompt, stdout);
    fflush(stdout);

    for (;;) {
        count = read(STDIN_FILENO, &ch, 1);
        if (count < 0 && errno == EINTR)
            continue;
        if (count <= 0)
            break;

        if (ch == '\n') {
            if (previous != '\\')
                break;
            if (!too_long)
                line[length - 1] = ' ';
        } else if (length < size - 1) {
            line[length++] = ch;
        } else {
            too_long = 1;
        }
        previous = ch;
    }

    if (count < 0)
        return -1;
    if (too_long) {
        fputs("command line too long\n", stderr);
        line[0] = '\0';
        return 1;
    }
    line[length] = '\0';
    return length || count ? length + 1 : 0;
}
