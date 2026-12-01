#include "socket_common.h"

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <socket-path>\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (install_signals() == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    int listener = make_server(argv[1]);
    if (listener == -1) {
        return EXIT_FAILURE;
    }

    int client = -1;
    while (!stopped) {
        client = accept(listener, NULL, NULL);
        if (client >= 0) {
            break;
        }
        if (errno != EINTR) {
            perror("accept");
            close(listener);
            return EXIT_FAILURE;
        }
    }
    close(listener);
    if (client == -1) {
        return EXIT_SUCCESS;
    }

    unsigned char buffer[4096];
    int result = EXIT_SUCCESS;
    while (!stopped) {
        ssize_t length = read(client, buffer, sizeof(buffer));
        if (length == 0) {
            break;
        }
        if (length < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("read");
            result = EXIT_FAILURE;
            break;
        }
        if (print_uppercase(buffer, (size_t)length) == -1) {
            result = EXIT_FAILURE;
            break;
        }
    }

    close(client);
    return result;
}
