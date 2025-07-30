#ifndef RDP_PROTOCOL_H
#define RDP_PROTOCOL_H

#include "rdp_types.h"

// RDP paket turlari
#define RDP_PDU_TYPE_DEMAND_ACTIVE   1
#define RDP_PDU_TYPE_CONFIRM_ACTIVE  3
#define RDP_PDU_TYPE_DATA            7
#define RDP_PDU_TYPE_DEACTIVATE      6

// RDP paketining sarlavhasi
typedef struct __attribute__((packed)) {
    uint16_t length;
    uint16_t pdu_type;
    uint16_t user_id;
} rdp_pdu_header_t;

// Protokol funksiyalari
int rdp_process_data(rdp_connection_t *conn);
int rdp_send_packet(rdp_connection_t *conn, uint16_t pdu_type, const uint8_t *data, size_t data_len);
int rdp_parse_packet(rdp_connection_t *conn, uint8_t *data, size_t len);

#endif // RDP_PROTOCOL_H
