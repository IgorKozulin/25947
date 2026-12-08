#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include "shell.h"

char *infile, *outfile, *appfile;
struct command cmds[MAXCMDS];
char bkgrnd;

static void redirect_stream(const char *path, int flags, int target)
{
    int fd = open(path, flags, 0644);
    if (fd == -1) {
        perror(path);
        _exit(1);
    }

    if (fd != target) {
        if (dup2(fd, target) == -1) {
            perror("dup2");
            _exit(1);
        }
        close(fd);
    }
}

static void wait_for_child(pid_t pid)
{
    pid_t result;

    do {
        result = waitpid(pid, NULL, 0);
    } while (result == -1 && errno == EINTR);

    if (result == -1)
        perror("waitpid");
}

static void execute_commands(int ncmds)
{
    for (int i = 0; i < ncmds; i++) {
        if (cmds[i].cmdflag != 0) {
            fputs("Pipelines are not implemented\n", stderr);
            return;
        }
    }

    for (int i = 0; i < ncmds; i++) {
        pid_t pid = fork();
        if (pid == -1) {
            perror("fork");
            return;
        }

        if (pid == 0) {
            if (i == 0 && infile != NULL)
                redirect_stream(infile, O_RDONLY, STDIN_FILENO);

            if (i == ncmds - 1) {
                if (outfile != NULL)
                    redirect_stream(outfile, O_WRONLY | O_CREAT | O_TRUNC,
                                    STDOUT_FILENO);
                if (appfile != NULL)
                    redirect_stream(appfile, O_WRONLY | O_CREAT | O_APPEND,
                                    STDOUT_FILENO);
            }

            execvp(cmds[i].cmdargs[0], cmds[i].cmdargs);
            perror(cmds[i].cmdargs[0]);
            _exit(127);
        }

        wait_for_child(pid);
    }
}

int main(int argc, char *argv[])
{
    char line[1024];
    char prompt[50];
    int nread;

    (void)argc;
    snprintf(prompt, sizeof(prompt), "[%s] ", argv[0]);

    while ((nread = promptline(prompt, line, sizeof(line))) > 0) {
        int ncmds = parseline(line);
        if (ncmds <= 0)
            continue;

        if (bkgrnd) {
            fputs("Background execution is not supported in task 15\n", stderr);
            continue;
        }

#ifdef DEBUG
        for (int i = 0; i < ncmds; i++) {
            for (int j = 0; cmds[i].cmdargs[j] != NULL; j++) {
                fprintf(stderr, "cmd[%d].cmdargs[%d] = %s\n",
                        i, j, cmds[i].cmdargs[j]);
            }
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
#endif

        execute_commands(ncmds);
    }

    return nread < 0 ? 1 : 0;
}
