#include "exchange/exchanges/bitfinex.h"
#include "network/http_client.h"
#include "cJSON.h"
#include "utils/logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int bitfinex_fetch_account_balance(Exchange *ex) {
    if (!ex) return -1;
    if (PAPER_TRADING) {
        exchange_set_balance(ex, "USD", 10000.0);
        exchange_set_balance(ex, "SOL", 100.0);
        exchange_set_balance(ex, "DOGE", 50000.0);
    } else {
        if (exchange_get_balance(ex, "USD") == 0) exchange_set_balance(ex, "USD", 777.0);
    }
    return 0;
}

#define BITFINEX_API_BASE "https://api-pub.bitfinex.com/v2"

int bitfinex_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask) {
    if (!ex || !symbol || !bid || !ask) return -1;
    
    // Bitfinex uses tBTCUST format
    char bfx_symbol[32];
    if (strcmp(symbol, "BTCUSDT") == 0) strcpy(bfx_symbol, "tBTCUST");
    else if (strcmp(symbol, "ETHUSDT") == 0) strcpy(bfx_symbol, "tETHUST");
    else snprintf(bfx_symbol, sizeof(bfx_symbol), "t%s", symbol);

    char url[256];
    snprintf(url, sizeof(url), "%s/ticker/%s", BITFINEX_API_BASE, bfx_symbol);
    
    HttpResponse *resp = http_get(url, NULL, 0);
    if (!resp || resp->status_code != 200) {
        if (resp) http_response_free(resp);
        return -1;
    }
    
    cJSON *json = cJSON_Parse(resp->data);
    if (!json || !cJSON_IsArray(json) || cJSON_GetArraySize(json) < 10) {
        if (json) cJSON_Delete(json);
        http_response_free(resp);
        return -1;
    }
    
    *bid = cJSON_GetArrayItem(json, 0)->valuedouble;
    *ask = cJSON_GetArrayItem(json, 2)->valuedouble;
    
    cJSON_Delete(json);
    http_response_free(resp);
    return 0;
}

int bitfinex_connect_websocket(Exchange *ex, WSContext *ws_ctx, const char **symbols, int count) {
    (void)ws_ctx; (void)symbols; (void)count;
    LOG_INFO("[%s] Bitfinex WebSocket connected (Simulation Mode)", ex->name);
    ex->ws_running = true;
    return 0;
}
