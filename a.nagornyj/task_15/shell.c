#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include "shell.h"

char *infile, *outfile, *appfile;
struct command cmds[MAXCMDS];
char bkgrnd;

static void execute(struct command *command)
{
    pid_t pid = fork();
    pid_t waited;
    int status;

    if (pid < 0) {
        perror("fork");
        return;
    }
    if (pid == 0) {
        execvp(command->cmdargs[0], command->cmdargs);
        perror(command->cmdargs[0]);
        _exit(127);
    }
    if (bkgrnd) {
        printf("[%ld]\n", (long)pid);
        fflush(stdout);
        return;
    }

    do {
        waited = waitpid(pid, &status, 0);
    } while (waited < 0 && errno == EINTR);

    if (waited < 0)
        perror("waitpid");
    else if (WIFEXITED(status) && WEXITSTATUS(status))
        fprintf(stderr, "Command exited with status %d\n", WEXITSTATUS(status));
    else if (WIFSIGNALED(status))
        fprintf(stderr, "Command terminated by signal %d\n", WTERMSIG(status));
}

int main(int argc, char *argv[])
{
    char line[1024];
    char prompt[50];
    int result;

    (void)argc;
    snprintf(prompt, sizeof(prompt), "[%s] ", argv[0]);

    for (;;) {
        while (waitpid(-1, NULL, WNOHANG) > 0)
            continue;

        result = promptline(prompt, line, sizeof(line));
        if (result <= 0)
            break;

        int ncmds = parseline(line);
        int pipeline = 0;

        for (int i = 0; i < ncmds; ++i)
            pipeline |= cmds[i].cmdflag;
        if (ncmds > 0 && (pipeline || infile || outfile || appfile)) {
            fputs("pipes and redirections are not supported\n", stderr);
            continue;
        }
        for (int i = 0; i < ncmds; ++i)
            execute(&cmds[i]);
    }

    if (result < 0)
        perror("read");
    return result < 0;
}
