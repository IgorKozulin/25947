
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <poll.h>
#include <ctype.h>
#include <string.h>
#include <errno.h>
#include <signal.h>

#define SOCKET_PATH "/tmp/task31_socket"
#define MAX_CLIENTS 100
#define BUFFER_SIZE 256

int main(void)
{
    int server_fd;
    struct sockaddr_un address;
    struct pollfd fds[MAX_CLIENTS + 1];
    char buffer[BUFFER_SIZE];
    int nfds = 1;

    // Создаем сокет сервера
    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (server_fd == -1) {
        perror("socket");
        return 1;
    }

    // Настраиваем адрес сокета
    memset(&address, 0, sizeof(address));
    address.sun_family = AF_UNIX;
    strcpy(address.sun_path, SOCKET_PATH);

    // Удаляем старый файл сокета
    unlink(SOCKET_PATH);

    // Привязываем сокет к адресу
    if (bind(server_fd, (struct sockaddr *)&address,
             sizeof(address)) == -1) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    // Начинаем прослушивание
    if (listen(server_fd, MAX_CLIENTS) == -1) {
        perror("listen");
        close(server_fd);
        unlink(SOCKET_PATH);
        return 1;
    }

    // Добавляем серверный сокет в poll
    fds[0].fd = server_fd;
    fds[0].events = POLLIN;

    printf("Server is waiting for clients...\n");
    fflush(stdout);

    // Основной цикл сервера
    while (1) {

        // Ожидаем события на сокетах
        int ready = poll(fds, nfds, -1);

        if (ready == -1) {
            if (errno == EINTR) {
                continue;
            }

            perror("poll");
            break;
        }

        // Проверяем новые подключения
        if (fds[0].revents & POLLIN) {
            int client_fd = accept(server_fd, NULL, NULL);

            if (client_fd == -1) {
                perror("accept");
            } else if (nfds <= MAX_CLIENTS) {
                fds[nfds].fd = client_fd;
                fds[nfds].events = POLLIN;
                fds[nfds].revents = 0;
                nfds++;

                printf("Client connected: %d\n", client_fd);
                fflush(stdout);
            } else {
                printf("Too many clients\n");
                close(client_fd);
            }
        }

        // Проверяем данные от каждого клиента
        for (int i = 1; i < nfds; i++) {
            if (fds[i].revents & (POLLIN | POLLHUP | POLLERR | POLLNVAL)) {

                ssize_t count = read(fds[i].fd, buffer, sizeof(buffer));

                if (count > 0) {

                    // Переводим текст в верхний регистр
                    for (ssize_t j = 0; j < count; j++) {
                        buffer[j] = (char)toupper(
                            (unsigned char)buffer[j]);
                    }

                    // Выводим текст в терминал сервера
                    fwrite(buffer, 1, (size_t)count, stdout);
                    fflush(stdout);

                } else {

                    // Закрываем отключившегося клиента
                    printf("\nClient disconnected: %d\n", fds[i].fd);
                    fflush(stdout);

                    close(fds[i].fd);

                    // Удаляем клиента из массива
                    for (int j = i; j < nfds - 1; j++) {
                        fds[j] = fds[j + 1];
                    }

                    nfds--;
                    i--;
                }
            }
        }
    }

    // Закрываем все соединения
    for (int i = 0; i < nfds; i++) {
        close(fds[i].fd);
    }

    unlink(SOCKET_PATH);

    return 0;
}

// cd ~/projects/25947/Daria_Gavrish/task31
// ./server

