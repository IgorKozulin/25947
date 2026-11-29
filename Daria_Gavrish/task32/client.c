
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <string.h>
#include <errno.h>

#define SOCKET_PATH "/tmp/task32_socket"

int main(void)
{
    int client_fd;
    struct sockaddr_un address;
    char buffer[256];

    // Создаем сокет клиента
    client_fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (client_fd == -1) {
        perror("socket");
        return 1;
    }

    // Настраиваем адрес сервера
    memset(&address, 0, sizeof(address));
    address.sun_family = AF_UNIX;
    strcpy(address.sun_path, SOCKET_PATH);

    // Подключаемся к серверу
    if (connect(client_fd, (struct sockaddr *)&address,
                sizeof(address)) == -1) {
        perror("connect");
        close(client_fd);
        return 1;
    }

    printf("Connected to server.\n");
    printf("Enter text (Ctrl+D to finish):\n");

    // Читаем текст с клавиатуры
    while (fgets(buffer, sizeof(buffer), stdin) != NULL) {
        size_t length = strlen(buffer);
        size_t sent = 0;

        // Отправляем весь текст серверу
        while (sent < length) {
            ssize_t count = write(client_fd,
                                  buffer + sent,
                                  length - sent);

            if (count < 0) {
                if (errno == EINTR) {
                    continue;
                }

                perror("write");
                close(client_fd);
                return 1;
            }

            if (count == 0) {
                fprintf(stderr, "Connection closed\n");
                close(client_fd);
                return 1;
            }

            sent += (size_t)count;
        }
    }

    // Закрываем соединение
    close(client_fd);

    printf("Client finished.\n");

    return 0;
}

// cd ~/projects/25947/Daria_Gavrish/task32
// ./client

