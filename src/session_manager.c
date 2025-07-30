#include "../include/rdp_types.h"
#include "../include/session_manager.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>


session_manager_t *session_manager_create() {
    session_manager_t *manager = malloc(sizeof(session_manager_t));
    if (!manager) {
        return NULL;
    }
    memset(manager, 0, sizeof(session_manager_t));
    manager->next_session_id = 1;

    if (pthread_mutex_init(&manager->mutex, NULL) != 0) {
        free(manager);
        return NULL;
    }

    printf("Менеджер сессий создан\n");
    return manager;
}

void session_manager_destroy(session_manager_t *manager) {
    if (manager) {
        pthread_mutex_destroy(&manager->mutex);
        free(manager);
        printf("Менеджер сессий уничтожен\n");
    }
}

rdp_session_t *session_manager_create_session(session_manager_t *manager, rdp_connection_t *conn) {
    pthread_mutex_lock(&manager->mutex);

    if (manager->session_count >= MAX_SESSIONS) {
        pthread_mutex_unlock(&manager->mutex);
        printf("Достигнут лимит сессий\n");
        return NULL;
    }

    rdp_session_t *session = &manager->sessions[manager->session_count];
    memset(session, 0, sizeof(rdp_session_t));

    session->session_id = manager->next_session_id++;
    session->state = SESSION_STATE_CONNECTING;
    session->connection = conn;
    session->created_time = time(NULL);
    session->last_activity = time(NULL);
    session->screen_width = 1024;  // Значения по умолчанию
    session->screen_height = 768;
    session->color_depth = 24;

    manager->session_count++;
    pthread_mutex_unlock(&manager->mutex);

    printf("Создана новая сессия ID=%d\n", session->session_id);
    return session;
}

int session_manager_authenticate(rdp_session_t *session, const char *username, const char *password) {
    if (!session || !username || !password) {
        return RDP_ERROR_GENERAL;
    }

    printf("Аутентификация пользователя: %s\n", username);

    // Простая проверка учетных данных (в реальной системе нужна интеграция с PAM, LDAP или другой системой аутентификации)
    if (strcmp(username, "admin") == 0 && strcmp(password, "password") == 0) {
        strncpy(session->username, username, MAX_USERNAME_LEN - 1);
        session->state = SESSION_STATE_ACTIVE;
        session->last_activity = time(NULL);
        printf("Аутентификация успешна для пользователя %s\n", username);
        return RDP_SUCCESS;
    }

    printf("Аутентификация не удалась для пользователя %s\n", username);
    return RDP_ERROR_GENERAL;
}

void session_manager_remove_session(session_manager_t *manager, int session_id) {
    pthread_mutex_lock(&manager->mutex);

    for (int i = 0; i < manager->session_count; i++) {
        if (manager->sessions[i].session_id == session_id) {
            printf("Удаление сессии ID=%d\n", session_id);

            // Сдвиг массива
            for (int j = i; j < manager->session_count - 1; j++) {
                manager->sessions[j] = manager->sessions[j + 1];
            }

            manager->session_count--;
            break;
        }
    }

    pthread_mutex_unlock(&manager->mutex);
}

rdp_session_t *session_manager_find_session(session_manager_t *manager, int session_id) {
    pthread_mutex_lock(&manager->mutex);

    for (int i = 0; i < manager->session_count; i++) {
        if (manager->sessions[i].session_id == session_id) {
            pthread_mutex_unlock(&manager->mutex);
            return &manager->sessions[i];
        }
    }

    pthread_mutex_unlock(&manager->mutex);
    return NULL;
}

void session_manager_update_activity(rdp_session_t *session) {
    if (session) {
        session->last_activity = time(NULL);
    }
}

void session_manager_cleanup_inactive(session_manager_t *manager, int timeout_seconds) {
    time_t current_time = time(NULL);
    pthread_mutex_lock(&manager->mutex);

    for (int i = 0; i < manager->session_count; i++) {
        rdp_session_t *session = &manager->sessions[i];

        if (current_time - session->last_activity > timeout_seconds) {
            printf("Удаление неактивной сессии ID=%d\n", session->session_id);

            // Закрытие соединения
            if (session->connection && session->connection->connected) {
                session->connection->connected = false;
                close(session->connection->socket_fd);
            }

            // Сдвиг массива
            for (int j = i; j < manager->session_count - 1; j++) {
                manager->sessions[j] = manager->sessions[j + 1];
            }

            manager->session_count--;
            i--;  // Проверить тот же индекс снова
        }
    }

    pthread_mutex_unlock(&manager->mutex);
}
