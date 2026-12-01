#include <stdio.h>

#include "shell.h"

char *infile, *outfile, *appfile;
struct command cmds[MAXCMDS];
char bkgrnd;

#ifdef DEBUG
static void print_parse_result(int ncmds)
{
    for (int i = 0; i < ncmds; ++i) {
        const struct command *command = &cmds[i];
        for (int j = 0; command->cmdargs[j] != NULL; ++j)
            fprintf(stderr, "cmd[%d].cmdargs[%d] = %s\n",
                    i, j, command->cmdargs[j]);
        fprintf(stderr, "cmds[%d].cmdflag = %o\n",
                i, (unsigned int)command->cmdflag);
    }

    if (infile)
        fprintf(stderr, "infile  = %s\n", infile);
    if (outfile)
        fprintf(stderr, "outfile = %s\n", outfile);
    if (appfile)
        fprintf(stderr, "appfile = %s\n", appfile);
    fprintf(stderr, "bkgrnd = %d\n", bkgrnd);
}
#endif

int main(int argc, char *argv[])
{
    char line[1024];
    char prompt[50];

    snprintf(prompt, sizeof(prompt), "[%s] ", argc > 0 ? argv[0] : "myshell");

    for (;;) {
        int length = promptline(prompt, line, sizeof(line));
        if (length <= 0)
            return length < 0 ? 1 : 0;

        int ncmds = parseline(line);
        if (ncmds <= 0)
            continue;

#ifdef DEBUG
        print_parse_result(ncmds);
#endif

        /* FORK AND EXECUTE */
    }
}
