#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <time.h>
#include <sys/socket.h>
#include <sys/un.h>

#define SOCKET_PATH "./socket"
#define BUFFER_SIZE 1024

int write_all(int fd, const char *buffer, size_t len)
{
    size_t sent = 0;
    ssize_t n;

    while (sent < len)
    {
        n = write(fd, buffer + sent, len - sent);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            return -1;

        sent += (size_t)n;
    }

    return 0;
}

int main(int argc, char *argv[])
{
    int client_fd;
    int i;

    struct sockaddr_un addr;
    struct timespec delay = {0, 500000000L};

    char buffer[BUFFER_SIZE];

    const char *name = argc > 1 ? argv[1] : "client";

    const char *messages[] =
    {
        "hello from client\n",
        "this is a test message\n",
        "asynchronous io is awesome\n"
    };

    signal(SIGPIPE, SIG_IGN);

    client_fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (client_fd == -1)
    {
        perror("socket");
        return 1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, SOCKET_PATH);

    if (connect(client_fd, (struct sockaddr *)&addr,
                sizeof(addr)) == -1)
    {
        perror("connect");
        close(client_fd);
        return 1;
    }

    printf("[CLIENT] Connected to server.\n");

    for (i = 0; i < 3; i++)
    {
        snprintf(buffer, sizeof(buffer),
                 "[%s] %s", name, messages[i]);

        if (write_all(client_fd, buffer, strlen(buffer)) == -1)
        {
            perror("write");
            close(client_fd);
            return 1;
        }

        printf("[CLIENT] Sent: %s", buffer);
        fflush(stdout);

        nanosleep(&delay, NULL);
    }

    close(client_fd);

    printf("[CLIENT] Disconnected.\n");

    return 0;
}