#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>

void print_uids(const char *stage) {
    printf("--- %s ---\n", stage);
    printf("Real UID      = %d\n", getuid());
    printf("Effective UID = %d\n", geteuid());
}

void try_open(const char *filename) {
    FILE *f = fopen(filename, "r");
    if (f == NULL) {
        perror("Ошибка открытия файла");
    } else {
        printf("Файл '%s' успешно открыт.\n", filename);
        fclose(f);
    }
}

int main(void) {
    const char *filename = "data.txt";

    print_uids("До сброса привилегий");

    try_open(filename);

    if (setuid(getuid()) != 0) {
        perror("setuid");
        exit(EXIT_FAILURE);
    }

    print_uids("После сброса привилегий");

    try_open(filename);

    return 0;
}
