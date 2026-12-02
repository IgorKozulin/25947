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

static int write_all(int fd, const char *data, size_t length)
{
    while (length > 0) {
        ssize_t written = write(fd, data, length);

        if (written == -1) {
            if (errno == EINTR)
                continue;
            return -1;
        }

        if (written == 0) {
            errno = EIO;
            return -1;
        }

        data += written;
        length -= (size_t)written;
    }

    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s CLIENT_NAME\n", argv[0]);
        return EXIT_FAILURE;
    }

    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_handler = SIG_IGN;
    sigemptyset(&action.sa_mask);

    if (sigaction(SIGPIPE, &action, NULL) == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (fd == -1) {
        perror("socket");
        return EXIT_FAILURE;
    }

    struct sockaddr_un address;
    memset(&address, 0, sizeof(address));
    address.sun_family = AF_UNIX;
    strcpy(address.sun_path, SOCKET_PATH);

    if (connect(fd, (struct sockaddr *)&address,
                sizeof(address)) == -1) {
        perror("connect");
        close(fd);
        return EXIT_FAILURE;
    }

    const char *messages[] = {
        "Hello from client!",
        "This is a test message.",
        "Mixed CASE text and numbers 12345."
    };

    size_t count = sizeof(messages) / sizeof(messages[0]);

    for (size_t i = 0; i < count; ++i) {
        char buffer[1024];

        int length = snprintf(buffer, sizeof(buffer),
                              "[%s] %s\n", argv[1], messages[i]);

        if (length < 0 || (size_t)length >= sizeof(buffer)) {
            fprintf(stderr, "Client name is too long.\n");
            close(fd);
            return EXIT_FAILURE;
        }

        if (write_all(fd, buffer, (size_t)length) == -1) {
            perror("write");
            close(fd);
            return EXIT_FAILURE;
        }

        if (i + 1 < count) {
            struct timespec delay = {1, 0};

            while (nanosleep(&delay, &delay) == -1) {
                if (errno != EINTR) {
                    perror("nanosleep");
                    close(fd);
                    return EXIT_FAILURE;
                }
            }
        }
    }

    close(fd);
    return EXIT_SUCCESS;
}
