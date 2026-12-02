#define _POSIX_C_SOURCE 200112L

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

#define SOCKET_PATH "./socket"
#define MORSE_MARKER '\001'

static int send_byte(int fd, unsigned char byte)
{
    ssize_t written;

    do {
        written = write(fd, &byte, 1);
    } while (written == -1 && errno == EINTR);

    if (written == 1)
        return 0;

    if (written == 0)
        errno = EIO;
    return -1;
}

static int send_file(int fd, FILE *file)
{
    if (send_byte(fd, MORSE_MARKER) == -1) {
        perror("write");
        return -1;
    }

    int c;
    while ((c = fgetc(file)) != EOF) {
        if (send_byte(fd, (unsigned char)c) == -1) {
            perror("write");
            return -1;
        }

        if (c == '.' || c == '-') {
            struct timespec delay = {0, 300000000L};
            while (nanosleep(&delay, &delay) == -1) {
                if (errno != EINTR) {
                    perror("nanosleep");
                    return -1;
                }
            }
        }
    }

    if (ferror(file)) {
        perror("read file");
        return -1;
    }

    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s FILE.txt\n", argv[0]);
        return EXIT_FAILURE;
    }

    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        perror("signal");
        return EXIT_FAILURE;
    }

    FILE *file = fopen(argv[1], "r");
    if (file == NULL) {
        perror(argv[1]);
        return EXIT_FAILURE;
    }

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd == -1) {
        perror("socket");
        fclose(file);
        return EXIT_FAILURE;
    }

    struct sockaddr_un address = {0};
    address.sun_family = AF_UNIX;
    memcpy(address.sun_path, SOCKET_PATH, sizeof(SOCKET_PATH));

    int result = EXIT_FAILURE;
    if (connect(fd, (struct sockaddr *)&address, sizeof(address)) == -1)
        perror("connect");
    else if (send_file(fd, file) == 0)
        result = EXIT_SUCCESS;

    close(fd);
    fclose(file);
    return result;
}
