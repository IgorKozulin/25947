#include <sys/types.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <errno.h>
#include "shell.h"

char *infile, *outfile, *appfile;
struct command cmds[MAXCMDS];
char bkgrnd;

int main(int argc, char *argv[])
{
    register int i;
    char line[1024];
    int ncmds;
    char prompt[50];
    pid_t pid;
    int fd;

    (void)argc;

    snprintf(prompt, sizeof(prompt), "[%s] ", argv[0]);

    while (1) {
        while (waitpid(-1, NULL, WNOHANG) > 0) {
        }

        if (promptline(prompt, line, sizeof(line)) <= 0)
            break;

        if ((ncmds = parseline(line)) <= 0)
            continue;

#ifdef DEBUG
        {
            int i, j;

            for (i = 0; i < ncmds; i++) {
                for (j = 0; cmds[i].cmdargs[j] != NULL; j++)
                    fprintf(stderr, "cmd[%d].cmdargs[%d] = %s\n",
                            i, j, cmds[i].cmdargs[j]);

                fprintf(stderr, "cmds[%d].cmdflag = %o\n",
                        i, (unsigned int)cmds[i].cmdflag);
            }

            if (infile != NULL)
                fprintf(stderr, "infile = %s\n", infile);

            if (outfile != NULL)
                fprintf(stderr, "outfile = %s\n", outfile);

            if (appfile != NULL)
                fprintf(stderr, "appfile = %s\n", appfile);

            fprintf(stderr, "bkgrnd = %d\n", bkgrnd);
        }
#endif

        for (i = 0; i < ncmds; i++) {

            pid = fork();

            if (pid < 0) {
                perror("fork");
                continue;
            }

            if (pid == 0) {

                if (i == 0 && infile != NULL) {

                    fd = open(infile, O_RDONLY);

                    if (fd == -1) {
                        perror(infile);
                        _exit(1);
                    }

                    if (dup2(fd, STDIN_FILENO) == -1) {
                        perror("dup2");
                        close(fd);
                        _exit(1);
                    }

                    if (fd != STDIN_FILENO)
                        close(fd);
                }

                if (i == ncmds - 1 && outfile != NULL) {

                    fd = open(outfile,
                              O_WRONLY | O_CREAT | O_TRUNC,
                              0644);

                    if (fd == -1) {
                        perror(outfile);
                        _exit(1);
                    }

                    if (dup2(fd, STDOUT_FILENO) == -1) {
                        perror("dup2");
                        close(fd);
                        _exit(1);
                    }

                    if (fd != STDOUT_FILENO)
                        close(fd);
                }

                if (i == ncmds - 1 && appfile != NULL) {

                    fd = open(appfile,
                              O_WRONLY | O_CREAT | O_APPEND,
                              0644);

                    if (fd == -1) {
                        perror(appfile);
                        _exit(1);
                    }

                    if (dup2(fd, STDOUT_FILENO) == -1) {
                        perror("dup2");
                        close(fd);
                        _exit(1);
                    }

                    if (fd != STDOUT_FILENO)
                        close(fd);
                }

                execvp(cmds[i].cmdargs[0], cmds[i].cmdargs);

                perror(cmds[i].cmdargs[0]);
                _exit(127);
            }

            if (bkgrnd) {
                printf("[%ld]\n", (long)pid);
                fflush(stdout);
            }
            else {
                while (waitpid(pid, NULL, 0) == -1) {
                    if (errno != EINTR) {
                        perror("waitpid");
                        break;
                    }
                }
            }
        }
    }

    return 0;
}