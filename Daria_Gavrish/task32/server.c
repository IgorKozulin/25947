
#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <fcntl.h>
#include <signal.h>
#include <ctype.h>
#include <string.h>
#include <errno.h>

#define SOCKET_PATH "/tmp/task32_socket"
#define MAX_CLIENTS 100
#define BUFFER_SIZE 256

static volatile sig_atomic_t running = 1;

// Обрабатываем сигнал о готовности сокета
static void handle_sigio(int sig)
{
    (void)sig;
}

// Обрабатываем завершение сервера
static void handle_sigint(int sig)
{
    (void)sig;
    running = 0;
}

// Включаем асинхронный и неблокирующий режим
static int set_async(int fd)
{
    if (fcntl(fd, F_SETOWN, getpid()) == -1) {
        return -1;
    }

    int flags = fcntl(fd, F_GETFL);

    if (flags == -1) {
        return -1;
    }

    return fcntl(fd, F_SETFL, flags | O_ASYNC | O_NONBLOCK);
}

int main(void)
{
    int server_fd;
    int clients[MAX_CLIENTS];
    int client_count = 0;
    struct sockaddr_un address;
    struct sigaction action;
    sigset_t blocked, oldmask;
    char buffer[BUFFER_SIZE];

    // Настраиваем обработчик SIGIO
    memset(&action, 0, sizeof(action));
    action.sa_handler = handle_sigio;
    sigemptyset(&action.sa_mask);
    sigaction(SIGIO, &action, NULL);

    // Настраиваем обработчик Ctrl+C
    action.sa_handler = handle_sigint;
    sigaction(SIGINT, &action, NULL);

    // Блокируем SIGIO на время обработки данных
    sigemptyset(&blocked);
    sigaddset(&blocked, SIGIO);

    if (sigprocmask(SIG_BLOCK, &blocked, &oldmask) == -1) {
        perror("sigprocmask");
        return 1;
    }

    // Создаем серверный сокет
    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (server_fd == -1) {
        perror("socket");
        return 1;
    }

    // Настраиваем адрес сокета
    memset(&address, 0, sizeof(address));
    address.sun_family = AF_UNIX;
    strcpy(address.sun_path, SOCKET_PATH);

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

    // Включаем асинхронный режим сервера
    if (set_async(server_fd) == -1) {
        perror("fcntl");
        close(server_fd);
        unlink(SOCKET_PATH);
        return 1;
    }

    printf("Async server is waiting for clients...\n");
    fflush(stdout);

    // Основной цикл сервера
    while (running) {

        // Принимаем всех ожидающих клиентов
        while (running) {
            int client_fd = accept(server_fd, NULL, NULL);

            if (client_fd == -1) {
                if (errno == EINTR) {
                    continue;
                }

                if (errno != EAGAIN && errno != EWOULDBLOCK) {
                    perror("accept");
                }

                break;
            }

            if (client_count == MAX_CLIENTS) {
                printf("Too many clients\n");
                close(client_fd);
                continue;
            }

            // Включаем асинхронный режим клиента
            if (set_async(client_fd) == -1) {
                perror("fcntl");
                close(client_fd);
                continue;
            }

            clients[client_count++] = client_fd;

            printf("Client connected: %d\n", client_fd);
            fflush(stdout);
        }

        // Проверяем данные всех клиентов
        for (int i = 0; i < client_count && running; i++) {
            int disconnected = 0;

            while (running) {
                ssize_t count = read(clients[i], buffer, sizeof(buffer));

                if (count > 0) {

                    // Переводим текст в верхний регистр
                    for (ssize_t j = 0; j < count; j++) {
                        buffer[j] = (char)toupper(
                            (unsigned char)buffer[j]);
                    }

                    // Выводим текст сервера
                    fwrite(buffer, 1, (size_t)count, stdout);
                    fflush(stdout);

                } else if (count == 0) {
                    disconnected = 1;
                    break;

                } else if (errno == EINTR) {
                    continue;

                } else if (errno == EAGAIN ||
                           errno == EWOULDBLOCK) {
                    break;

                } else {
                    perror("read");
                    disconnected = 1;
                    break;
                }
            }

            // Удаляем отключившегося клиента
            if (disconnected) {
                printf("\nClient disconnected: %d\n", clients[i]);
                fflush(stdout);

                close(clients[i]);

                for (int j = i; j < client_count - 1; j++) {
                    clients[j] = clients[j + 1];
                }

                client_count--;
                i--;
            }
        }

        // Ждем следующий сигнал без потери уведомлений
        if (running) {
            sigsuspend(&oldmask);
        }
    }

    // Закрываем соединения
    for (int i = 0; i < client_count; i++) {
        close(clients[i]);
    }

    close(server_fd);
    unlink(SOCKET_PATH);

    printf("\nServer finished.\n");

    return 0;
}

// cd ~/projects/25947/Daria_Gavrish/task32
// ./server

