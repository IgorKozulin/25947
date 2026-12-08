#include <stdio.h>
#include <string.h>
#include "shell.h"

int parseline(char *line)
{
    static const char delimiters[] = " \t\r\n|&<>;";
    int command = 0;
    int nargs = 0;
    char **redirect = NULL;
    int separator = ' ';

    bkgrnd = 0;
    infile = outfile = appfile = NULL;
    memset(cmds, 0, sizeof(cmds));

    while (separator || *line) {
        if (separator == ' ' || separator == '\t' ||
            separator == '\r' || separator == '\n') {
            /* Whitespace separates words without changing the command. */
        } else if (separator == '<' || separator == '>') {
            if (redirect)
                goto syntax_error;
            if (separator == '<') {
                redirect = &infile;
            } else if (*line == '>') {
                redirect = &appfile;
                ++line;
            } else {
                redirect = &outfile;
            }
        } else if (separator == '|' || separator == ';' || separator == '&') {
            if (!nargs || redirect)
                goto syntax_error;
            if (separator == '&') {
                if (line[strspn(line, " \t\r\n")] != '\0')
                    goto syntax_error;
                bkgrnd = 1;
                break;
            }
            if (separator == ';' && line[strspn(line, " \t\r\n")] == '\0')
                break;
            if (command + 1 == MAXCMDS)
                goto syntax_error;
            if (separator == '|') {
                cmds[command].cmdflag |= OUTPIP;
                cmds[command + 1].cmdflag |= INPIP;
            }
            ++command;
            nargs = 0;
        }

        line += strspn(line, " \t\r\n");
        if (*line && !strchr(delimiters, *line)) {
            if (redirect) {
                *redirect = line;
                redirect = NULL;
            } else {
                if (nargs == MAXARGS - 1)
                    goto syntax_error;
                cmds[command].cmdargs[nargs++] = line;
            }
            line += strcspn(line, delimiters);
        }
        separator = *line;
        if (separator)
            *line++ = '\0';
    }

    if (redirect || (!nargs && (command || infile || outfile || appfile)))
        goto syntax_error;
    return nargs ? command + 1 : 0;

syntax_error:
    fputs("syntax error\n", stderr);
    return -1;
}
