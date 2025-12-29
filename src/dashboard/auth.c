#include "dashboard_internal.h"

UserAccount* is_authenticated(struct MHD_Connection *connection, UserManager *user_mgr) {
    const char *cookie = MHD_lookup_connection_value(connection, MHD_COOKIE_KIND, "auth_session");
    char fallback_user[64];
    memset(fallback_user, 0, sizeof(fallback_user));
    
    const char *token = cookie;

    if (!token) {
        const char *raw_cookie = MHD_lookup_connection_value(connection, MHD_HEADER_KIND, "Cookie");
        if (raw_cookie) {
            char *found = strstr(raw_cookie, "auth_session=");
            if (!found) found = strstr(raw_cookie, "Auth_Session=");
            if (found) {
                if (sscanf(found + 13, "%63[^; ]", fallback_user) == 1) {
                    token = fallback_user;
                }
            }
        }
    }

    if (token && strlen(token) > 0) {
        UserAccount *u = user_manager_get_user(user_mgr, token);
        if (u) return u;
        
        if (user_auth_exists(token)) {
            return user_manager_add_user(user_mgr, token);
        }
    }
    return NULL;
}

void add_cors_headers(struct MHD_Connection *connection, struct MHD_Response *resp) {
    const char *origin = MHD_lookup_connection_value(connection, MHD_HEADER_KIND, "Origin");
    if (origin) {
        MHD_add_response_header(resp, "Access-Control-Allow-Origin", origin);
    } else {
        MHD_add_response_header(resp, "Access-Control-Allow-Origin", "http://localhost:3000");
    }
    MHD_add_response_header(resp, "Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    MHD_add_response_header(resp, "Access-Control-Allow-Headers", "Content-Type, Authorization, Cookie");
    MHD_add_response_header(resp, "Access-Control-Allow-Credentials", "true");
    MHD_add_response_header(resp, "Access-Control-Max-Age", "86400");
}

enum MHD_Result log_header_iterator(void *cls, enum MHD_ValueKind kind, const char *key, const char *value) {
    (void)cls; (void)kind;
    LOG_DEBUG("  [Header] %s: %s", key, value);
    return MHD_YES;
}

enum MHD_Result post_iterator(void *cls, enum MHD_ValueKind kind,
                            const char *key, const char *filename,
                            const char *content_type, const char *transfer_encoding,
                            const char *data, uint64_t off, size_t size) {
    (void)kind; (void)filename; (void)content_type; (void)transfer_encoding; (void)off; (void)size;
    ConnectionData *con_data = (ConnectionData *)cls;
    
    if (strcmp(key, "user") == 0) strncpy(con_data->user, data, sizeof(con_data->user)-1);
    else if (strcmp(key, "pass") == 0) strncpy(con_data->pass, data, sizeof(con_data->pass)-1);
    else if (strcmp(key, "target") == 0) strncpy(con_data->target, data, sizeof(con_data->target)-1);
    else if (strcmp(key, "key") == 0) strncpy(con_data->key, data, sizeof(con_data->key)-1);
    else if (strcmp(key, "secret") == 0) strncpy(con_data->secret, data, sizeof(con_data->secret)-1);
    
    return MHD_YES;
}
