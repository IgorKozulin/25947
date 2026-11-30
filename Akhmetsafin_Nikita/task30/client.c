#include "socket_common.h"

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <socket-path>\n", argv[0]);
        return EXIT_FAILURE;
    }

    struct sockaddr_un address;
    if (make_address(argv[1], &address) == -1) {
        return EXIT_FAILURE;
    }

    struct sigaction action = {0};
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
    if (connect(fd, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("connect");
        close(fd);
        return EXIT_FAILURE;
    }

    unsigned char buffer[4096];
    int result = EXIT_SUCCESS;
    for (;;) {
        ssize_t length = read(STDIN_FILENO, buffer, sizeof(buffer));
        if (length < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("stdin");
            result = EXIT_FAILURE;
            break;
        }
        if (length == 0) {
            break;
        }
        if (write_all(fd, buffer, (size_t)length) == -1) {
            result = EXIT_FAILURE;
            break;
        }
    }

    close(fd);
    return result;
}
