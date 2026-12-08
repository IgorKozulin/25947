
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include "shell.h"

char *infile, *outfile, *appfile;
struct command cmds[MAXCMDS];
char bkgrnd;

int main(int argc, char *argv[])
{
    int i;
    char line[1024];
    int ncmds;
    char prompt[50];

    (void)argc;

    snprintf(prompt, sizeof(prompt), "[%s] ", argv[0]);

    // Основной цикл shell
    while (promptline(prompt, line, sizeof(line)) > 0) {

        // Разбираем введенную строку
        if ((ncmds = parseline(line)) <= 0) {
            continue;
        }

#ifdef DEBUG
        // Выводим команды и аргументы для проверки
        for (i = 0; i < ncmds; i++) {
            for (int j = 0; cmds[i].cmdargs[j] != NULL; j++) {
                fprintf(stderr, "cmd[%d].cmdargs[%d] = %s\n",
                        i, j, cmds[i].cmdargs[j]);
            }

            fprintf(stderr, "cmds[%d].cmdflag = %o\n",
                    i, cmds[i].cmdflag);
        }
#endif

        // Место для выполнения команд в задании 13
        for (i = 0; i < ncmds; i++) {
        }
    }

    return 0;
}

