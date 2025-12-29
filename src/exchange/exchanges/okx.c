#include "exchange/exchanges/okx.h"
#include "network/http_client.h"
#include "cJSON.h"
#include "utils/logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define OKX_API_BASE "https://www.okx.com"

int okx_fetch_account_balance(Exchange *ex) {
    if (!ex) return -1;
    if (PAPER_TRADING) {
        exchange_set_balance(ex, "USD", 10000.0);
        exchange_set_balance(ex, "SOL", 100.0);
        exchange_set_balance(ex, "DOGE", 50000.0);
    } else {
        if (exchange_get_balance(ex, "USD") == 0) exchange_set_balance(ex, "USD", 200.0);
    }
    return 0;
}

int okx_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask) {
    if (!ex || !symbol || !bid || !ask) return -1;
    
    // OKX uses BTC-USDT format
    char okx_symbol[32];
    strncpy(okx_symbol, symbol, sizeof(okx_symbol)-1);
    okx_symbol[sizeof(okx_symbol)-1] = '\0'; // Ensure null termination
    // Find USDT and insert dash
    char *usdt = strstr(okx_symbol, "USDT");
    if (usdt) {
        char base[16] = {0};
        int len = usdt - okx_symbol;
        strncpy(base, okx_symbol, len);
        base[len] = '\0'; // Ensure null termination
        snprintf(okx_symbol, sizeof(okx_symbol), "%s-USDT", base);
    }

    char url[256];
    snprintf(url, sizeof(url), "%s/api/v5/market/ticker?instId=%s", OKX_API_BASE, okx_symbol);
    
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
    
    cJSON *data = cJSON_GetObjectItem(json, "data");
    if (data && cJSON_IsArray(data) && cJSON_GetArraySize(data) > 0) {
        cJSON *item = cJSON_GetArrayItem(data, 0);
        cJSON *bid_px = cJSON_GetObjectItem(item, "bidPx");
        cJSON *ask_px = cJSON_GetObjectItem(item, "askPx");
        if (cJSON_IsString(bid_px) && cJSON_IsString(ask_px)) {
            *bid = atof(bid_px->valuestring);
            *ask = atof(ask_px->valuestring);
        } else {
            cJSON_Delete(json);
            http_response_free(resp);
            return -1;
        }
    } else {
        cJSON_Delete(json);
        http_response_free(resp);
        return -1;
    }
    
    cJSON_Delete(json);
    http_response_free(resp);
    return 0;
}

int okx_connect_websocket(Exchange *ex, WSContext *ws_ctx, const char **symbols, int count) {
    (void)ws_ctx; (void)symbols; (void)count;
    LOG_INFO("[%s] OKX WebSocket connected (Simulation Mode)", ex->name);
    ex->ws_running = true;
    return 0;
}
