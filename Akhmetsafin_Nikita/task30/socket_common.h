#ifndef SOCKET_COMMON_H
#define SOCKET_COMMON_H

#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE
#define __EXTENSIONS__

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

static volatile sig_atomic_t stopped;
static char socket_path[sizeof(((struct sockaddr_un *)0)->sun_path)];

static inline void remove_socket(void)
{
    if (socket_path[0] != '\0') {
        unlink(socket_path);
    }
}

static inline void stop_server(int signal_number)
{
    (void)signal_number;
    stopped = 1;
}

static inline int install_signals(void)
{
    struct sigaction action = {0};
    sigemptyset(&action.sa_mask);
    action.sa_handler = SIG_IGN;
    if (sigaction(SIGPIPE, &action, NULL) == -1) {
        return -1;
    }
    action.sa_handler = stop_server;
    if (sigaction(SIGINT, &action, NULL) == -1 ||
        sigaction(SIGTERM, &action, NULL) == -1) {
        return -1;
    }
    return 0;
}

static inline int make_address(const char *path, struct sockaddr_un *address)
{
    if (path[0] == '\0' || strlen(path) >= sizeof(address->sun_path)) {
        fprintf(stderr, "Invalid or too long socket path: %s\n", path);
        return -1;
    }
    memset(address, 0, sizeof(*address));
    address->sun_family = AF_UNIX;
    strcpy(address->sun_path, path);
    return 0;
}

static inline int make_server(const char *path)
{
    struct sockaddr_un address;
    if (make_address(path, &address) == -1) {
        return -1;
    }
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd == -1) {
        perror("socket");
        return -1;
    }
    if (bind(fd, (struct sockaddr *)&address, sizeof(address)) == -1) {
        perror("bind");
        close(fd);
        return -1;
    }
    strcpy(socket_path, path);
    if (atexit(remove_socket) != 0) {
        close(fd);
        remove_socket();
        return -1;
    }
    if (listen(fd, 32) == -1) {
        perror("listen");
        close(fd);
        return -1;
    }
    return fd;
}

static inline int set_nonblocking(int fd)
{
    int flags = fcntl(fd, F_GETFL);
    if (flags == -1 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1) {
        perror("fcntl");
        return -1;
    }
    return 0;
}

static inline int write_all(int fd, const unsigned char *data, size_t length)
{
    size_t offset = 0;
    while (offset < length) {
        ssize_t written = write(fd, data + offset, length - offset);
        if (written < 0) {
            if (errno == EINTR && !stopped) {
                continue;
            }
            perror("write");
            return -1;
        }
        if (written == 0) {
            fprintf(stderr, "write: no progress\n");
            return -1;
        }
        offset += (size_t)written;
    }
    return 0;
}

static inline int print_uppercase(unsigned char *data, size_t length)
{
    for (size_t i = 0; i < length; ++i) {
        data[i] = (unsigned char)toupper(data[i]);
    }
    return write_all(STDOUT_FILENO, data, length);
}

#endif
