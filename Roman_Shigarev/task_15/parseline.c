#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "shell.h"

static char *blankskip(char *s)
{
    while (isspace((unsigned char)*s))
        s++;
    return s;
}

int parseline(char *line)
{
    static const char delim[] = " \t\r\n\v\f|&<>;";
    char *s = line;
    char **file = NULL;
    int ncmds = 0;
    int nargs = 0;
    int has_redirect = 0;

    bkgrnd = 0;
    infile = outfile = appfile = NULL;
    memset(cmds, 0, MAXCMDS * sizeof(cmds[0]));

    while (*(s = blankskip(s))) {
        char *word = s;
        s += strcspn(s, delim);
        char sep = *s;
        if (sep)
            *s++ = '\0';

        if (*word) {
            if (file != NULL) {
                *file = word;
                file = NULL;
            } else {
                if (ncmds == MAXCMDS || nargs == MAXARGS - 1)
                    goto syntax_error;
                cmds[ncmds].cmdargs[nargs++] = word;
                cmds[ncmds].cmdargs[nargs] = NULL;
            }
        }

        if (sep == '<' || sep == '>' || sep == '|' ||
            sep == '&' || sep == ';') {
            if (file != NULL)
                goto syntax_error;
        }

        switch (sep) {
        case '<':
            if (infile != NULL)
                goto syntax_error;
            file = &infile;
            has_redirect = 1;
            break;

        case '>':
            if (outfile != NULL || appfile != NULL)
                goto syntax_error;
            if (*s == '>') {
                s++;
                file = &appfile;
            } else {
                file = &outfile;
            }
            has_redirect = 1;
            break;

        case '|':
        case ';':
            if (nargs == 0)
                goto syntax_error;
            if (sep == '|') {
                if (ncmds + 1 == MAXCMDS)
                    goto syntax_error;
                cmds[ncmds].cmdflag |= OUTPIP;
                cmds[ncmds + 1].cmdflag |= INPIP;
            }
            ncmds++;
            nargs = 0;
            has_redirect = 0;
            break;

        case '&':
            if (nargs == 0 || *blankskip(s) != '\0')
                goto syntax_error;
            bkgrnd = 1;
            break;
        }
    }

    if (file != NULL ||
        (nargs == 0 && (has_redirect ||
                       (ncmds < MAXCMDS && (cmds[ncmds].cmdflag & INPIP)))))
        goto syntax_error;

    return ncmds + (nargs != 0);

syntax_error:
    fputs("syntax error\n", stderr);
    return -1;
}
