#include "dashboard_internal.h"

enum MHD_Result handle_login(struct MHD_Connection *connection, ConnectionData *con_data, UserManager *user_mgr) {
    if (strlen(con_data->user) > 0 && strlen(con_data->pass) > 0 && 
        user_auth_verify(con_data->user, con_data->pass)) {
        
        user_manager_add_user(user_mgr, con_data->user);
        
        struct MHD_Response *resp = MHD_create_response_from_buffer(15, "{\"status\":\"ok\"}", MHD_RESPMEM_PERSISTENT);
        char cookie_hdr[256];
        snprintf(cookie_hdr, sizeof(cookie_hdr), "auth_session=%s; HttpOnly; Path=/; Max-Age=86400; SameSite=Lax", con_data->user);
        add_cors_headers(connection, resp);
        MHD_add_response_header(resp, "Set-Cookie", cookie_hdr);
        MHD_add_response_header(resp, "Content-Type", "application/json");
        enum MHD_Result ret = MHD_queue_response(connection, 200, resp);
        MHD_destroy_response(resp);
        return ret;
    }
    
    struct MHD_Response *resp = MHD_create_response_from_buffer(23, "{\"error\":\"auth_failed\"}", MHD_RESPMEM_PERSISTENT);
    add_cors_headers(connection, resp);
    MHD_add_response_header(resp, "Content-Type", "application/json");
    enum MHD_Result ret = MHD_queue_response(connection, 401, resp);
    MHD_destroy_response(resp);
    return ret;
}

enum MHD_Result handle_logout(struct MHD_Connection *connection) {
    struct MHD_Response *resp = MHD_create_response_from_buffer(15, "{\"status\":\"ok\"}", MHD_RESPMEM_PERSISTENT);
    add_cors_headers(connection, resp);
    MHD_add_response_header(resp, "Set-Cookie", "auth_session=; Path=/; Max-Age=0; HttpOnly");
    MHD_add_response_header(resp, "Content-Type", "application/json");
    enum MHD_Result ret = MHD_queue_response(connection, 200, resp);
    MHD_destroy_response(resp);
    return ret;
}

enum MHD_Result handle_register(struct MHD_Connection *connection, ConnectionData *con_data) {
    if (strlen(con_data->user) > 0 && strlen(con_data->pass) > 0) {
        if (user_auth_exists(con_data->user)) {
            struct MHD_Response *resp = MHD_create_response_from_buffer(25, "{\"error\":\"user_exists\"}", MHD_RESPMEM_PERSISTENT);
            add_cors_headers(connection, resp);
            MHD_add_response_header(resp, "Content-Type", "application/json");
            enum MHD_Result ret = MHD_queue_response(connection, 409, resp);
            MHD_destroy_response(resp);
            return ret;
        }
        
        if (user_auth_register(con_data->user, con_data->pass, false)) {
            struct MHD_Response *resp = MHD_create_response_from_buffer(15, "{\"status\":\"ok\"}", MHD_RESPMEM_PERSISTENT);
            add_cors_headers(connection, resp);
            MHD_add_response_header(resp, "Content-Type", "application/json");
            enum MHD_Result ret = MHD_queue_response(connection, 201, resp);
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
