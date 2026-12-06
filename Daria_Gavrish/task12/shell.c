
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include "shell.h"

char *infile, *outfile, *appfile;
struct command cmds[MAXCMDS];
char bkgrnd;

// Перенаправляем ввод и вывод
static int redirect_files(int first, int last)
{
    int fd;

    if (first && infile != NULL) {
        fd = open(infile, O_RDONLY);

        if (fd == -1) {
            perror(infile);
            return -1;
        }

        if (dup2(fd, STDIN_FILENO) == -1) {
            perror("dup2");
            close(fd);
            return -1;
        }

        close(fd);
    }

    if (last && outfile != NULL) {
        fd = open(outfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);

        if (fd == -1) {
            perror(outfile);
            return -1;
        }

        if (dup2(fd, STDOUT_FILENO) == -1) {
            perror("dup2");
            close(fd);
            return -1;
        }

        close(fd);
    }

    if (last && appfile != NULL) {
        fd = open(appfile, O_WRONLY | O_CREAT | O_APPEND, 0644);

        if (fd == -1) {
            perror(appfile);
            return -1;
        }

        if (dup2(fd, STDOUT_FILENO) == -1) {
            perror("dup2");
            close(fd);
            return -1;
        }

        close(fd);
    }

    return 0;
}

// Убираем завершившиеся фоновые процессы
static void reap_children(void)
{
    while (waitpid(-1, NULL, WNOHANG) > 0) {
    }
}

int main(int argc, char *argv[])
{
    char line[1024];
    char prompt[50];
    int ncmds;

    (void)argc;

    snprintf(prompt, sizeof(prompt), "[%s] ", argv[0]);

    // Основной цикл командного интерпретатора
    while (promptline(prompt, line, sizeof(line)) > 0) {

        reap_children();

        // Разбираем введенную строку
        ncmds = parseline(line);

        if (ncmds <= 0) {
            continue;
        }

        // Каналы будут добавлены в следующем задании
        int has_pipe = 0;

        for (int i = 0; i < ncmds; i++) {
            if (cmds[i].cmdflag & (INPIP | OUTPIP)) {
                has_pipe = 1;
            }
        }

        if (has_pipe) {
            fprintf(stderr, "Pipes are not supported yet\n");
            continue;
        }

        // Выполняем каждую команду
        for (int i = 0; i < ncmds; i++) {

            if (cmds[i].cmdargs[0] == NULL) {
                continue;
            }

            // Создаем дочерний процесс
            pid_t pid = fork();

            if (pid == -1) {
                perror("fork");
                continue;
            }

            if (pid == 0) {

                // Настраиваем перенаправление файлов
                if (redirect_files(i == 0, i == ncmds - 1) == -1) {
                    _exit(1);
                }

                // Запускаем команду
                execvp(cmds[i].cmdargs[0], cmds[i].cmdargs);

                perror(cmds[i].cmdargs[0]);
                _exit(127);
            }

            // Ожидаем завершения обычной команды
            if (!bkgrnd) {
                int status;

                while (waitpid(pid, &status, 0) == -1) {
                    if (errno != EINTR) {
                        perror("waitpid");
                        break;
                    }
                }
            } else {
                printf("Background PID: %ld\n", (long)pid);
                fflush(stdout);
            }
        }
    }

    reap_children();

    return 0;
}

