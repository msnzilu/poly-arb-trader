#include "dashboard_internal.h"

static enum MHD_Result request_handler(void *cls, struct MHD_Connection *connection,
                                     const char *url, const char *method,
                                     const char *version, const char *upload_data,
                                     size_t *upload_data_size, void **con_cls) {
    Dashboard *dash = (Dashboard *)cls;
    (void)version;

    LOG_DEBUG("Dashboard: %s %s", method, url);

    if (strcmp(method, "OPTIONS") == 0) {
        struct MHD_Response *resp = MHD_create_response_from_buffer(0, "", MHD_RESPMEM_PERSISTENT);
        add_cors_headers(connection, resp);
        enum MHD_Result ret = MHD_queue_response(connection, 204, resp);
        MHD_destroy_response(resp);
        return ret;
    }

    if (*con_cls == NULL) {
        ConnectionData *con_data = calloc(1, sizeof(ConnectionData));
        if (!con_data) return MHD_NO;
        
        if (strcmp(method, "POST") == 0) {
            con_data->pp = MHD_create_post_processor(connection, 1024, &post_iterator, con_data);
        }
        *con_cls = con_data;
        return MHD_YES;
    }

    ConnectionData *con_data = (ConnectionData *)*con_cls;

    if (*upload_data_size != 0) {
        if (con_data->pp) {
            MHD_post_process(con_data->pp, upload_data, *upload_data_size);
        }
        *upload_data_size = 0;
        return MHD_YES;
    }

    // 1. Auth & Registration (Public)
    if (strcmp(url, "/api/login") == 0 && strcmp(method, "POST") == 0) return handle_login(connection, con_data, dash->user_mgr);
    if (strcmp(url, "/api/logout") == 0) return handle_logout(connection);
    if (strcmp(url, "/api/register") == 0 && strcmp(method, "POST") == 0) return handle_register(connection, con_data);

    // Guard: Authentication required for remaining endpoints
    UserAccount *user = is_authenticated(connection, dash->user_mgr);
    if (!user) {
        LOG_DEBUG("Auth: Denying access to %s %s (No valid session)", method, url);
        struct MHD_Response *resp = MHD_create_response_from_buffer(18, "{\"error\":\"unauth\"}", MHD_RESPMEM_PERSISTENT);
        add_cors_headers(connection, resp);
        MHD_add_response_header(resp, "Content-Type", "application/json");
        enum MHD_Result ret = MHD_queue_response(connection, 401, resp);
        MHD_destroy_response(resp);
        return ret;
    }

    // 2. User API
    if (strcmp(url, "/api/status") == 0) return handle_status(connection, user);
    if (strcmp(url, "/api/settings") == 0 && strcmp(method, "POST") == 0) return handle_settings(connection, con_data, user);
    if (strcmp(url, "/api/toggle_demo") == 0 && strcmp(method, "POST") == 0) return handle_toggle_demo(connection);

    // 3. Admin API
    if (strcmp(url, "/api/admin/users") == 0 && strcmp(method, "GET") == 0) return handle_admin_users(connection, user);
    if (strcmp(url, "/api/admin/delete_user") == 0 && strcmp(method, "POST") == 0) return handle_admin_delete_user(connection, con_data, user);

    // Default 404
    struct MHD_Response *resp = MHD_create_response_from_buffer(20, "{\"error\":\"not_found\"}", MHD_RESPMEM_PERSISTENT);
    add_cors_headers(connection, resp);
    MHD_add_response_header(resp, "Content-Type", "application/json");
    enum MHD_Result ret = MHD_queue_response(connection, 404, resp);
    MHD_destroy_response(resp);
    return ret;
}

static void request_completed(void *cls, struct MHD_Connection *connection,
                            void **con_cls, enum MHD_RequestTerminationCode toe) {
    (void)cls; (void)connection; (void)toe;
    ConnectionData *con_data = (ConnectionData *)*con_cls;
    if (!con_data) return;
    if (con_data->pp) MHD_destroy_post_processor(con_data->pp);
    free(con_data);
    *con_cls = NULL;
}

Dashboard* dashboard_create(UserManager *user_mgr) {
    Dashboard *dash = calloc(1, sizeof(Dashboard));
    if (!dash) return NULL;
    dash->user_mgr = user_mgr;
    pthread_mutex_init(&dash->lock, NULL);
    return dash;
}

void dashboard_destroy(Dashboard *dash) {
    if (!dash) return;
    if (dash->daemon) MHD_stop_daemon(dash->daemon);
    pthread_mutex_destroy(&dash->lock);
    free(dash);
}

int dashboard_start(Dashboard *dash, int port) {
    if (!dash) return -1;
    dash->daemon = MHD_start_daemon(MHD_USE_THREAD_PER_CONNECTION | MHD_USE_INTERNAL_POLLING_THREAD, port, NULL, NULL, 
                                   &request_handler, dash,
                                   MHD_OPTION_NOTIFY_COMPLETED, &request_completed, NULL,
                                   MHD_OPTION_END);
    if (!dash->daemon) return -1;
    dash->running = true;
    LOG_INFO("✓ Headless API started on port %d", port);
    return 0;
}

void dashboard_stop(Dashboard *dash) {
    if (!dash) return;
    dash->running = false;
    if (dash->daemon) { MHD_stop_daemon(dash->daemon); dash->daemon = NULL; }
}

void dashboard_update_stats(Dashboard *dash, UserAccount *user, int scans, int found, int executed, double profit) {
    (void)dash; if (!user) return;
    pthread_mutex_lock(&user->lock);
    user->total_scans = scans;
    user->opportunities_found = found;
    user->opportunities_executed = executed;
    user->total_profit = profit;
    pthread_mutex_unlock(&user->lock);
}
