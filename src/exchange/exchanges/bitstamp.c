#include "exchange/exchanges/bitstamp.h"
#include "network/http_client.h"
#include "cJSON.h"
#include "utils/logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

int bitstamp_fetch_account_balance(Exchange *ex) {
    if (!ex) return -1;
    if (PAPER_TRADING) {
        exchange_set_balance(ex, "USD", 10000.0);
        exchange_set_balance(ex, "SOL", 100.0);
        exchange_set_balance(ex, "DOGE", 50000.0);
    } else {
        if (exchange_get_balance(ex, "USD") == 0) exchange_set_balance(ex, "USD", 420.0);
    }
    return 0;
}

#define BITSTAMP_API_BASE "https://www.bitstamp.net/api/v2"

int bitstamp_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask) {
    if (!ex || !symbol || !bid || !ask) return -1;
    
    // Bitstamp uses btcusdt (lowercase, no separator)
    char bs_symbol[32];
    strncpy(bs_symbol, symbol, sizeof(bs_symbol)-1);
    for (int i = 0; bs_symbol[i]; i++) bs_symbol[i] = tolower(bs_symbol[i]);

    char url[256];
    snprintf(url, sizeof(url), "%s/ticker/%s/", BITSTAMP_API_BASE, bs_symbol);
    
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
    
    *bid = atof(cJSON_GetObjectItem(json, "bid")->valuestring);
    *ask = atof(cJSON_GetObjectItem(json, "ask")->valuestring);
    
    cJSON_Delete(json);
    http_response_free(resp);
    return 0;
}

int bitstamp_connect_websocket(Exchange *ex, WSContext *ws_ctx, const char **symbols, int count) {
    (void)ws_ctx; (void)symbols; (void)count;
    LOG_INFO("[%s] Bitstamp WebSocket connected (Simulation Mode)", ex->name);
    ex->ws_running = true;
    return 0;
}
