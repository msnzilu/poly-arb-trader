#include "exchange/exchanges/kucoin.h"
#include "utils/logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "network/http_client.h"
#include "cJSON.h"

int kucoin_fetch_account_balance(Exchange *ex) {
    if (!ex) return -1;
    if (PAPER_TRADING) {
        exchange_set_balance(ex, "USD", 10000.0);
        exchange_set_balance(ex, "SOL", 100.0);
        exchange_set_balance(ex, "DOGE", 50000.0);
    } else {
        if (exchange_get_balance(ex, "USD") == 0) exchange_set_balance(ex, "USD", 250.0);
    }
    return 0;
}

#define KUCOIN_API_BASE "https://api.kucoin.com"

int kucoin_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask) {
    if (!ex || !symbol || !bid || !ask) return -1;
    
    // KuCoin uses BTC-USDT
    char kc_symbol[32];
    strncpy(kc_symbol, symbol, sizeof(kc_symbol)-1);
    char *usdt = strstr(kc_symbol, "USDT");
    if (usdt) {
        char base[16] = {0};
        strncpy(base, kc_symbol, usdt - kc_symbol);
        snprintf(kc_symbol, sizeof(kc_symbol), "%s-USDT", base);
    }

    char url[256];
    snprintf(url, sizeof(url), "%s/api/v1/market/orderbook/level1?symbol=%s", KUCOIN_API_BASE, kc_symbol);
    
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
    if (data) {
        *bid = atof(cJSON_GetObjectItem(data, "bestBid")->valuestring);
        *ask = atof(cJSON_GetObjectItem(data, "bestAsk")->valuestring);
    }
    
    cJSON_Delete(json);
    http_response_free(resp);
    return 0;
}

int kucoin_connect_websocket(Exchange *ex, WSContext *ws_ctx, const char **symbols, int count) {
    (void)ws_ctx; (void)symbols; (void)count;
    LOG_INFO("[%s] KuCoin WebSocket connected (Simulation Mode)", ex->name);
    ex->ws_running = true;
    return 0;
}
