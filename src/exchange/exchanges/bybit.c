#include "exchange/exchanges/bybit.h"
#include "network/http_client.h"
#include "cJSON.h"
#include "utils/logger.h"
#include <stdio.h>
#include <stdlib.h>

#define BYBIT_API_BASE "https://api.bybit.com"

int bybit_fetch_account_balance(Exchange *ex) {
    if (!ex) return -1;
    if (PAPER_TRADING) {
        exchange_set_balance(ex, "USD", 10000.0);
        exchange_set_balance(ex, "SOL", 100.0);
        exchange_set_balance(ex, "DOGE", 50000.0);
    } else {
        if (exchange_get_balance(ex, "USD") == 0) exchange_set_balance(ex, "USD", 300.0);
    }
    return 0;
}

int bybit_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask) {
    if (!ex || !symbol || !bid || !ask) return -1;
    
    char url[256];
    snprintf(url, sizeof(url), "%s/v5/market/tickers?category=spot&symbol=%s", BYBIT_API_BASE, symbol);
    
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
    
    cJSON *result = cJSON_GetObjectItem(json, "result");
    if (result) {
        cJSON *list = cJSON_GetObjectItem(result, "list");
        if (list && cJSON_GetArraySize(list) > 0) {
            cJSON *item = cJSON_GetArrayItem(list, 0);
            *bid = atof(cJSON_GetObjectItem(item, "bid1Price")->valuestring);
            *ask = atof(cJSON_GetObjectItem(item, "ask1Price")->valuestring);
        }
    }
    
    cJSON_Delete(json);
    http_response_free(resp);
    return 0;
}

int bybit_connect_websocket(Exchange *ex, WSContext *ws_ctx, const char **symbols, int count) {
    (void)ws_ctx; (void)symbols; (void)count;
    LOG_INFO("[%s] Bybit WebSocket connected (Simulation Mode)", ex->name);
    ex->ws_running = true;
    return 0;
}
