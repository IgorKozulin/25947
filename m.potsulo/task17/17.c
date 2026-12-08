#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <ctype.h>
#include <signal.h>
#include <poll.h>

#define MAX_LEN 4096
#define WIDTH 40

struct termios original_term;
char buffer[MAX_LEN];
int pos = 0;                
int cursor = 0;              
int insert_mode = 1;        
int cursor_row = 0;
int row_at[MAX_LEN], col_at[MAX_LEN];
int lines = 1;
int erase_char;
int kill_char;

void disable_raw_mode()
{
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_term);
}

void enable_raw_mode()
{
    struct termios raw;

    if (tcgetattr(STDIN_FILENO, &original_term) == -1)
    {
        perror("tcgetattr");
        exit(1);
    }

    atexit(disable_raw_mode);

    erase_char = original_term.c_cc[VERASE];
    kill_char = original_term.c_cc[VKILL];

    raw = original_term;
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1)
    {
        perror("tcsetattr");
        exit(1);
    }
}

void redraw()
{
    int i = 0;
    int col = 0;
    int new_lines = 1;
    int word_len;
    int j;

    printf("\r");

    for (j = 0; j < cursor_row; j++)
        printf("\033[A\r");

    for (j = 0; j < lines; j++)
    {
        printf("\033[2K");

        if (j < lines - 1)
            printf("\033[B\r");
    }

    for (j = 1; j < lines; j++)
        printf("\033[A\r");

    /* Print buffer with word wrapping */
    while (i < pos)
    {
        if (buffer[i] == ' ')
        {
            if (col >= WIDTH)
            {
                printf("\n");
                col = 0;
                new_lines++;
            }

            row_at[i] = new_lines - 1;
            col_at[i] = col;
            putchar(' ');
            col++;
            i++;
        }
        else
        {
            word_len = 0;

            while (i + word_len < pos &&
                   buffer[i + word_len] != ' ')
                word_len++;

            if (col > 0 && col + word_len > WIDTH)
            {
                printf("\n");
                col = 0;
                new_lines++;
            }

            for (j = 0; j < word_len; j++)
            {
                if (col >= WIDTH)
                {
                    printf("\n");
                    col = 0;
                    new_lines++;
                }

                row_at[i + j] = new_lines - 1;
                col_at[i + j] = col;
                putchar(buffer[i + j]);
                col++;
            }

            i += word_len;
        }
    }

    row_at[pos] = new_lines - 1;
    col_at[pos] = col;
    lines = new_lines;
    cursor_row = row_at[cursor];
    printf("\r");
    if (lines - 1 > cursor_row)
        printf("\033[%dA", lines - 1 - cursor_row);
    if (col_at[cursor] > 0)
        printf("\033[%dC", col_at[cursor]);
    fflush(stdout);
}

void move_vertical(int direction)
{
    int target = row_at[cursor] + direction;
    int best = -1, distance = WIDTH + 1, i, d;
    for (i = 0; i <= pos; i++)
    {
        if (row_at[i] != target)
            continue;
        d = abs(col_at[i] - col_at[cursor]);
        if (d < distance)
        {
            distance = d;
            best = i;
        }
    }
    if (best >= 0)
        cursor = best;
}

int read_key_byte(unsigned char *c)
{
    struct pollfd p;
    p.fd = STDIN_FILENO;
    p.events = POLLIN;
    return poll(&p, 1, 150) > 0 && read(STDIN_FILENO, c, 1) == 1;
}

void special_key(void)
{
    unsigned char a, b;
    if (!read_key_byte(&a) || (a != '[' && a != 'O') || !read_key_byte(&b))
    {
        putchar('\a');
        fflush(stdout);
        return;
    }
    if (b == 'D' && cursor > 0)
        cursor--;
    else if (b == 'C' && cursor < pos)
        cursor++;
    else if (b == 'A')
        move_vertical(-1);
    else if (b == 'B')
        move_vertical(1);
    else if (a == '[' && b == '2' && read_key_byte(&b) && b == '~')
        insert_mode = !insert_mode;
    else
        putchar('\a');
    redraw();
}

int main()
{
    unsigned char c;
    ssize_t n;

    enable_raw_mode();

    redraw();

    while (1)
    {
        n = read(STDIN_FILENO, &c, 1);

        if (n == 0)
            break;

        if (n < 0)
        {
            perror("read");
            break;
        }

        if (c == 27)
            special_key();
        else if (c == 4)
        {
            if (pos == 0)
                break;

            putchar('\a');
            fflush(stdout);
        }

        else if (c == erase_char || c == 127 || c == 8)
        {
            if (cursor > 0)
            {
                memmove(buffer + cursor - 1, buffer + cursor, pos - cursor + 1);
                cursor--;
                pos--;
                redraw();
            }
            else
            {
                putchar('\a');
                fflush(stdout);
            }
        }

        else if (c == kill_char)
        {
            pos = 0;
            cursor = 0;
            buffer[0] = '\0';
            redraw();
        }

        else if (c == 23)
        {
            int end = cursor;
            while (cursor > 0 && buffer[cursor - 1] == ' ')
                cursor--;

            while (cursor > 0 && buffer[cursor - 1] != ' ')
                cursor--;

            memmove(buffer + cursor, buffer + end, pos - end + 1);
            pos -= end - cursor;
            redraw();
        }

        else if (c == '\n' || c == '\r')
        {
            cursor = pos;
            redraw();
            printf("\n");
            fflush(stdout);

            pos = 0;
            cursor = 0;
            buffer[0] = '\0';
            lines = 1;
            cursor_row = 0;
            redraw();
        }

        else if (isprint(c))
        {
            if (!insert_mode && cursor < pos)
            {
                buffer[cursor++] = c;
                redraw();
            }
            else if (pos < MAX_LEN - 1)
            {
                memmove(buffer + cursor + 1, buffer + cursor, pos - cursor + 1);
                buffer[cursor++] = c;
                pos++;
                redraw();
            }
            else
            {
                putchar('\a');
                fflush(stdout);
            }
        }

        else
        {
            putchar('\a');
            fflush(stdout);
        }
    }

    cursor = pos;
    redraw();
    printf("\nExiting...\n");

    return 0;
}
