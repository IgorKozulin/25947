#ifndef SHELL_H
#define SHELL_H

#define MAXARGS 256
#define MAXCMDS 50

struct command {
    char *cmdargs[MAXARGS];
    char cmdflag;
};

extern struct command cmds[MAXCMDS];
extern char *infile, *outfile, *appfile;
extern char bkgrnd;

int promptline(char *prompt, char *line, int sizline);
int parseline(char *line);

#endif
