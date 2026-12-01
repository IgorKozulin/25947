#include "socket_common.h"

#include <sys/file.h>

static int enable_async(int fd)
{
    if (fcntl(fd, F_SETOWN, getpid()) == -1) {
        perror("fcntl F_SETOWN");
        return -1;
    }
    int flags = fcntl(fd, F_GETFL);
    if (flags == -1 || fcntl(fd, F_SETFL, flags | O_NONBLOCK | FASYNC) == -1) {
        perror("fcntl FASYNC");
        return -1;
    }
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <socket-path>\n", argv[0]);
        return EXIT_FAILURE;
    }

    sigset_t signals;
    sigemptyset(&signals);
    sigaddset(&signals, SIGIO);
    sigaddset(&signals, SIGINT);
    sigaddset(&signals, SIGTERM);
    if (sigprocmask(SIG_BLOCK, &signals, NULL) == -1) {
        perror("sigprocmask");
        return EXIT_FAILURE;
    }
    if (install_signals() == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    struct sigaction io_action = {0};
    io_action.sa_handler = SIG_DFL;
    sigemptyset(&io_action.sa_mask);
    if (sigaction(SIGIO, &io_action, NULL) == -1) {
        perror("sigaction SIGIO");
        return EXIT_FAILURE;
    }

    int listener = make_server(argv[1]);
    if (listener == -1) {
        return EXIT_FAILURE;
    }
    if (enable_async(listener) == -1) {
        close(listener);
        return EXIT_FAILURE;
    }

    size_t capacity = 16;
    size_t count = 0;
    int *clients = malloc(capacity * sizeof(*clients));
    if (clients == NULL) {
        perror("malloc");
        close(listener);
        return EXIT_FAILURE;
    }

    int result = EXIT_SUCCESS;
    unsigned char buffer[4096];
    while (!stopped) {
        int progress = 0;
        int fd = accept(listener, NULL, NULL);
        if (fd >= 0) {
            if (enable_async(fd) == -1) {
                close(fd);
                result = EXIT_FAILURE;
                break;
            }
            if (count == capacity) {
                size_t next_capacity = capacity * 2;
                int *next = realloc(clients, next_capacity * sizeof(*next));
                if (next == NULL) {
                    perror("realloc");
                    close(fd);
                    result = EXIT_FAILURE;
                    break;
                }
                clients = next;
                capacity = next_capacity;
            }
            clients[count++] = fd;
            progress = 1;
        } else if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) {
            perror("accept");
            result = EXIT_FAILURE;
            break;
        }

        for (size_t i = 0; i < count;) {
            ssize_t length = read(clients[i], buffer, sizeof(buffer));
            if (length > 0) {
                progress = 1;
                if (print_uppercase(buffer, (size_t)length) == -1) {
                    result = EXIT_FAILURE;
                    stopped = 1;
                    break;
                }
                ++i;
            } else if (length < 0 &&
                       (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)) {
                ++i;
            } else {
                if (length < 0) {
                    perror("client read");
                }
                close(clients[i]);
                clients[i] = clients[--count];
                progress = 1;
            }
        }

        sigset_t pending;
        if (sigpending(&pending) == -1) {
            perror("sigpending");
            result = EXIT_FAILURE;
            break;
        }
        if (sigismember(&pending, SIGINT) || sigismember(&pending, SIGTERM)) {
            break;
        }
        if (stopped || progress) {
            continue;
        }

        int signal_number;
        int error = sigwait(&signals, &signal_number);
        if (error != 0) {
            fprintf(stderr, "sigwait: %s\n", strerror(error));
            result = EXIT_FAILURE;
            break;
        }
        if (signal_number == SIGINT || signal_number == SIGTERM) {
            break;
        }
    }

    for (size_t i = 0; i < count; ++i) {
        close(clients[i]);
    }
    free(clients);
    close(listener);
    return result;
}
