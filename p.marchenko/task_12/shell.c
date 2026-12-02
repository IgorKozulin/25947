#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "shell.h"

struct command cmds[MAXCMDS];
char *infile, *outfile, *appfile;
char bkgrnd;

int main(int argc, char *argv[]) {
    char line[1024];
    char prompt[50];
    int ncmds, i, j;

    (void)argc;
    sprintf(prompt, "[%s] ", argv[0]);

    while (promptline(prompt, line, sizeof(line)) > 0) {
        ncmds = parseline(line);
        if (ncmds <= 0) continue;

#ifdef DEBUG
        for (i = 0; i < ncmds; i++) {
            for (j = 0; cmds[i].cmdargs[j] != NULL; j++) {
                fprintf(stderr, "cmd[%d].cmdargs[%d] = %s\n", i, j, cmds[i].cmdargs[j]);
            }
            fprintf(stderr, "cmds[%d].cmdflag = %o\n", i, cmds[i].cmdflag);
        }
        if (infile) fprintf(stderr, "infile = %s\n", infile);
        if (outfile) fprintf(stderr, "outfile = %s\n", outfile);
        if (appfile) fprintf(stderr, "appfile = %s\n", appfile);
        fprintf(stderr, "bkgrnd = %d\n", bkgrnd);
#endif
    }
    return 0;
}
