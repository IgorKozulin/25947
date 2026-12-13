#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include "shell.h"

static char *blankskip(register char *);

int parseline(char *line)
{
    int nargs, ncmds;
    register char *s;
    char aflg = 0;
    int rval;
    register int i;

    static char delim[] = " \t|&<>;\n";

    bkgrnd = nargs = ncmds = rval = 0;
    s = line;

    infile = outfile = appfile = (char *) NULL;

    for (i = 0; i < MAXCMDS; i++) {
        cmds[i].cmdflag = 0;
        cmds[i].cmdargs[0] = (char *) NULL;
    }

    while (*s) {
        s = blankskip(s);

        if (!*s)
            break;

        switch (*s) {
            case '&':
                ++bkgrnd;
                *s++ = '\0';
                break;

            case '>':
                aflg = 0;

                if (*(s + 1) == '>') {
                    ++aflg;
                    *s++ = '\0';
                }

                *s++ = '\0';
                s = blankskip(s);

                if (!*s || strchr("|&<>;", *s) != NULL) {
                    fprintf(stderr, "syntax error\n");
                    return -1;
                }

                if (aflg)
                    appfile = s;
                else
                    outfile = s;

                s = strpbrk(s, delim);

                if (s == NULL)
                    goto done;

                if (isspace((unsigned char)*s))
                    *s++ = '\0';

                break;

            case '<':
                *s++ = '\0';
                s = blankskip(s);

                if (!*s || strchr("|&<>;", *s) != NULL) {
                    fprintf(stderr, "syntax error\n");
                    return -1;
                }

                infile = s;
                s = strpbrk(s, delim);

                if (s == NULL)
                    goto done;

                if (isspace((unsigned char)*s))
                    *s++ = '\0';

                break;

            case '|':
                if (nargs == 0 || ncmds >= MAXCMDS - 1) {
                    fprintf(stderr, "syntax error\n");
                    return -1;
                }

                cmds[ncmds++].cmdflag |= OUTPIP;
                cmds[ncmds].cmdflag |= INPIP;

                *s++ = '\0';
                nargs = 0;

                break;

            case ';':
                if (nargs == 0 || ncmds >= MAXCMDS - 1) {
                    fprintf(stderr, "syntax error\n");
                    return -1;
                }

                *s++ = '\0';
                ++ncmds;
                nargs = 0;

                break;

            default:
                if (nargs >= MAXARGS - 1) {
                    fprintf(stderr, "too many arguments\n");
                    return -1;
                }

                if (nargs == 0)
                    rval = ncmds + 1;

                cmds[ncmds].cmdargs[nargs++] = s;
                cmds[ncmds].cmdargs[nargs] = (char *) NULL;

                s = strpbrk(s, delim);

                if (s == NULL)
                    goto done;

                if (isspace((unsigned char)*s))
                    *s++ = '\0';

                break;
        }
    }

done:

    if (ncmds > 0 && (cmds[ncmds - 1].cmdflag & OUTPIP)) {
        if (nargs == 0) {
            fprintf(stderr, "syntax error\n");
            return -1;
        }
    }

    return rval;
}

static char *blankskip(register char *s)
{
    while (*s && isspace((unsigned char)*s))
        ++s;

    return s;
}