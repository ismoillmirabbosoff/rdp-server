#include "../include/rdp_types.h"
#include "../include/rdp_protocol.h"
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>
#include <arpa/inet.h>

typedef struct {
    rdp_connection_t *connection;
    pthread_t thread;
    bool active;
} connection_thread_t;

int rdp_send_welcome_message(rdp_connection_t *conn) {
    const char *welcome = "RDP Server v1.0 Ready";
    return rdp_send_packet(conn, RDP_PDU_TYPE_DATA, (uint8_t *)welcome, strlen(welcome));
}

int rdp_send_keepalive(rdp_connection_t *conn) {
    uint8_t keepalive_data[] = {0xFF, 0xFF, 0x00, 0x00};
    return rdp_send_packet(conn, RDP_PDU_TYPE_DATA, keepalive_data, sizeof(keepalive_data));
}

static connection_thread_t connection_threads[RDP_MAX_CONNECTIONS];
static int thread_count = 0;
static pthread_mutex_t thread_mutex = PTHREAD_MUTEX_INITIALIZER;

void *connection_handler_thread(void *arg) {
    rdp_connection_t *conn = (rdp_connection_t *)arg;

    printf("Поток обработки соединения запущен для клиента %s\n",
           inet_ntoa(conn->client_addr.sin_addr));

    // Отправка приветственного сообщения
    rdp_send_welcome_message(conn);

    // Основной цикл обработки данных
    while (conn->connected) {
        fd_set read_fds;
        struct timeval timeout;

        FD_ZERO(&read_fds);
        FD_SET(conn->socket_fd, &read_fds);

        timeout.tv_sec = 1; // Таймаут 1 секунда
        timeout.tv_usec = 0;

        int activity = select(conn->socket_fd + 1, &read_fds, NULL, NULL, &timeout);

        if (activity < 0) {
            printf("Ошибка select в потоке соединения\n");
            break;
        }

        if (activity == 0) {
            // Таймаут - отправка keep-alive
            rdp_send_keepalive(conn);
            continue;
        }

        if (FD_ISSET(conn->socket_fd, &read_fds)) {
            ssize_t bytes = recv(conn->socket_fd,
                                 conn->buffer + conn->buffer_pos,
                                 conn->buffer_size - conn->buffer_pos,
                                 0);

            if (bytes <= 0) {
                printf("Соединение закрыто клиентом\n");
                break;
            }

            conn->buffer_pos += bytes;

            // Обработка полученных данных
            int result = rdp_process_data(conn);
            if (result != RDP_SUCCESS) {
                printf("Ошибка обработки данных: %d\n", result);
                break;
            }
        }
    }

    printf("Поток обработки соединения завершен\n");
    conn->connected = false;
    return NULL;
}

int rdp_start_connection_thread(rdp_connection_t *conn) {
    pthread_mutex_lock(&thread_mutex);

    if (thread_count >= RDP_MAX_CONNECTIONS) {
        pthread_mutex_unlock(&thread_mutex);
        return RDP_ERROR_GENERAL;
    }

    connection_thread_t *thread_info = &connection_threads[thread_count];
    thread_info->connection = conn;
    thread_info->active = true;

    int result = pthread_create(&thread_info->thread, NULL,
                                connection_handler_thread, conn);

    if (result != 0) {
        thread_info->active = false;
        pthread_mutex_unlock(&thread_mutex);
        return RDP_ERROR_GENERAL;
    }

    thread_count++;
    pthread_mutex_unlock(&thread_mutex);
    return RDP_SUCCESS;
}

void rdp_cleanup_connection_threads() {
    pthread_mutex_lock(&thread_mutex);

    for (int i = 0; i < thread_count; i++) {
        connection_thread_t *thread_info = &connection_threads[i];

        if (thread_info->active && !thread_info->connection->connected) {
            pthread_join(thread_info->thread, NULL);
            thread_info->active = false;

            // Сдвиг массива
            for (int j = i; j < thread_count - 1; j++) {
                connection_threads[j] = connection_threads[j + 1];
            }

            thread_count--;
            i--; // Проверить тот же индекс снова
        }
    }

    pthread_mutex_unlock(&thread_mutex);
}




