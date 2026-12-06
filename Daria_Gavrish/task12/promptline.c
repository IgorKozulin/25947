
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include "shell.h"

int promptline(char *prompt, char *line, int sizline)
{
    int n = 0;
    char ch;
    ssize_t count;

    // Выводим приглашение
    write(STDOUT_FILENO, prompt, strlen(prompt));

    // Читаем строку посимвольно
    while (1) {
        count = read(STDIN_FILENO, &ch, 1);

        if (count == -1) {
            if (errno == EINTR) {
                continue;
            }

            perror("read");
            return -1;
        }

        // Обрабатываем конец ввода
        if (count == 0) {
            line[n] = '\0';
            return n;
        }

        // Проверяем размер буфера
        if (n >= sizline - 1) {
            fprintf(stderr, "Command line too long\n");

            while (ch != '\n') {
                count = read(STDIN_FILENO, &ch, 1);

                if (count <= 0) {
                    break;
                }
            }

            line[0] = '\0';
            return 1;
        }

        // Продолжаем команду на следующей строке
        if (ch == '\n' && n > 0 && line[n - 1] == '\\') {
            n--;
            line[n++] = ' ';
            continue;
        }

        // Завершаем чтение строки
        if (ch == '\n') {
            line[n] = '\0';
            return n + 1;
        }

        line[n++] = ch;
    }
}

