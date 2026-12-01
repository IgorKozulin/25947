#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include "shell.h"

static char *blankskip(char *s)
{
    while (*s && isspace((unsigned char)*s)) {
        s++;
    }

    return s;
}

int parseline(char *line)
{
    int nargs = 0;
    int ncmds = 0;
    int rval = 0;
    char *s = line;
    static const char delim[] = " \t|&<>;\n";

    bkgrnd = 0;
    infile = outfile = appfile = NULL;
    memset(cmds, 0, sizeof(struct command) * MAXCMDS);

    while (s != NULL && *s) {
        s = blankskip(s);

        if (!*s) {
            break;
        }

        switch (*s) {
        case '&':
            bkgrnd = 1;
            *s++ = '\0';
            break;

        case '>': {
            int append = *(s + 1) == '>';
            *s++ = '\0';

            if (append) {
                *s++ = '\0';
            }

            s = blankskip(s);

            if (!*s || strchr("|&<>;", *s) != NULL) {
                fputs("syntax error\n", stderr);
                return -1;
            }

            if (append) {
                appfile = s;
            } else {
                outfile = s;
            }

            s = strpbrk(s, delim);

            if (s != NULL && isspace((unsigned char)*s)) {
                *s++ = '\0';
            }

            break;
        }

        case '<':
            *s++ = '\0';
            s = blankskip(s);

            if (!*s || strchr("|&<>;", *s) != NULL) {
                fputs("syntax error\n", stderr);
                return -1;
            }

            infile = s;
            s = strpbrk(s, delim);

            if (s != NULL && isspace((unsigned char)*s)) {
                *s++ = '\0';
            }

            break;

        case '|':
            if (nargs == 0 || ncmds >= MAXCMDS - 1) {
                fputs("syntax error\n", stderr);
                return -1;
            }

            cmds[ncmds++].cmdflag |= OUTPIP;
            cmds[ncmds].cmdflag |= INPIP;
            *s++ = '\0';
            nargs = 0;
            break;

        case ';':
            if (nargs == 0 || ncmds >= MAXCMDS - 1) {
                fputs("syntax error\n", stderr);
                return -1;
            }

            *s++ = '\0';
            ncmds++;
            nargs = 0;
            break;

        default:
            if (nargs >= MAXARGS - 1) {
                fputs("Too many arguments\n", stderr);
                return -1;
            }

            if (nargs == 0) {
                rval = ncmds + 1;
            }

            cmds[ncmds].cmdargs[nargs++] = s;
            cmds[ncmds].cmdargs[nargs] = NULL;
            s = strpbrk(s, delim);

            if (s != NULL && isspace((unsigned char)*s)) {
                *s++ = '\0';
            }

            break;
        }
    }

    if (rval > 0 && (cmds[rval - 1].cmdflag & OUTPIP)) {
        fputs("syntax error\n", stderr);
        return -1;
    }

    return rval;
}
