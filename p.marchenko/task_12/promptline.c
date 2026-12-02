#include <unistd.h>
#include <string.h>
#include "shell.h"

int promptline(char *prompt, char *line, int sizline) {
    int n = 0;
    write(1, prompt, strlen(prompt));
    while (read(0, &line[n], 1) == 1) {
        if (line[n] == '\n' || n >= sizline - 1) {
            line[n] = '\0';
            return n;
        }
        n++;
    }
    return 0;
}
