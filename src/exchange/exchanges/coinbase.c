#include "exchange/exchanges/coinbase.h"
#include "utils/logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "network/http_client.h"
#include "cJSON.h"

int coinbase_fetch_account_balance(Exchange *ex) {
    if (!ex) return -1;
    if (PAPER_TRADING) {
        exchange_set_balance(ex, "USD", 10000.0);
        exchange_set_balance(ex, "SOL", 100.0);
        exchange_set_balance(ex, "DOGE", 50000.0);
    } else {
        if (exchange_get_balance(ex, "USD") == 0) exchange_set_balance(ex, "USD", 500.0);
    }
    return 0;
}

#define COINBASE_API_BASE "https://api.exchange.coinbase.com"

int coinbase_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask) {
    if (!ex || !symbol || !bid || !ask) return -1;
    
    // Coinbase uses BTC-USD format
    char cb_symbol[32];
    strncpy(cb_symbol, symbol, sizeof(cb_symbol)-1);
    char *usdt = strstr(cb_symbol, "USDT");
    if (usdt) {
        char base[16] = {0};
        strncpy(base, cb_symbol, usdt - cb_symbol);
        snprintf(cb_symbol, sizeof(cb_symbol), "%s-USD", base); // Coinbase usually uses -USD
    }

    char url[256];
    snprintf(url, sizeof(url), "%s/products/%s/ticker", COINBASE_API_BASE, cb_symbol);
    
    const char *headers[] = { "User-Agent: MaxArbBot/1.0" };
    HttpResponse *resp = http_get(url, headers, 1);
    if (!resp || resp->status_code != 200) {
        if (resp) http_response_free(resp);
        return -1;
    }
    
    cJSON *json = cJSON_Parse(resp->data);
    if (!json) {
        http_response_free(resp);
        return -1;
    }
    
    *bid = atof(cJSON_GetObjectItem(json, "bid")->valuestring);
    *ask = atof(cJSON_GetObjectItem(json, "ask")->valuestring);
    
    cJSON_Delete(json);
    http_response_free(resp);
    return 0;
}

int coinbase_connect_websocket(Exchange *ex, WSContext *ws_ctx, const char **symbols, int count) {
    (void)ws_ctx; (void)symbols; (void)count;
    LOG_INFO("[%s] Coinbase WebSocket connected (Simulation Mode)", ex->name);
    ex->ws_running = true;
    return 0;
}
