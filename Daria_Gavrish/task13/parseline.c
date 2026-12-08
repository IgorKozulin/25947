
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include "shell.h"

#define MAXTOKENS 1024

static char storage[2048];
static char *tokens[MAXTOKENS];

// Разделяем строку на слова и специальные символы
static int tokenize(const char *line)
{
    int count = 0;
    size_t pos = 0;
    const char *s = line;

    while (*s) {
        while (*s && isspace((unsigned char)*s)) {
            s++;
        }

        if (!*s) {
            break;
        }

        if (count >= MAXTOKENS || pos >= sizeof(storage) - 2) {
            fprintf(stderr, "Too many tokens\n");
            return -1;
        }

        tokens[count++] = &storage[pos];

        if (*s == '|' || *s == '&' || *s == ';' ||
            *s == '<' || *s == '>') {

            char c = *s++;

            storage[pos++] = c;

            if (c == '>' && *s == '>') {
                storage[pos++] = *s++;
            }

        } else {
            while (*s && !isspace((unsigned char)*s) &&
                   *s != '|' && *s != '&' && *s != ';' &&
                   *s != '<' && *s != '>') {

                if (pos >= sizeof(storage) - 2) {
                    fprintf(stderr, "Command line too long\n");
                    return -1;
                }

                storage[pos++] = *s++;
            }
        }

        storage[pos++] = '\0';
    }

    return count;
}

// Проверяем, является ли слово оператором
static int is_operator(const char *s)
{
    return strcmp(s, "|") == 0 ||
           strcmp(s, "&") == 0 ||
           strcmp(s, ";") == 0 ||
           strcmp(s, "<") == 0 ||
           strcmp(s, ">") == 0 ||
           strcmp(s, ">>") == 0;
}

int parseline(char *line)
{
    int ntokens;
    int ncmds = 0;
    int nargs = 0;

    // Очищаем результаты предыдущей команды
    bkgrnd = 0;
    infile = NULL;
    outfile = NULL;
    appfile = NULL;

    memset(cmds, 0, sizeof(struct command) * MAXCMDS);

    ntokens = tokenize(line);

    if (ntokens <= 0) {
        return ntokens;
    }

    // Разбираем токены
    for (int i = 0; i < ntokens; i++) {
        char *token = tokens[i];

        if (strcmp(token, "<") == 0 ||
            strcmp(token, ">") == 0 ||
            strcmp(token, ">>") == 0) {

            if (i + 1 >= ntokens || is_operator(tokens[i + 1])) {
                fprintf(stderr, "syntax error\n");
                return -1;
            }

            char *filename = tokens[++i];

            if (strcmp(token, "<") == 0) {
                infile = filename;
            } else if (strcmp(token, ">") == 0) {
                outfile = filename;
                appfile = NULL;
            } else {
                appfile = filename;
                outfile = NULL;
            }

        } else if (strcmp(token, "|") == 0) {

            if (nargs == 0 || ncmds + 1 >= MAXCMDS) {
                fprintf(stderr, "syntax error\n");
                return -1;
            }

            cmds[ncmds].cmdflag |= OUTPIP;
            ncmds++;
            cmds[ncmds].cmdflag |= INPIP;
            nargs = 0;

        } else if (strcmp(token, ";") == 0) {

            if (nargs == 0 || ncmds + 1 >= MAXCMDS) {
                fprintf(stderr, "syntax error\n");
                return -1;
            }

            ncmds++;
            nargs = 0;

        } else if (strcmp(token, "&") == 0) {

            if (nargs == 0 || i != ntokens - 1) {
                fprintf(stderr, "syntax error\n");
                return -1;
            }

            bkgrnd = 1;

        } else {

            if (ncmds >= MAXCMDS || nargs >= MAXARGS - 1) {
                fprintf(stderr, "Too many commands or arguments\n");
                return -1;
            }

            cmds[ncmds].cmdargs[nargs++] = token;
            cmds[ncmds].cmdargs[nargs] = NULL;
        }
    }

    // Проверяем последнюю команду
    if (nargs == 0) {
        if (ncmds > 0 && cmds[ncmds - 1].cmdflag & OUTPIP) {
            fprintf(stderr, "syntax error\n");
            return -1;
        }

        if (ncmds == 0) {
            fprintf(stderr, "syntax error\n");
            return -1;
        }

        return ncmds;
    }

    return ncmds + 1;
}

