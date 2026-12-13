#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <fcntl.h>
#include <aio.h>
#include <time.h>
#include <sys/socket.h>
#include <sys/un.h>

#define SOCKET_PATH "./socket"
#define MAX_CLIENTS 100

volatile sig_atomic_t keep_running = 1;

struct client
{
    int fd;
    struct aiocb cb;
    char byte;
    int active;
    int id;
};

struct client clients[MAX_CLIENTS];

void stop_server(int sig)
{
    (void)sig;
    keep_running = 0;
}

int arm_read(struct client *c)
{
    memset(&c->cb, 0, sizeof(c->cb));

    c->cb.aio_fildes = c->fd;
    c->cb.aio_buf = &c->byte;
    c->cb.aio_nbytes = 1;
    c->cb.aio_offset = 0;
    c->cb.aio_sigevent.sigev_notify = SIGEV_NONE;

    if (aio_read(&c->cb) == -1)
    {
        if (errno == EAGAIN || errno == EINTR)
            return 0;

        perror("aio_read");
        return -1;
    }

    c->active = 1;

    return 0;
}

void close_client(struct client *c)
{
    close(c->fd);
    c->fd = -1;
    c->active = 0;
}

int main()
{
    int server_fd, client_fd;
    int flags, i, err;
    int count = 0;
    int next_id = 1;
    ssize_t n;

    struct sockaddr_un addr;
    struct sigaction sa;
    struct timespec delay = {0, 10000000L};

    FILE *file;

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = stop_server;
    sigemptyset(&sa.sa_mask);

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    for (i = 0; i < MAX_CLIENTS; i++)
    {
        clients[i].fd = -1;
        clients[i].active = 0;
    }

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

    flags = fcntl(server_fd, F_GETFL, 0);

    if (flags == -1 ||
        fcntl(server_fd, F_SETFL, flags | O_NONBLOCK) == -1)
    {
        perror("fcntl");
        close(server_fd);
        unlink(SOCKET_PATH);
        return 1;
    }

    file = fopen("output.txt", "a");

    if (file == NULL)
    {
        perror("fopen");
        close(server_fd);
        unlink(SOCKET_PATH);
        return 1;
    }

    printf("[SERVER] AIO server started on %s\n", SOCKET_PATH);
    printf("[SERVER] Client 1: beep for every dot.\n");
    printf("[SERVER] Client 2: lowercase and save to file.\n");
    printf("[SERVER] Press Ctrl+C to stop.\n");
    fflush(stdout);

    while (keep_running)
    {
        while (keep_running)
        {
            client_fd = accept(server_fd, NULL, NULL);

            if (client_fd == -1)
            {
                if (errno == EINTR)
                    continue;

                if (errno != EAGAIN && errno != EWOULDBLOCK)
                    perror("accept");

                break;
            }

            for (i = 0; i < MAX_CLIENTS; i++)
            {
                if (clients[i].fd == -1)
                    break;
            }

            if (i == MAX_CLIENTS)
            {
                printf("[SERVER] Too many clients.\n");
                close(client_fd);
                continue;
            }

            flags = fcntl(client_fd, F_GETFL, 0);

            if (flags == -1 ||
                fcntl(client_fd, F_SETFL,
                      flags & ~O_NONBLOCK) == -1)
            {
                perror("fcntl");
                close(client_fd);
                continue;
            }

            clients[i].fd = client_fd;
            clients[i].id = next_id++;
            clients[i].active = 0;

            if (arm_read(&clients[i]) == -1)
            {
                close_client(&clients[i]);
                continue;
            }

            count++;

            printf("[SERVER] Client %d connected "
                   "(slot=%d fd=%d). Total: %d\n",
                   clients[i].id, i, client_fd, count);

            fflush(stdout);
        }

        for (i = 0; i < MAX_CLIENTS; i++)
        {
            struct client *c = &clients[i];

            if (c->fd == -1)
                continue;

            if (!c->active)
            {
                if (arm_read(c) == -1)
                {
                    close_client(c);
                    count--;
                }

                continue;
            }

            err = aio_error(&c->cb);

            if (err == EINPROGRESS)
                continue;

            n = aio_return(&c->cb);
            c->active = 0;

            if (err == EAGAIN || err == EINTR)
                continue;

            if (err != 0 || n < 0)
            {
                fprintf(stderr, "[SERVER] AIO error: %s\n",
                        strerror(err != 0 ? err : EIO));

                close_client(c);
                count--;
                continue;
            }

            if (n == 0)
            {
                printf("\n[SERVER] Client %d disconnected. "
                       "Remaining: %d\n",
                       c->id, count - 1);

                fflush(stdout);

                close_client(c);
                count--;
                continue;
            }

            if (c->id == 1)
            {
                write(STDOUT_FILENO, &c->byte, 1);

                if (c->byte == '.')
                {
                    write(STDOUT_FILENO, "\a", 1);
                }
            }
            else if (c->id == 2)
            {
                c->byte = tolower((unsigned char)c->byte);

                write(STDOUT_FILENO, &c->byte, 1);

                if (fputc((unsigned char)c->byte, file) == EOF ||
                    fflush(file) == EOF)
                {
                    perror("output.txt");
                    keep_running = 0;
                    break;
                }
            }
            else
            {
                c->byte = toupper((unsigned char)c->byte);

                write(STDOUT_FILENO, &c->byte, 1);
            }

            if (arm_read(c) == -1)
            {
                close_client(c);
                count--;
            }
        }

        nanosleep(&delay, NULL);
    }

    for (i = 0; i < MAX_CLIENTS; i++)
    {
        struct client *c = &clients[i];

        if (c->fd == -1)
            continue;

        if (c->active)
        {
            const struct aiocb *requests[1];

            requests[0] = &c->cb;

            shutdown(c->fd, SHUT_RDWR);
            aio_cancel(c->fd, &c->cb);

            while (aio_error(&c->cb) == EINPROGRESS)
                aio_suspend(requests, 1, NULL);

            aio_return(&c->cb);
            c->active = 0;
        }

        close_client(c);
    }

    fclose(file);
    close(server_fd);
    unlink(SOCKET_PATH);

    printf("\n[SERVER] Stopped.\n");

    return 0;
}