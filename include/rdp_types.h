#ifndef RDP_TYPES_H
#define RDP_TYPES_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>       // size_t uchun
#include <sys/socket.h>
#include <netinet/in.h>   // struct sockaddr_in uchun

#define RDP_DEFAULT_PORT 3389
#define RDP_MAX_CONNECTIONS 100
#define RDP_BUFFER_SIZE 65536

typedef enum {
    RDP_SUCCESS = 0,
    RDP_ERROR_GENERAL = -1,
    RDP_ERROR_MEMORY = -2,
    RDP_ERROR_NETWORK = -3,
    RDP_ERROR_PROTOCOL = -4
} rdp_result_t;

typedef struct {
    int socket_fd;
    struct sockaddr_in client_addr;
    bool connected;
    uint8_t *buffer;
    size_t buffer_size;
    size_t buffer_pos;
} rdp_connection_t;

typedef struct {
    int server_fd;
    int port;
    bool running;
    rdp_connection_t *connections[RDP_MAX_CONNECTIONS];
    int connection_count;
} rdp_server_t;

#endif // RDP_TYPES_H
