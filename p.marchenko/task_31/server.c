    #define _POSIX_C_SOURCE 200112L

    #include <ctype.h>
    #include <errno.h>
    #include <fcntl.h>
    #include <poll.h>
    #include <signal.h>
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <sys/socket.h>
    #include <sys/un.h>
    #include <unistd.h>

    #define MAX_CLIENTS 64
    #define SOCKET_PATH "./socket"
    #define MORSE_MARKER '\001'

    enum client_mode { UNKNOWN, TEXT, MORSE };

    static volatile sig_atomic_t stopping;

    static void stop_server(int signal_number)
    {
        (void)signal_number;
        stopping = 1;
    }

    static int set_nonblocking(int fd)
    {
        int flags = fcntl(fd, F_GETFL, 0);

        if (flags == -1)
            return -1;

        return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    }

    static int process_data(enum client_mode *mode,
                            unsigned char *buffer, size_t length)
    {
        size_t start = 0;
        size_t output_length = 0;

        if (*mode == UNKNOWN) {
            if (buffer[0] == MORSE_MARKER) {
                *mode = MORSE;
                start = 1;
            } else {
                *mode = TEXT;
            }
        }

        for (size_t i = start; i < length; ++i) {
            unsigned char c = buffer[i];

            if (*mode == TEXT)
                buffer[output_length++] = (unsigned char)toupper(c);
            else if (c == '.')
                buffer[output_length++] = '\a';
        }

        if (output_length > 0 &&
            (fwrite(buffer, 1, output_length, stdout) != output_length ||
            fflush(stdout) == EOF))
            return -1;

        return 0;
    }

    int main(void)
    {
        struct sigaction action = {0};
        action.sa_handler = stop_server;
        sigemptyset(&action.sa_mask);

        if (sigaction(SIGINT, &action, NULL) == -1 ||
            sigaction(SIGTERM, &action, NULL) == -1 ||
            signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
            perror("signal setup");
            return EXIT_FAILURE;
        }

        int listener = socket(AF_UNIX, SOCK_STREAM, 0);
        if (listener == -1) {
            perror("socket");
            return EXIT_FAILURE;
        }

        struct sockaddr_un address = {0};
        address.sun_family = AF_UNIX;
        memcpy(address.sun_path, SOCKET_PATH, sizeof(SOCKET_PATH));

        if (bind(listener, (struct sockaddr *)&address, sizeof(address)) == -1) {
            perror("bind");
            close(listener);
            return EXIT_FAILURE;
        }

        if (set_nonblocking(listener) == -1 ||
            listen(listener, MAX_CLIENTS) == -1) {
            perror("listener setup");
            close(listener);
            unlink(SOCKET_PATH);
            return EXIT_FAILURE;
        }

        struct pollfd fds[MAX_CLIENTS + 1];
        enum client_mode modes[MAX_CLIENTS + 1];

        fds[0] = (struct pollfd){listener, POLLIN, 0};
        for (int i = 1; i <= MAX_CLIENTS; ++i)
            fds[i] = (struct pollfd){-1, POLLIN, 0};

        fprintf(stderr, "Listening on %s. Ctrl+C to stop.\n", SOCKET_PATH);

        int result = EXIT_SUCCESS;

        while (!stopping) {
            int ready = poll(fds, MAX_CLIENTS + 1, 1000);

            if (ready == -1) {
                if (errno == EINTR)
                    continue;
                perror("poll");
                result = EXIT_FAILURE;
                break;
            }

            if (fds[0].revents & (POLLERR | POLLHUP | POLLNVAL)) {
                fputs("Listening socket failed.\n", stderr);
                result = EXIT_FAILURE;
                break;
            }

            for (int i = 1; i <= MAX_CLIENTS; ++i) {
                short events = fds[i].revents;
                if (fds[i].fd == -1 || events == 0)
                    continue;

                if (!(events & POLLNVAL) &&
                    (events & (POLLIN | POLLHUP | POLLERR))) {
                    unsigned char buffer[4096];
                    ssize_t length = read(fds[i].fd, buffer, sizeof(buffer));

                    if (length > 0) {
                        if (process_data(&modes[i], buffer, (size_t)length) == -1) {
                            perror("stdout");
                            result = EXIT_FAILURE;
                            stopping = 1;
                            break;
                        }
                        continue;
                    }

                    if (length == -1) {
                        if (errno == EINTR)
                            continue;
                        if (errno == EAGAIN || errno == EWOULDBLOCK) {
                            if (!(events & (POLLHUP | POLLERR)))
                                continue;
                        } else {
                            perror("read");
                        }
                    }
                }

                close(fds[i].fd);
                fds[i].fd = -1;
            }

            if (stopping || !(fds[0].revents & POLLIN))
                continue;

            int fd = accept(listener, NULL, NULL);

            if (fd == -1) {
                if (errno != EINTR && errno != EAGAIN && errno != EWOULDBLOCK)
                    perror("accept");
                continue;
            }

            int slot = 1;
            while (slot <= MAX_CLIENTS && fds[slot].fd != -1)
                ++slot;

            if (slot > MAX_CLIENTS) {
                fputs("Too many clients.\n", stderr);
                close(fd);
            } else if (set_nonblocking(fd) == -1) {
                perror("fcntl");
                close(fd);
            } else {
                fds[slot] = (struct pollfd){fd, POLLIN, 0};
                modes[slot] = UNKNOWN;
            }
        }

        for (int i = 0; i <= MAX_CLIENTS; ++i) {
            if (fds[i].fd != -1)
                close(fds[i].fd);
        }

        if (unlink(SOCKET_PATH) == -1) {
            perror("unlink");
            result = EXIT_FAILURE;
        }

        return result;
    }
