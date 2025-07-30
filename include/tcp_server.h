#ifndef TCP_SERVER_H
#define TCP_SERVER_H

#include "rdp_types.h"

rdp_server_t *rdp_server_create(int port);
void rdp_server_destroy(rdp_server_t *server);
int rdp_server_start(rdp_server_t *server);
void rdp_server_main_loop(rdp_server_t *server);
void rdp_server_stop(rdp_server_t *server);

#endif
