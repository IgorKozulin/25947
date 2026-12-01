#ifndef SHELL_H
#define SHELL_H

#define _POSIX_C_SOURCE 200809L
#define MAXLINE 4096
#define MAXARGS 128
#define MAXCMDS 64
#define INPIP 1
#define OUTPIP 2

struct command {
    char *cmdargs[MAXARGS];
    int cmdflag;
};

extern struct command cmds[MAXCMDS];
extern char *infile, *outfile, *appfile;
extern int bkgrnd;

int parseline(const char *line);
int promptline(const char *prompt, char *line, int size);
void reap_children(void);

#endif
