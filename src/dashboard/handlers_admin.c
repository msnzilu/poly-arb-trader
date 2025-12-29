#include "dashboard_internal.h"

enum MHD_Result handle_admin_users(struct MHD_Connection *connection, UserAccount *auth_user) {
    if (!auth_user || !user_auth_is_admin(auth_user->id)) {
        struct MHD_Response *resp = MHD_create_response_from_buffer(23, "{\"error\":\"unauthorized\"}", MHD_RESPMEM_PERSISTENT);
        add_cors_headers(connection, resp);
        MHD_add_response_header(resp, "Content-Type", "application/json");
        enum MHD_Result ret = MHD_queue_response(connection, 403, resp);
        MHD_destroy_response(resp);
        return ret;
    }

    UserListEntry user_list[MAX_USERS];
    int count = user_auth_get_all_users(user_list, MAX_USERS);
    
    char json[4096];
    int offset = snprintf(json, sizeof(json), "{\"users\":[");
    for (int i = 0; i < count; i++) {
        offset += snprintf(json + offset, sizeof(json) - offset, 
            "{\"username\":\"%s\",\"is_admin\":%s,\"created_at\":\"%s\"}%s",
            user_list[i].username, 
            user_list[i].is_admin ? "true" : "false",
            user_list[i].created_at,
            (i == count - 1) ? "" : ",");
    }
    snprintf(json + offset, sizeof(json) - offset, "]}");

    struct MHD_Response *resp = MHD_create_response_from_buffer(strlen(json), json, MHD_RESPMEM_MUST_COPY);
    add_cors_headers(connection, resp);
    MHD_add_response_header(resp, "Content-Type", "application/json");
    enum MHD_Result ret = MHD_queue_response(connection, 200, resp);
    MHD_destroy_response(resp);
    return ret;
}

enum MHD_Result handle_admin_delete_user(struct MHD_Connection *connection, ConnectionData *con_data, UserAccount *auth_user) {
    if (!auth_user || !user_auth_is_admin(auth_user->id)) {
        struct MHD_Response *resp = MHD_create_response_from_buffer(23, "{\"error\":\"unauthorized\"}", MHD_RESPMEM_PERSISTENT);
        add_cors_headers(connection, resp);
        MHD_add_response_header(resp, "Content-Type", "application/json");
        enum MHD_Result ret = MHD_queue_response(connection, 403, resp);
        MHD_destroy_response(resp);
        return ret;
    }

    if (strlen(con_data->target) > 0 && strcmp(con_data->target, auth_user->id) != 0) {
        if (user_auth_delete_user(con_data->target)) {
            struct MHD_Response *resp = MHD_create_response_from_buffer(15, "{\"status\":\"ok\"}", MHD_RESPMEM_PERSISTENT);
            add_cors_headers(connection, resp);
            MHD_add_response_header(resp, "Content-Type", "application/json");
            enum MHD_Result ret = MHD_queue_response(connection, 200, resp);
            MHD_destroy_response(resp);
            return ret;
        }
    }

    struct MHD_Response *resp = MHD_create_response_from_buffer(25, "{\"error\":\"invalid_req\"}", MHD_RESPMEM_PERSISTENT);
    add_cors_headers(connection, resp);
    MHD_add_response_header(resp, "Content-Type", "application/json");
    enum MHD_Result ret = MHD_queue_response(connection, 400, resp);
    MHD_destroy_response(resp);
    return ret;
}
