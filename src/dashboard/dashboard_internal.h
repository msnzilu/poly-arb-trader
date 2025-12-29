#ifndef DASHBOARD_INTERNAL_H
#define DASHBOARD_INTERNAL_H

#include "dashboard/dashboard.h"
#include <microhttpd.h>
#include "utils/logger.h"
#include "user/user_auth.h"
#include "user/user_manager.h"
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <stdio.h>

// Helper for safe JSON appending
#define APPEND_JSON(...) { \
    int written = snprintf(json + offset, max_size - offset, __VA_ARGS__); \
    if (written > 0) offset += (written < (max_size - offset)) ? written : (max_size - offset - 1); \
}

// Internal connection data
typedef struct {
    char user[64];
    char pass[64];
    char target[64];
    char key[128];
    char secret[128];
    struct MHD_PostProcessor *pp;
} ConnectionData;

// Auth & CORS utilities
UserAccount* is_authenticated(struct MHD_Connection *connection, UserManager *user_mgr);
void add_cors_headers(struct MHD_Connection *connection, struct MHD_Response *resp);
enum MHD_Result log_header_iterator(void *cls, enum MHD_ValueKind kind, const char *key, const char *value);
enum MHD_Result post_iterator(void *cls, enum MHD_ValueKind kind,
                            const char *key, const char *filename,
                            const char *content_type, const char *transfer_encoding,
                            const char *data, uint64_t off, size_t size);

// Handlers
enum MHD_Result handle_login(struct MHD_Connection *connection, ConnectionData *con_data, UserManager *user_mgr);
enum MHD_Result handle_logout(struct MHD_Connection *connection);
enum MHD_Result handle_register(struct MHD_Connection *connection, ConnectionData *con_data);
enum MHD_Result handle_status(struct MHD_Connection *connection, UserAccount *user);
enum MHD_Result handle_settings(struct MHD_Connection *connection, ConnectionData *con_data, UserAccount *user);
enum MHD_Result handle_toggle_demo(struct MHD_Connection *connection);
enum MHD_Result handle_admin_users(struct MHD_Connection *connection, UserAccount *auth_user);
enum MHD_Result handle_admin_delete_user(struct MHD_Connection *connection, ConnectionData *con_data, UserAccount *auth_user);

#endif // DASHBOARD_INTERNAL_H
