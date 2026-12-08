#define _XOPEN_SOURCE 700

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <string.h>

int main(int argc, char *argv[])
{
    pid_t pid;
    int status;
    int arg = 1;
    long count = 0;
    long i, created = 0;
    int failed = 0;
    char *end;
    pid_t extra;

    if (argc > 1 && strcmp(argv[1], "-n") == 0)
    {
        if (argc < 4)
        {
            fprintf(stderr, "Expected -n N followed by an argument\n");
            return 1;
        }
        errno = 0;
        count = strtol(argv[2], &end, 10);
        if (errno || end == argv[2] || *end || count < 0 || count > INT_MAX)
        {
            fprintf(stderr, "Invalid process count\n");
            return 1;
        }
        arg = 3;
    }

    if (argc <= arg)
    {
        fprintf(stderr, "Usage: %s [-n N] <command> [arguments]\n", argv[0]);
        return 1;
    }

    pid = fork();

    if (pid < 0)
    {
        perror("fork");
        return 1;
    }

    if (pid == 0)
    {

        execvp(argv[arg], &argv[arg]);

        perror("Execvp failed");
        _exit(127);
    }
    else
    {

        printf("[PARENT] Starting command: %s\n", argv[arg]);
        fflush(stdout);

        for (i = 0; i < count; i++)
        {
            extra = fork();
            if (extra == -1)
            {
                perror("fork");
                failed = 1;
                break;
            }
            if (extra == 0)
            {
                printf("[CHILD %ld] PID: %ld\n", i + 1, (long)getpid());
                fflush(stdout);
                _exit(0);
            }
            created++;
        }

        if (waitpid(pid, &status, 0) == -1)
        {
            perror("waitpid");
            return 1;
        }

        for (i = 0; i < created; i++)
        {
            do
            {
                extra = waitpid(-1, NULL, 0);
            } while (extra == -1 && errno == EINTR);
            if (extra == -1)
            {
                perror("waitpid");
                return 1;
            }
        }

        if (WIFEXITED(status))
        {
            printf("[PARENT] Command exited normally with code: %d\n",
                   WEXITSTATUS(status));
        }
        else if (WIFSIGNALED(status))
        {
            printf("[PARENT] Command terminated by signal: %d (%s)\n",
                   WTERMSIG(status), strsignal(WTERMSIG(status)));
        }
    }

    return failed ? 1 : 0;
}

// ./run_command ls
// ./run_command false