#include "dashboard_internal.h"
#include <pthread.h>

enum MHD_Result handle_status(struct MHD_Connection *connection, UserAccount *user) {
    const int max_size = 131072; // 128KB
    char *json = malloc(max_size);
    if (!json) return MHD_NO;
    int offset = 0;

    pthread_mutex_lock(&user->lock);
    APPEND_JSON("{\"id\":\"%s\", \"is_admin\":%s, \"paper_trading\":%s, \"status\":\"%s\", \"stats\":{\"scans\":%d, \"found\":%d, \"executed\":%d, \"profit\":%.2f}, \"exchanges\":[", 
            user->id, user_auth_is_admin(user->id) ? "true" : "false",
            PAPER_TRADING ? "true" : "false",
            user->status,
            user->total_scans, user->opportunities_found, user->opportunities_executed, user->total_profit);

    for (int i = 0; i < user->exchange_count; i++) {
        Exchange *ex = user->exchanges[i];
        if (!ex) continue;
        pthread_mutex_lock(&ex->lock);
        APPEND_JSON("{\"name\":\"%s\",\"initialized\":%s,\"balances\":{",
            ex->name, ex->initialized ? "true" : "false");
        
        for (int j = 0; j < ex->balance_count; j++) {
            APPEND_JSON("\"%s\":%.8f%s", 
                ex->balances[j].asset, ex->balances[j].amount,
                (j == ex->balance_count - 1) ? "" : ",");
        }
        
        APPEND_JSON("}}%s", (i == user->exchange_count - 1) ? "" : ",");
        pthread_mutex_unlock(&ex->lock);
    }
    
    APPEND_JSON("],\"opportunities\":[");
    
    if (user->engine) {
        pthread_mutex_lock(&user->engine->lock);
        for (int i = 0; i < user->engine->opportunity_count && i < 20; i++) {
            ArbitrageOpportunity *opp = &user->engine->opportunities[i];
            APPEND_JSON("{\"symbol\":\"%s\",\"buy\":\"%s\",\"sell\":\"%s\",\"buy_price\":%.2f,\"sell_price\":%.2f,\"profit_pct\":%.2f,\"est_profit\":%.2f}%s",
                opp->symbol, 
                (opp->buy_exchange) ? opp->buy_exchange->name : "N/A",
                (opp->sell_exchange) ? opp->sell_exchange->name : "N/A",
                opp->buy_price, opp->sell_price, opp->profit_percentage, opp->estimated_profit,
                (i == user->engine->opportunity_count - 1 || i == 19) ? "" : ",");
        }
        pthread_mutex_unlock(&user->engine->lock);
    }
    
    APPEND_JSON("],\"history\":[");
    int hist_to_show = user->history_count > 50 ? 50 : user->history_count;
    for (int i = 0; i < hist_to_show; i++) {
        // Show most recent first
        int idx = (user->history_count - 1 - i) % 50;
        if (idx < 0) break;
        TradeRecord *rec = &user->history[idx];
        APPEND_JSON("{\"id\":\"%s\",\"symbol\":\"%s\",\"buy_ex\":\"%s\",\"sell_ex\":\"%s\",\"buy_price\":%.2f,\"sell_price\":%.2f,\"quantity\":%.8f,\"profit\":%.2f,\"timestamp\":%lu,\"status\":\"%s\"}%s",
            rec->id, rec->symbol, rec->buy_ex, rec->sell_ex,
            rec->buy_price, rec->sell_price, rec->quantity, rec->realized_profit,
            rec->timestamp, rec->status,
            (i == hist_to_show - 1) ? "" : ",");
    }
    
    APPEND_JSON("]}");
    pthread_mutex_unlock(&user->lock);

    struct MHD_Response *response = MHD_create_response_from_buffer(strlen(json), (void*)json, MHD_RESPMEM_MUST_COPY);
    add_cors_headers(connection, response);
    MHD_add_response_header(response, "Content-Type", "application/json");
    enum MHD_Result ret = MHD_queue_response(connection, 200, response);
    MHD_destroy_response(response);
    free(json);
    return ret;
}

enum MHD_Result handle_settings(struct MHD_Connection *connection, ConnectionData *con_data, UserAccount *user) {
    if (strlen(con_data->target) > 0 && strlen(con_data->key) > 0 && strlen(con_data->secret) > 0) {
        bool found = false;
        pthread_mutex_lock(&user->lock);
        for (int i = 0; i < user->exchange_count; i++) {
            if (strcasecmp(user->exchanges[i]->name, con_data->target) == 0) {
                strncpy(user->exchanges[i]->api_key, con_data->key, sizeof(user->exchanges[i]->api_key)-1);
                strncpy(user->exchanges[i]->api_secret, con_data->secret, sizeof(user->exchanges[i]->api_secret)-1);
                user->exchanges[i]->initialized = true;
                
                user_auth_save_exchange_keys(user->id, user->exchanges[i]->name, con_data->key, con_data->secret);
                
                found = true;
                break;
            }
        }
        pthread_mutex_unlock(&user->lock);
        
        if (found) {
            struct MHD_Response *resp = MHD_create_response_from_buffer(15, "{\"status\":\"ok\"}", MHD_RESPMEM_PERSISTENT);
            add_cors_headers(connection, resp);
            MHD_add_response_header(resp, "Content-Type", "application/json");
            enum MHD_Result ret = MHD_queue_response(connection, 200, resp);
            MHD_destroy_response(resp);
            return ret;
        }
    }
    
    struct MHD_Response *resp = MHD_create_response_from_buffer(23, "{\"error\":\"invalid_ex\"}", MHD_RESPMEM_PERSISTENT);
    add_cors_headers(connection, resp);
    MHD_add_response_header(resp, "Content-Type", "application/json");
    enum MHD_Result ret = MHD_queue_response(connection, 400, resp);
    MHD_destroy_response(resp);
    return ret;
}

enum MHD_Result handle_toggle_demo(struct MHD_Connection *connection) {
    PAPER_TRADING = !PAPER_TRADING;
    
    char json[64];
    snprintf(json, sizeof(json), "{\"status\":\"ok\",\"paper_trading\":%s}", 
             PAPER_TRADING ? "true" : "false");
    
    struct MHD_Response *resp = MHD_create_response_from_buffer(strlen(json), (void*)json, MHD_RESPMEM_MUST_COPY);
    add_cors_headers(connection, resp);
    MHD_add_response_header(resp, "Content-Type", "application/json");
    enum MHD_Result ret = MHD_queue_response(connection, 200, resp);
    MHD_destroy_response(resp);
    
    LOG_INFO("SYSTEM: Demo Mode (Paper Trading) toggled to %s", PAPER_TRADING ? "ON" : "OFF");
    return ret;
}
