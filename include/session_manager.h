#ifndef SESSION_MANAGER_H
#define SESSION_MANAGER_H

#include <time.h>
#include <pthread.h>
#include "rdp_types.h"

#define MAX_SESSIONS       50
#define MAX_USERNAME_LEN   64
#define MAX_PASSWORD_LEN   64

typedef enum {
    SESSION_STATE_CONNECTING,
    SESSION_STATE_AUTHENTICATING,
    SESSION_STATE_ACTIVE,
    SESSION_STATE_DISCONNECTING
} session_state_t;

typedef struct {
    int session_id;
    char username[MAX_USERNAME_LEN];
    session_state_t state;
    rdp_connection_t *connection;
    time_t created_time;
    time_t last_activity;
    int screen_width;
    int screen_height;
    int color_depth;
} rdp_session_t;

typedef struct {
    rdp_session_t sessions[MAX_SESSIONS];
    int session_count;
    int next_session_id;
    pthread_mutex_t mutex;
} session_manager_t;

// Session manager functions
session_manager_t *session_manager_create();
void session_manager_destroy(session_manager_t *manager);

rdp_session_t *session_manager_create_session(session_manager_t *manager,
                                              rdp_connection_t *conn);

int session_manager_authenticate(rdp_session_t *session,
                                 const char *username,
                                 const char *password);

void session_manager_remove_session(session_manager_t *manager, int session_id);

rdp_session_t *session_manager_find_session(session_manager_t *manager,
                                            int session_id);

#endif // SESSION_MANAGER_H
