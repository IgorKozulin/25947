#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <ctype.h>

#define MAX_LINE 40
#define MAX_BUF  4096

static struct termios orig_termios;
static char erase_char;
static char kill_char;

static void disable_raw_mode(void) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
}

static void enable_raw_mode(void) {
    struct termios raw;
    tcgetattr(STDIN_FILENO, &orig_termios);

    erase_char = orig_termios.c_cc[VERASE];
    kill_char  = orig_termios.c_cc[VKILL];

    raw = orig_termios;
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN);
    raw.c_cc[VMIN]  = 1;
    raw.c_cc[VTIME] = 0;

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}

static char buffer[MAX_BUF];
static int  pos = 0;

static void redraw(void) {
    printf("\r\033[K");

    int col = 0;
    int i = 0;

    while (i < pos) {
        if (buffer[i] == ' ') {
            if (col < MAX_LINE) {
                putchar(' ');
                col++;
            } else {
                printf("\n\033[K");
                col = 0;
            }
            i++;
            continue;
        }

        int word_start = i;
        while (i < pos && buffer[i] != ' ')
            i++;
        int word_len = i - word_start;

        if (word_len > MAX_LINE) {
            int written = 0;
            while (written < word_len) {
                if (col == MAX_LINE) {
                    printf("\n\033[K");
                    col = 0;
                }
                int chunk = MAX_LINE - col;
                if (chunk > word_len - written)
                    chunk = word_len - written;
                
                fwrite(&buffer[word_start + written], 1, chunk, stdout);
                col += chunk;
                written += chunk;

                if (written < word_len) {
                    printf("\n\033[K");
                    col = 0;
                }
            }
        } else {
            if (col > 0 && col + word_len > MAX_LINE) {
                printf("\n\033[K");
                col = 0;
            }
            fwrite(&buffer[word_start], 1, word_len, stdout);
            col += word_len;
        }

        int tail_start = i;
        while (i < pos && buffer[i] == ' ')
            i++;
        int tail_len = i - tail_start;

        for (int k = 0; k < tail_len; k++) {
            if (col < MAX_LINE) {
                putchar(' ');
                col++;
            } else {
                printf("\n\033[K");
                col = 0;
            }
        }
    }
    fflush(stdout);
}

int main(void) {
    atexit(disable_raw_mode);
    enable_raw_mode();

    printf("> ");
    fflush(stdout);

    char c;
    while (read(STDIN_FILENO, &c, 1) == 1) {
        if (c == 4) {
            if (pos == 0)
                break;
            continue;
        }

        if (c == erase_char) {
            if (pos > 0) {
                pos--;
                buffer[pos] = '\0';
                redraw();
            }
            continue;
        }

        if (c == kill_char) {
            pos = 0;
            buffer[0] = '\0';
            redraw();
            continue;
        }

        if (c == 23) {
            int i = pos;
            while (i > 0 && buffer[i - 1] == ' ')
                i--;
            while (i > 0 && buffer[i - 1] != ' ')
                i--;
            pos = i;
            buffer[pos] = '\0';
            redraw();
            continue;
        }

        if (c == '\n' || c == '\r') {
            putchar('\n');
            pos = 0;
            buffer[0] = '\0';
            printf("> ");
            fflush(stdout);
            continue;
        }

        if (isprint((unsigned char)c)) {
            if (pos < MAX_BUF - 1) {
                buffer[pos++] = c;
                buffer[pos] = '\0';
                redraw();
            }
            continue;
        }

        putchar('\a');
        fflush(stdout);
    }

    disable_raw_mode();
    printf("\nExiting...\n");
    return 0;
}
