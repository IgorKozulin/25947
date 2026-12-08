#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <poll.h>

#define SOCKET_PATH "./socket"
#define MAX_CLIENTS 10
#define BUFFER_SIZE 1024

volatile sig_atomic_t running = 1;

void stop_server(int sig)
{
    (void)sig;
    running = 0;
}

int main()
{
    int server_fd, client_fd;
    struct sockaddr_un addr;
    struct pollfd fds[MAX_CLIENTS + 1];
    struct sigaction sa;
    char buffer[BUFFER_SIZE];
    int nfds = 1;
    int clients = 0;
    int i, j, result;
    ssize_t n;

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = stop_server;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);

    unlink(SOCKET_PATH);

    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (server_fd == -1)
    {
        perror("socket");
        return 1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, SOCKET_PATH);

    if (bind(server_fd, (struct sockaddr *)&addr,
             sizeof(addr)) == -1)
    {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, MAX_CLIENTS) == -1)
    {
        perror("listen");
        close(server_fd);
        unlink(SOCKET_PATH);
        return 1;
    }

    for (i = 0; i <= MAX_CLIENTS; i++)
    {
        fds[i].fd = -1;
        fds[i].events = POLLIN;
        fds[i].revents = 0;
    }

    fds[0].fd = server_fd;

    printf("[SERVER] Started on %s\n", SOCKET_PATH);
    printf("[SERVER] Press Ctrl+C to stop.\n");
    fflush(stdout);

    while (running)
    {
        result = poll(fds, nfds, 1000);

        if (result < 0)
        {
            if (errno == EINTR)
                continue;

            perror("poll");
            break;
        }

        if (result == 0)
            continue;

        if (fds[0].revents & POLLIN)
        {
            client_fd = accept(server_fd, NULL, NULL);

            if (client_fd == -1)
            {
                if (errno != EINTR)
                    perror("accept");
            }
            else
            {
                for (i = 1; i <= MAX_CLIENTS; i++)
                {
                    if (fds[i].fd == -1)
                        break;
                }

                if (i > MAX_CLIENTS)
                {
                    printf("[SERVER] Too many clients.\n");
                    close(client_fd);
                }
                else
                {
                    fds[i].fd = client_fd;
                    fds[i].events = POLLIN;
                    fds[i].revents = 0;

                    if (i >= nfds)
                        nfds = i + 1;

                    clients++;

                    printf("[SERVER] Client connected "
                           "(fd=%d). Total: %d\n",
                           client_fd, clients);
                }
            }

            fflush(stdout);
        }

        for (i = 1; i < nfds; i++)
        {
            if (fds[i].fd == -1)
                continue;

            if (fds[i].revents &
                (POLLIN | POLLHUP | POLLERR | POLLNVAL))
            {
                n = read(fds[i].fd, buffer, sizeof(buffer));

                if (n > 0)
                {
                    for (j = 0; j < n; j++)
                        buffer[j] = toupper(
                            (unsigned char)buffer[j]);

                    printf("[CLIENT %d]: ", fds[i].fd);
                    fwrite(buffer, 1, (size_t)n, stdout);
                    fflush(stdout);
                }
                else
                {
                    if (n < 0 && errno == EINTR)
                        continue;

                    if (n < 0)
                        perror("read");

                    printf("[SERVER] Client %d disconnected.\n",
                           fds[i].fd);

                    close(fds[i].fd);
                    fds[i].fd = -1;
                    clients--;

                    printf("[SERVER] Remaining clients: %d\n",
                           clients);

                    fflush(stdout);
                }
            }
        }

        while (nfds > 1 && fds[nfds - 1].fd == -1)
            nfds--;
    }

    for (i = 0; i < nfds; i++)
    {
        if (fds[i].fd != -1)
            close(fds[i].fd);
    }

    unlink(SOCKET_PATH);

    printf("\n[SERVER] Stopped.\n");

    return 0;
}