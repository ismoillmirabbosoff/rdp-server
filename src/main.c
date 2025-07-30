#include "../include/rdp_types.h"
#include "../include/session_manager.h"
#include "../include/security.h"
#include "../include/tcp_server.h"
#include <stdbool.h>
#include <getopt.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static rdp_server_t *global_server = NULL;
static session_manager_t *global_session_manager = NULL;

void signal_handler(int sig) {
    printf("\nПолучен сигнал %d, завершение работы...\n", sig);
    if (global_server) {
        rdp_server_stop(global_server);
    }
    exit(0);
}

void print_usage(const char *program_name) {
    printf("Использование: %s [опции]\n", program_name);
    printf("Опции:\n");
    printf(" -p, --port PORT      Порт для прослушивания (по умолчанию: 3389)\n");
    printf(" -c, --cert FILE      Файл сертификата для TLS\n");
    printf(" -k, --key FILE       Файл приватного ключа для TLS\n");
    printf(" -d, --debug          Включить отладочный режим\n");
    printf(" -h, --help           Показать эту справку\n");
}

int main(int argc, char *argv[]) {
    int port = RDP_DEFAULT_PORT;
    char *cert_file = NULL;
    char *key_file = NULL;
    bool debug_mode = false;

    // Обработка аргументов командной строки
    static struct option long_options[] = {
        {"port", required_argument, 0, 'p'},
        {"cert", required_argument, 0, 'c'},
        {"key", required_argument, 0, 'k'},
        {"debug", no_argument, 0, 'd'},
        {"help", no_argument, 0, 'h'},
        {0, 0, 0, 0}
    };

    int option_index = 0;
    int c;
    while ((c = getopt_long(argc, argv, "p:c:k:dh", long_options, &option_index)) != -1) {
        switch (c) {
            case 'p':
                port = atoi(optarg);
                if (port <= 0 || port > 65535) {
                    printf("Некорректный порт: %s\n", optarg);
                    return 1;
                }
                break;
            case 'c':
                cert_file = strdup(optarg);
                break;
            case 'k':
                key_file = strdup(optarg);
                break;
            case 'd':
                debug_mode = true;
                break;
            case 'h':
                print_usage(argv[0]);
                return 0;
            case '?':
                print_usage(argv[0]);
                return 1;
        }
    }

    printf("=== RDP Server v1.0 ===\n");
    printf("Порт: %d\n", port);
    printf("Отладочный режим: %s\n", debug_mode ? "включен" : "выключен");

    // Установка обработчиков сигналов
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    // Инициализация безопасности
    rdp_security_init();

    // Создание сервера
    global_server = rdp_server_create(port);
    if (!global_server) {
        printf("Ошибка создания сервера\n");
        return 1;
    }

    // Создание менеджера сессий
    global_session_manager = session_manager_create();
    if (!global_session_manager) {
        printf("Ошибка создания менеджера сессий\n");
        rdp_server_destroy(global_server);
        return 1;
    }

    // Запуск сервера
    if (rdp_server_start(global_server) != RDP_SUCCESS) {
        printf("Ошибка запуска сервера\n");
        session_manager_destroy(global_session_manager);
        rdp_server_destroy(global_server);
        return 1;
    }

    printf("Сервер запущен. Нажмите Ctrl+C для остановки.\n");

    // Основной цикл сервера
    rdp_server_main_loop(global_server);

    // Очистка ресурсов
    session_manager_destroy(global_session_manager);
    rdp_server_destroy(global_server);

    if (cert_file) free(cert_file);
    if (key_file) free(key_file);

    printf("Сервер остановлен\n");
    return 0;
}
