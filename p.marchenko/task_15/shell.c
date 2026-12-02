#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "shell.h"

struct command cmds[MAXCMDS];
char *infile, *outfile, *appfile;
char bkgrnd;

int main(int argc, char *argv[]) {
    char line[1024];
    char prompt[50];
    int ncmds, i;
    pid_t pid;
    int status;

    (void)argc;
    sprintf(prompt, "[%s] ", argv[0]);

    while (promptline(prompt, line, sizeof(line)) > 0) {
        ncmds = parseline(line);
        if (ncmds <= 0) continue;

        for (i = 0; i < ncmds; i++) {
            pid = fork();
            if (pid < 0) {
                perror("fork");
                break;
            }

            if (pid == 0) {
                /* === ДОЧЕРНИЙ ПРОЦЕСС === */
                
                /* 1. Перенаправление ввода (только для первой команды) */
                if (i == 0 && infile != NULL) {
                    int fd = open(infile, O_RDONLY);
                    if (fd < 0) { perror(infile); _exit(1); }
                    dup2(fd, STDIN_FILENO);
                    close(fd);
                }

                /* 2. Перенаправление вывода (только для последней команды) */
                if (i == ncmds - 1) {
                    if (outfile != NULL) {
                        int fd = open(outfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                        if (fd < 0) { perror(outfile); _exit(1); }
                        dup2(fd, STDOUT_FILENO);
                        close(fd);
                    } else if (appfile != NULL) {
                        int fd = open(appfile, O_WRONLY | O_CREAT | O_APPEND, 0644);
                        if (fd < 0) { perror(appfile); _exit(1); }
                        dup2(fd, STDOUT_FILENO);
                        close(fd);
                    }
                }

                /* 3. Запуск команды */
                execvp(cmds[i].cmdargs[0], cmds[i].cmdargs);
                perror(cmds[i].cmdargs[0]);
                _exit(127);
            } 
            else {
                /* === РОДИТЕЛЬСКИЙ ПРОЦЕСС === */
                if (bkgrnd) {
                    printf("[%d]\n", pid); /* Фоновый режим */
                } else {
                    /* Ждем завершения */
                    if (waitpid(pid, &status, 0) == -1) {
                        perror("waitpid");
                    } else {
                        if (WIFEXITED(status) && WEXITSTATUS(status) != 0) {
                            fprintf(stderr, "Command exited with status %d\n", WEXITSTATUS(status));
                        } else if (WIFSIGNALED(status)) {
                            fprintf(stderr, "Command terminated by signal\n");
                        }
                    }
                }
            }
        }
    }
    return 0;
}
