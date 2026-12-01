#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include "shell.h"

struct Token {
    char *text;
    int type;
};

static char storage[2 * MAXLINE];

static int tokenize(const char *line, struct Token tokens[])
{
    char *out = storage;
    int count = 0;
    while (*line) {
        if (isspace((unsigned char)*line)) {
            line++;
            continue;
        }
        if (count == MAXLINE - 1) return -1;
        tokens[count].text = out;
        tokens[count].type = 0;
        if (strchr(";&<>|", *line)) {
            int type = *line++;
            tokens[count].type = type;
            *out++ = (char)type;
            if (type == '>' && *line == '>') {
                *out++ = *line++;
            }
        } else {
            while (*line && !isspace((unsigned char)*line) && !strchr(";&<>|", *line)) {
                if (*line == '\'' || *line == '"') {
                    char quote = *line++;
                    while (*line && *line != quote) *out++ = *line++;
                    if (!*line) return -1;
                    line++;
                } else if (*line == '\\') {
                    if (!line[1]) return -1;
                    line++;
                    *out++ = *line++;
                } else {
                    *out++ = *line++;
                }
            }
        }
        *out++ = '\0';
        count++;
    }
    return count;
}

int parseline(const char *line)
{
    struct Token tokens[MAXLINE];
    memset(cmds, 0, sizeof(struct command) * MAXCMDS);
    infile = outfile = appfile = NULL;
    int count = tokenize(line, tokens);
    if (count == 0) return 0;
    if (count < 0) goto syntax_error;
    int command = 0;
    int arguments = 0;
    for (int i = 0; i < count; i++) {
        int type = tokens[i].type;
        if (type == 0) {
            if (arguments == MAXARGS - 1) goto syntax_error;
            cmds[command].cmdargs[arguments++] = tokens[i].text;
        } 
        else if 
            (type == '&' || type == '|' 
            || type == '<' || type == '>') goto syntax_error;
        else if (type == ';') {
            if (arguments == 0) goto syntax_error;
            if (i == count - 1) return command + 1;
            if (command == MAXCMDS - 1) goto syntax_error;

            command++;
            arguments = 0;
        }
    }
    if (arguments == 0) goto syntax_error;
    return command + 1;
syntax_error:
    fprintf(stderr, "Invalid command syntax.\n");
    return -1;
}
