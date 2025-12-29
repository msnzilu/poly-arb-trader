#include "exchange/exchanges/gateio.h"
#include "network/http_client.h"
#include "cJSON.h"
#include "utils/logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GATEIO_API_BASE "https://api.gateio.ws/api/v4"

int gateio_fetch_account_balance(Exchange *ex) {
    if (!ex) return -1;
    if (PAPER_TRADING) {
        exchange_set_balance(ex, "USD", 10000.0);
        exchange_set_balance(ex, "SOL", 100.0);
        exchange_set_balance(ex, "DOGE", 50000.0);
    } else {
        if (exchange_get_balance(ex, "USD") == 0) exchange_set_balance(ex, "USD", 100.0);
    }
    return 0;
}

int gateio_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask) {
    if (!ex || !symbol || !bid || !ask) return -1;
    
    // Gate.io uses BTC_USDT
    char gate_symbol[32];
    strncpy(gate_symbol, symbol, sizeof(gate_symbol)-1);
    char *usdt = strstr(gate_symbol, "USDT");
    if (usdt) {
        char base[16] = {0};
        strncpy(base, gate_symbol, usdt - gate_symbol);
        snprintf(gate_symbol, sizeof(gate_symbol), "%s_USDT", base);
    }

    char url[256];
    snprintf(url, sizeof(url), "%s/spot/tickers?currency_pair=%s", GATEIO_API_BASE, gate_symbol);
    
    HttpResponse *resp = http_get(url, NULL, 0);
    if (!resp || resp->status_code != 200) {
        if (resp) http_response_free(resp);
        return -1;
    }
    
    cJSON *json = cJSON_Parse(resp->data);
    if (!json || !cJSON_IsArray(json) || cJSON_GetArraySize(json) == 0) {
        if (json) cJSON_Delete(json);
        http_response_free(resp);
        return -1;
    }
    
    cJSON *item = cJSON_GetArrayItem(json, 0);
    *bid = atof(cJSON_GetObjectItem(item, "highest_bid")->valuestring);
    *ask = atof(cJSON_GetObjectItem(item, "lowest_ask")->valuestring);
    
    cJSON_Delete(json);
    http_response_free(resp);
    return 0;
}

int gateio_connect_websocket(Exchange *ex, WSContext *ws_ctx, const char **symbols, int count) {
    (void)ws_ctx; (void)symbols; (void)count;
    LOG_INFO("[%s] Gate.io WebSocket connected (Simulation Mode)", ex->name);
    ex->ws_running = true;
    return 0;
}
