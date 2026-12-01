#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "shell.h"

#define BACKGROUND_ENABLED 1

struct command cmds[MAXCMDS];
char *infile, *outfile, *appfile;
int bkgrnd;

static void child_finished(int signal_number)
{
    (void)signal_number;
}

void reap_children(void)
{
    while (waitpid(-1, NULL, WNOHANG) > 0) {}
}

int main(void)
{
    struct sigaction action = {0};
    action.sa_handler = child_finished;
    sigemptyset(&action.sa_mask);
    action.sa_flags = SA_NOCLDSTOP;
    if (sigaction(SIGCHLD, &action, NULL) == -1) {
        perror("sigaction");
        return 1;
    }
    char line[MAXLINE];
    while (1) {
        reap_children();
        int result = promptline("shell> ", line, sizeof(line));
        if (result == -2) continue;
        if (result <= 0) return result == -1 ? 1 : 0;
        int count = parseline(line);
        if (count <= 0) continue;
        int unsupported = infile || outfile || appfile;
        for (int i = 0; i < count; i++) unsupported |= cmds[i].cmdflag;
        if (unsupported) {
            fprintf(stderr, "Pipes and redirection are not supported in this task.\n");
            continue;
        }
        if (bkgrnd && !BACKGROUND_ENABLED) {
            fprintf(stderr, "Background execution is supported in task 14.\n");
            continue;
        }
        for (int i = 0; i < count; i++) {
            if (strcmp(cmds[i].cmdargs[0], "exit") == 0) return 0;
            fflush(stdout);
            pid_t child = fork();
            if (child == -1) {
                perror("fork");
                continue;
            }
            if (child == 0) {
                execvp(cmds[i].cmdargs[0], cmds[i].cmdargs);
                perror(cmds[i].cmdargs[0]);
                _exit(127);
            }
            if (bkgrnd) {
                printf("Background PID: %ld\n", (long)child);
                fflush(stdout);
            } else {
                while (waitpid(child, NULL, 0) == -1) {
                    if (errno != EINTR) {
                        perror("waitpid");
                        break;
                    }
                }
            }
        }
    }
}
