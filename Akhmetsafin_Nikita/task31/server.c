#include "socket_common.h"

#include <poll.h>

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
    if (set_nonblocking(listener) == -1) {
        close(listener);
        return EXIT_FAILURE;
    }

    size_t capacity = 16;
    size_t count = 1;
    struct pollfd *connections = malloc(capacity * sizeof(*connections));
    if (connections == NULL) {
        perror("malloc");
        close(listener);
        return EXIT_FAILURE;
    }
    connections[0] = (struct pollfd){listener, POLLIN, 0};

    int result = EXIT_SUCCESS;
    unsigned char buffer[4096];
    while (!stopped) {
        if (poll(connections, (nfds_t)count, 1000) == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("poll");
            result = EXIT_FAILURE;
            break;
        }

        if (connections[0].revents & (POLLERR | POLLHUP | POLLNVAL)) {
            fprintf(stderr, "Listening socket failed\n");
            result = EXIT_FAILURE;
            break;
        }
        if (connections[0].revents & POLLIN) {
            int fd = accept(listener, NULL, NULL);
            if (fd == -1) {
                if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) {
                    perror("accept");
                    result = EXIT_FAILURE;
                    break;
                }
            } else {
                if (set_nonblocking(fd) == -1) {
                    close(fd);
                    result = EXIT_FAILURE;
                    break;
                }
                if (count == capacity) {
                    size_t next_capacity = capacity * 2;
                    struct pollfd *next = realloc(connections,
                                                  next_capacity * sizeof(*next));
                    if (next == NULL) {
                        perror("realloc");
                        close(fd);
                        result = EXIT_FAILURE;
                        break;
                    }
                    connections = next;
                    capacity = next_capacity;
                }
                connections[count++] = (struct pollfd){fd, POLLIN, 0};
            }
        }

        for (size_t i = 1; i < count;) {
            if (!(connections[i].revents & (POLLIN | POLLHUP | POLLERR | POLLNVAL))) {
                ++i;
                continue;
            }
            ssize_t length = read(connections[i].fd, buffer, sizeof(buffer));
            if (length > 0) {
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
                close(connections[i].fd);
                connections[i] = connections[--count];
            }
        }
    }

    for (size_t i = 0; i < count; ++i) {
        close(connections[i].fd);
    }
    free(connections);
    return result;
}
