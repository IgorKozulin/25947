
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <ctype.h>
#include <string.h>
#include <errno.h>

#define SOCKET_PATH "/tmp/task30_socket"

int main(void)
{
    int server_fd, client_fd;
    struct sockaddr_un address;
    char buffer[256];
    ssize_t count;

    // Создаем Unix domain socket
    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);

    if (server_fd == -1) {
        perror("socket");
        return 1;
    }

    // Указываем адрес сокета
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

    // Начинаем ожидать подключения
    if (listen(server_fd, 1) == -1) {
        perror("listen");
        close(server_fd);
        unlink(SOCKET_PATH);
        return 1;
    }

    printf("Server is waiting for client...\n");
    fflush(stdout);

    // Принимаем подключение клиента
    client_fd = accept(server_fd, NULL, NULL);

    if (client_fd == -1) {
        perror("accept");
        close(server_fd);
        unlink(SOCKET_PATH);
        return 1;
    }

    printf("Client connected.\n");
    fflush(stdout);

    // Получаем текст от клиента
    while ((count = read(client_fd, buffer, sizeof(buffer))) > 0) {

        // Переводим символы в верхний регистр
        for (ssize_t i = 0; i < count; i++) {
            buffer[i] = (char)toupper((unsigned char)buffer[i]);
        }

        // Выводим результат в терминал сервера
        if (fwrite(buffer, 1, (size_t)count, stdout) != (size_t)count) {
            perror("fwrite");
            break;
        }

        fflush(stdout);
    }

    if (count < 0) {
        perror("read");
    }

    // Закрываем соединение
    close(client_fd);
    close(server_fd);
    unlink(SOCKET_PATH);

    printf("\nClient disconnected. Server finished.\n");

    return count < 0 ? 1 : 0;
}

