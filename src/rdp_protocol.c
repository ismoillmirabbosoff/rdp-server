#include "../include/rdp_types.h"
#include "../include/rdp_protocol.h"
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int rdp_handle_client_data(rdp_server_t *server, rdp_connection_t *conn);
// Обработчики конкретных типов пакетов

int rdp_handle_demand_active(rdp_connection_t *conn, uint8_t *data, size_t len) {
    printf("Обработка запроса активации сессии\n");

    // Отправка подтверждения активации
    uint8_t response_data[] = {0x01, 0x00, 0x00, 0x00}; // Простой ответ
    return rdp_send_packet(conn, RDP_PDU_TYPE_CONFIRM_ACTIVE,
                           response_data, sizeof(response_data));
}

int rdp_handle_confirm_active(rdp_connection_t *conn, uint8_t *data, size_t len) {
    printf("Подтверждение активации получено\n");
    return RDP_SUCCESS;
}

int rdp_handle_data_pdu(rdp_connection_t *conn, uint8_t *data, size_t len) {
    printf("Обработка пакета данных, размер: %zu\n", len);
    // Здесь будет обработка различных типов данных:
    // - события клавиатуры и мыши
    // - запросы на обновление экрана
    // - передача файлов и т.д.
    return RDP_SUCCESS;
}


int rdp_process_data(rdp_connection_t *conn) {
    uint8_t *data = conn->buffer;
    size_t data_len = conn->buffer_pos;

    // Проверка минимального размера пакета
    if (data_len < sizeof(rdp_pdu_header_t)) {
        return RDP_SUCCESS; // Ждем больше данных
    }

    rdp_pdu_header_t *header = (rdp_pdu_header_t *)data;

    // Преобразование из сетевого порядка байтов
    uint16_t packet_length = ntohs(header->length);
    uint16_t pdu_type = ntohs(header->pdu_type);
    uint16_t user_id = ntohs(header->user_id);

    printf("Получен пакет: длина=%d, тип=%d, пользователь=%d\n",
           packet_length, pdu_type, user_id);

    // Проверка корректности длины
    if (packet_length > data_len) {
        return RDP_SUCCESS; // Ждем остальные данные
    }

    if (packet_length < sizeof(rdp_pdu_header_t)) {
        printf("Некорректная длина пакета\n");
        return RDP_ERROR_PROTOCOL;
    }

    // Обработка пакета
    int result = rdp_parse_packet(conn, data, packet_length);

    // Удаление обработанных данных из буфера
    if (result == RDP_SUCCESS) {
        size_t remaining = data_len - packet_length;
        if (remaining > 0) {
            memmove(data, data + packet_length, remaining);
        }
        conn->buffer_pos = remaining;
    }

    return result;
}

int rdp_parse_packet(rdp_connection_t *conn, uint8_t *data, size_t len) {
    rdp_pdu_header_t *header = (rdp_pdu_header_t *)data;
    uint16_t pdu_type = ntohs(header->pdu_type);

    switch (pdu_type) {
        case RDP_PDU_TYPE_DEMAND_ACTIVE:
            printf("Обработка DEMAND_ACTIVE\n");
            return rdp_handle_demand_active(conn, data, len);
        case RDP_PDU_TYPE_CONFIRM_ACTIVE:
            printf("Обработка CONFIRM_ACTIVE\n");
            return rdp_handle_confirm_active(conn, data, len);
        case RDP_PDU_TYPE_DATA:
            printf("Обработка DATA\n");
            return rdp_handle_data_pdu(conn, data, len);
        default:
            printf("Неизвестный тип пакета: %d\n", pdu_type);
            return RDP_ERROR_PROTOCOL;
    }
}

int rdp_send_packet(rdp_connection_t *conn, uint16_t pdu_type,
                    const uint8_t *data, size_t data_len) {
    size_t total_len = sizeof(rdp_pdu_header_t) + data_len;
    uint8_t *packet = malloc(total_len);
    if (!packet) {
        return RDP_ERROR_MEMORY;
    }

    // Формирование заголовка
    rdp_pdu_header_t *header = (rdp_pdu_header_t *)packet;
    header->length = htons(total_len);
    header->pdu_type = htons(pdu_type);
    header->user_id = htons(1); // Фиксированный ID пользователя

    // Копирование данных
    if (data && data_len > 0) {
        memcpy(packet + sizeof(rdp_pdu_header_t), data, data_len);
    }

    // Отправка пакета
    ssize_t sent = send(conn->socket_fd, packet, total_len, 0);
    free(packet);

    if (sent != total_len) {
        printf("Ошибка отправки пакета: отправлено %ld из %zu байт\n", sent, total_len);
        return RDP_ERROR_NETWORK;
    }

    printf("Отправлен пакет: тип=%d, размер=%zu\n", pdu_type, total_len);
    return RDP_SUCCESS;
}



