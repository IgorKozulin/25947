#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "shell.h"

static char *blankskip(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    return s;
}

int parseline(char *line) {
    char *cp;
    int ncmds = 0;
    int nargs;
    
    infile = outfile = appfile = NULL;
    bkgrnd = 0;

    cp = blankskip(line);
    if (*cp == '\0') return 0;

    while (*cp) {
        nargs = 0;
        cmds[ncmds].cmdflag = 0;
        cmds[ncmds].cmdargs[nargs++] = cp;

        while (*cp) {
            if (*cp == ' ' || *cp == '\t') {
                *cp++ = '\0';
                cp = blankskip(cp);
                if (!*cp || *cp == ';' || *cp == '&' || *cp == '<' || *cp == '>' || *cp == '|') continue;
                cmds[ncmds].cmdargs[nargs++] = cp;
            } else if (*cp == ';') {
                *cp++ = '\0';
                break;
            } else if (*cp == '&') {
                *cp++ = '\0';
                bkgrnd = 1;
                break;
            } else if (*cp == '<') {
                *cp++ = '\0';
                cp = blankskip(cp);
                infile = cp;
                while (*cp && !isspace((unsigned char)*cp)) cp++;
                if (*cp) *cp++ = '\0';
            } else if (*cp == '>') {
                *cp++ = '\0';
                cp = blankskip(cp);
                if (*cp == '>') {
                    *cp++ = '\0';
                    cp = blankskip(cp);
                    appfile = cp;
                } else {
                    outfile = cp;
                }
                while (*cp && !isspace((unsigned char)*cp) && *cp != '&') cp++;
                if (*cp) *cp++ = '\0';
            } else if (*cp == '|') {
                *cp++ = '\0';
                cmds[ncmds].cmdflag |= 01; // OUTPIP
                ncmds++;
                cmds[ncmds].cmdflag = 02; // INPIP
                cp = blankskip(cp);
                cmds[ncmds].cmdargs[0] = cp;
                nargs = 1;
                continue;
            } else {
                cp++;
            }
        }
        cmds[ncmds].cmdargs[nargs] = NULL;
        ncmds++;
        cp = blankskip(cp);
    }
    return ncmds;
}
