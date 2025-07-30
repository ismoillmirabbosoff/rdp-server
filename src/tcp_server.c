#include "../include/rdp_types.h"
#include "../include/rdp_protocol.h"
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

rdp_server_t *rdp_server_create(int port) {
    rdp_server_t *server = malloc(sizeof(rdp_server_t));
    if (!server) {
        printf("Ошибка выделения памяти для сервера\n");
        return NULL;
    }
    memset(server, 0, sizeof(rdp_server_t));
    server->port = port;
    server->running = false;
    return server;
}

int rdp_server_start(rdp_server_t *server) {
    struct sockaddr_in server_addr;

    // Создание сокета
    server->server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server->server_fd < 0) {
        printf("Ошибка создания сокета: %s\n", strerror(errno));
        return RDP_ERROR_NETWORK;
    }

    // Настройка адреса сервера
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(server->port);

    // Разрешение повторного использования адреса
    int opt = 1;
    if (setsockopt(server->server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        printf("Ошибка настройки сокета: %s\n", strerror(errno));
        close(server->server_fd);
        return RDP_ERROR_NETWORK;
    }

    // Привязка к адресу
    if (bind(server->server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        printf("Ошибка привязки к порту %d: %s\n", server->port, strerror(errno));
        close(server->server_fd);
        return RDP_ERROR_NETWORK;
    }

    // Начало прослушивания
    if (listen(server->server_fd, 10) < 0) {
        printf("Ошибка начала прослушивания: %s\n", strerror(errno));
        close(server->server_fd);
        return RDP_ERROR_NETWORK;
    }

    server->running = true;
    printf("RDP-сервер запущен на порту %d\n", server->port);
    return RDP_SUCCESS;
}

rdp_connection_t *rdp_connection_create(int client_fd, struct sockaddr_in *client_addr) {
    rdp_connection_t *conn = malloc(sizeof(rdp_connection_t));
    if (!conn) {
        return NULL;
    }

    conn->socket_fd = client_fd;
    conn->client_addr = *client_addr;
    conn->connected = true;

    // Выделение буфера для данных
    conn->buffer = malloc(RDP_BUFFER_SIZE);
    if (!conn->buffer) {
        free(conn);
        return NULL;
    }

    conn->buffer_size = RDP_BUFFER_SIZE;
    conn->buffer_pos = 0;
    return conn;
}

void rdp_connection_destroy(rdp_connection_t *conn) {
    if (conn) {
        if (conn->connected) {
            close(conn->socket_fd);
        }
        if (conn->buffer) {
            free(conn->buffer);
        }
        free(conn);
    }
}

int rdp_server_accept_connection(rdp_server_t *server) {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);

    int client_fd = accept(server->server_fd, (struct sockaddr *)&client_addr, &client_len);
    if (client_fd < 0) {
        printf("Ошибка принятия соединения: %s\n", strerror(errno));
        return RDP_ERROR_NETWORK;
    }

    // Проверка лимита соединений
    if (server->connection_count >= RDP_MAX_CONNECTIONS) {
        printf("Достигнут лимит соединений\n");
        close(client_fd);
        return RDP_ERROR_GENERAL;
    }

    // Создание объекта соединения
    rdp_connection_t *conn = rdp_connection_create(client_fd, &client_addr);
    if (!conn) {
        printf("Ошибка создания соединения\n");
        close(client_fd);
        return RDP_ERROR_MEMORY;
    }

    // Добавление в список соединений
    server->connections[server->connection_count] = conn;
    server->connection_count++;

    printf("Новое соединение от %s:%d\n", inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
    return RDP_SUCCESS;
}

void rdp_server_remove_connection(rdp_server_t *server, rdp_connection_t *conn) {
    for (int i = 0; i < server->connection_count; i++) {
        if (server->connections[i] == conn) {
            for (int j = i; j < server->connection_count - 1; j++) {
                server->connections[j] = server->connections[j + 1];
            }
            server->connection_count--;
            break;
        }
    }
    rdp_connection_destroy(conn);
}

int rdp_handle_client_data(rdp_server_t *server, rdp_connection_t *conn) {
    ssize_t bytes_received = recv(conn->socket_fd,
                                  conn->buffer + conn->buffer_pos,
                                  conn->buffer_size - conn->buffer_pos,
                                  0);

    if (bytes_received <= 0) {
        if (bytes_received == 0) {
            printf("Клиент отключился\n");
        } else {
            printf("Ошибка чтения данных: %s\n", strerror(errno));
        }

        // Удаление соединения
        rdp_server_remove_connection(server, conn);
        return RDP_ERROR_NETWORK;
    }

    conn->buffer_pos += bytes_received;

    // Обработка полученных данных
    return rdp_process_data(conn);
}

void rdp_server_main_loop(rdp_server_t *server) {
    fd_set read_fds;
    int max_fd;

    while (server->running) {
        FD_ZERO(&read_fds);
        FD_SET(server->server_fd, &read_fds);
        max_fd = server->server_fd;

        // Добавление клиентских сокетов
        for (int i = 0; i < server->connection_count; i++) {
            if (server->connections[i]->connected) {
                FD_SET(server->connections[i]->socket_fd, &read_fds);
                if (server->connections[i]->socket_fd > max_fd) {
                    max_fd = server->connections[i]->socket_fd;
                }
            }
        }

        // Ожидание активности на сокетах
        int activity = select(max_fd + 1, &read_fds, NULL, NULL, NULL);
        if (activity < 0) {
            printf("Ошибка select: %s\n", strerror(errno));
            break;
        }

        // Новое соединение
        if (FD_ISSET(server->server_fd, &read_fds)) {
            rdp_server_accept_connection(server);
        }

        // Обработка данных от клиентов
        for (int i = 0; i < server->connection_count; i++) {
            rdp_connection_t *conn = server->connections[i];
            if (conn->connected && FD_ISSET(conn->socket_fd, &read_fds)) {
                rdp_handle_client_data(server, conn);
            }
        }
    }
}

void rdp_server_stop(rdp_server_t *server) {
    server->running = false;

    for (int i = 0; i < server->connection_count; i++) {
        rdp_connection_destroy(server->connections[i]);
    }

    if (server->server_fd >= 0) {
        close(server->server_fd);
    }

    printf("RDP-сервер остановлен\n");
}

void rdp_server_destroy(rdp_server_t *server) {
    if (server) {
        if (server->running) {
            rdp_server_stop(server);
        }
        free(server);
    }
}
