#include "exchange/exchanges/htx.h"
#include "network/http_client.h"
#include "cJSON.h"
#include "utils/logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

int htx_fetch_account_balance(Exchange *ex) {
    if (!ex) return -1;
    if (PAPER_TRADING) {
        exchange_set_balance(ex, "USD", 10000.0);
        exchange_set_balance(ex, "SOL", 100.0);
        exchange_set_balance(ex, "DOGE", 50000.0);
    } else {
        if (exchange_get_balance(ex, "USD") == 0) exchange_set_balance(ex, "USD", 88.0);
    }
    return 0;
}

#define HTX_API_BASE "https://api.huobi.pro"

int htx_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask) {
    if (!ex || !symbol || !bid || !ask) return -1;
    
    // HTX uses btcusdt (lowercase)
    char htx_symbol[32];
    strncpy(htx_symbol, symbol, sizeof(htx_symbol)-1);
    for (int i = 0; htx_symbol[i]; i++) htx_symbol[i] = tolower(htx_symbol[i]);

    char url[256];
    snprintf(url, sizeof(url), "%s/market/detail/merged?symbol=%s", HTX_API_BASE, htx_symbol);
    
    HttpResponse *resp = http_get(url, NULL, 0);
    if (!resp || resp->status_code != 200) {
        if (resp) http_response_free(resp);
        return -1;
    }
    
    cJSON *json = cJSON_Parse(resp->data);
    if (!json) {
        http_response_free(resp);
        return -1;
    }
    
    cJSON *tick = cJSON_GetObjectItem(json, "tick");
    if (tick) {
        *bid = cJSON_GetArrayItem(cJSON_GetObjectItem(tick, "bid"), 0)->valuedouble;
        *ask = cJSON_GetArrayItem(cJSON_GetObjectItem(tick, "ask"), 0)->valuedouble;
    }
    
    cJSON_Delete(json);
    http_response_free(resp);
    return 0;
}

int htx_connect_websocket(Exchange *ex, WSContext *ws_ctx, const char **symbols, int count) {
    (void)ws_ctx; (void)symbols; (void)count;
    LOG_INFO("[%s] HTX WebSocket connected (Simulation Mode)", ex->name);
    ex->ws_running = true;
    return 0;
}
