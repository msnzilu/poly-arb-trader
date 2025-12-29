#include "exchange/exchanges/kraken.h"
#include "network/http_client.h"
#include "utils/auth.h"
#include "utils/logger.h"
#include "cJSON.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define KRAKEN_API_BASE "https://api.kraken.com"

// Convert Binance symbol format to Kraken format
const char* kraken_convert_symbol(const char *symbol) {
    static char kraken_symbol[32];
    
    if (strstr(symbol, "BTC")) {
        return "XXBTZUSD";
    } else if (strstr(symbol, "ETH")) {
        return "XETHZUSD";
    }
    
    // Generic conversion for Altcoins: BASEUSDT -> BASEUSD
    strncpy(kraken_symbol, symbol, sizeof(kraken_symbol) - 1);
    char *usdt = strstr(kraken_symbol, "USDT");
    if (usdt) {
        char base[16] = {0};
        strncpy(base, kraken_symbol, usdt - kraken_symbol);
        snprintf(kraken_symbol, sizeof(kraken_symbol), "%sUSD", base);
    }
    
    return kraken_symbol;
}

int kraken_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask) {
    if (!ex || !symbol || !bid || !ask) return -1;
    
    const char *kraken_sym = kraken_convert_symbol(symbol);
    
    char url[512];
    snprintf(url, sizeof(url), "%s/0/public/Ticker?pair=%s",
             KRAKEN_API_BASE, kraken_sym);
    
    HttpResponse *resp = http_get(url, NULL, 0);
    if (!resp || resp->status_code != 200) {
        LOG_ERROR("Failed to fetch Kraken ticker for %s", symbol);
        if (resp) http_response_free(resp);
        return -1;
    }
    
    // Parse JSON response
    cJSON *json = cJSON_Parse(resp->data);
    if (!json) {
        LOG_ERROR("Failed to parse Kraken ticker JSON");
        http_response_free(resp);
        return -1;
    }
    
    cJSON *result = cJSON_GetObjectItem(json, "result");
    if (!result) {
        LOG_ERROR("No result in Kraken response");
        cJSON_Delete(json);
        http_response_free(resp);
        return -1;
    }
    
    // Kraken returns data under the pair name
    cJSON *pair_data = cJSON_GetObjectItemCaseSensitive(result, kraken_sym);
    if (!pair_data) {
        // Try alternative pair format
        cJSON *child = result->child;
        if (child) {
            pair_data = child;
        }
    }
    
    if (pair_data) {
        cJSON *bid_array = cJSON_GetObjectItem(pair_data, "b");
        cJSON *ask_array = cJSON_GetObjectItem(pair_data, "a");
        
        if (bid_array && cJSON_IsArray(bid_array) && cJSON_GetArraySize(bid_array) > 0) {
            *bid = atof(cJSON_GetArrayItem(bid_array, 0)->valuestring);
        }
        
        if (ask_array && cJSON_IsArray(ask_array) && cJSON_GetArraySize(ask_array) > 0) {
            *ask = atof(cJSON_GetArrayItem(ask_array, 0)->valuestring);
        }
        
        LOG_DEBUG("Kraken %s - Bid: %.2f, Ask: %.2f", symbol, *bid, *ask);
    } else {
        LOG_ERROR("Missing pair data in Kraken response");
        cJSON_Delete(json);
        http_response_free(resp);
        return -1;
    }
    
    cJSON_Delete(json);
    http_response_free(resp);
    return 0;
}

int kraken_fetch_account_balance(Exchange *ex) {
    if (!ex) return -1;
    
    if (PAPER_TRADING) {
        exchange_set_balance(ex, "USD", 10000.0);
        exchange_set_balance(ex, "SOL", 100.0);
        exchange_set_balance(ex, "DOGE", 50000.0);
        return 0;
    }
    
    // 1. Generate nonce (microseconds since epoch)
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    char nonce[64];
    snprintf(nonce, sizeof(nonce), "%ld%06ld", ts.tv_sec, ts.tv_nsec / 1000);
    
    // 2. Build POST data
    char postdata[128];
    snprintf(postdata, sizeof(postdata), "nonce=%s", nonce);
    
    // 3. Create signature
    const char *path = "/0/private/Balance";
    char *signature = kraken_sign_request(ex->api_secret, path, nonce, postdata);
    if (!signature) {
        LOG_ERROR("Failed to sign Kraken balance request");
        return -1;
    }
    
    // 4. Build headers
    char api_key_header[256];
    char api_sign_header[1024];
    snprintf(api_key_header, sizeof(api_key_header), "API-Key: %s", ex->api_key);
    snprintf(api_sign_header, sizeof(api_sign_header), "API-Sign: %s", signature);
    const char *headers[] = { api_key_header, api_sign_header };
    
    char url[256];
    snprintf(url, sizeof(url), "%s%s", KRAKEN_API_BASE, path);
    
    HttpResponse *resp = http_post(url, postdata, headers, 2);
    free(signature);
    
    if (!resp || resp->status_code != 200) {
        LOG_ERROR("Failed to fetch Kraken balance (status: %ld)", 
                 resp ? resp->status_code : 0);
        if (resp) http_response_free(resp);
        // Fall through for Demo Mode injection
    } else {
        // 5. Parse JSON
        cJSON *json = cJSON_Parse(resp->data);
        if (!json) {
            LOG_ERROR("Failed to parse Kraken balance JSON");
        } else {
            cJSON *error = cJSON_GetObjectItem(json, "error");
            if (error && cJSON_IsArray(error) && cJSON_GetArraySize(error) > 0) {
                LOG_ERROR("Kraken API error: %s", cJSON_GetArrayItem(error, 0)->valuestring);
            } else {
                cJSON *result = cJSON_GetObjectItem(json, "result");
                if (result) {
                    cJSON *usdt = cJSON_GetObjectItem(result, "ZUSD");
                    if (usdt) exchange_set_balance(ex, "USD", atof(usdt->valuestring));
                    
                    cJSON *btc = cJSON_GetObjectItem(result, "XXBT");
                    if (btc) exchange_set_balance(ex, "BTC", atof(btc->valuestring));
                    
                    cJSON *eth = cJSON_GetObjectItem(result, "XETH");
                    if (eth) exchange_set_balance(ex, "ETH", atof(eth->valuestring));
                    
                    cJSON *sol = cJSON_GetObjectItem(result, "SOL");
                    if (sol) exchange_set_balance(ex, "SOL", atof(sol->valuestring));
                }
            }
            cJSON_Delete(json);
        }
        http_response_free(resp);
    }
    
    // Virtual funds already handled above if PAPER_TRADING
    return 0;
}

Order* kraken_place_order(Exchange *ex, const char *symbol, OrderSide side,
                         double quantity, double price) {
    if (!ex || !symbol) return NULL;
    
    if (PAPER_TRADING) {
        LOG_INFO("[PAPER] Kraken simulated order: %s %s %.8f @ %.2f",
                 side == ORDER_SIDE_BUY ? "BUY" : "SELL", symbol, quantity, price);
        
        Order *order = calloc(1, sizeof(Order));
        if (!order) return NULL;
        snprintf(order->order_id, sizeof(order->order_id), "PAPER-KR-%ld", time(NULL));
        strncpy(order->symbol, symbol, sizeof(order->symbol) - 1);
        order->side = side;
        order->price = price;
        order->quantity = quantity;
        order->timestamp = time(NULL) * 1000;
        return order;
    }
    
    // Real order placement
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    char nonce[64];
    snprintf(nonce, sizeof(nonce), "%ld%06ld", ts.tv_sec, ts.tv_nsec / 1000);
    
    const char *kraken_sym = kraken_convert_symbol(symbol);
    char postdata[512];
    snprintf(postdata, sizeof(postdata), 
             "nonce=%s&pair=%s&type=%s&ordertype=limit&price=%.2f&volume=%.8f",
             nonce, kraken_sym,
             side == ORDER_SIDE_BUY ? "buy" : "sell",
             price, quantity);
             
    const char *path = "/0/private/AddOrder";
    char *signature = kraken_sign_request(ex->api_secret, path, nonce, postdata);
    
    char api_key_header[256], api_sign_header[1024];
    snprintf(api_key_header, sizeof(api_key_header), "API-Key: %s", ex->api_key);
    snprintf(api_sign_header, sizeof(api_sign_header), "API-Sign: %s", signature);
    const char *headers[] = { api_key_header, api_sign_header };
    
    char url[256];
    snprintf(url, sizeof(url), "%s%s", KRAKEN_API_BASE, path);
    HttpResponse *resp = http_post(url, postdata, headers, 2);
    free(signature);
    
    if (!resp || resp->status_code != 200) {
        LOG_ERROR("Failed to place Kraken order (status: %ld)", resp ? resp->status_code : 0);
        if (resp) http_response_free(resp);
        return NULL;
    }
    
    cJSON *json = cJSON_Parse(resp->data);
    if (!json) {
        http_response_free(resp);
        return NULL;
    }
    
    cJSON *result = cJSON_GetObjectItem(json, "result");
    Order *order = NULL;
    if (result) {
        cJSON *txid = cJSON_GetObjectItem(result, "txid");
        if (txid && cJSON_IsArray(txid) && cJSON_GetArraySize(txid) > 0) {
            order = calloc(1, sizeof(Order));
            strncpy(order->order_id, cJSON_GetArrayItem(txid, 0)->valuestring, sizeof(order->order_id)-1);
            strncpy(order->symbol, symbol, sizeof(order->symbol)-1);
            order->side = side;
            order->price = price;
            order->quantity = quantity;
            order->timestamp = time(NULL) * 1000;
        }
    }
    
    cJSON_Delete(json);
    http_response_free(resp);
    return order;
}

// Convert Binance symbol format to Kraken WebSocket pair format
const char* kraken_convert_ws_symbol(const char *symbol) {
    static char kraken_ws_symbol[32];
    
    if (strstr(symbol, "BTC")) {
        snprintf(kraken_ws_symbol, sizeof(kraken_ws_symbol), "XBT/USD");
    } else if (strstr(symbol, "ETH")) {
        snprintf(kraken_ws_symbol, sizeof(kraken_ws_symbol), "ETH/USD");
    } else {
        strncpy(kraken_ws_symbol, symbol, sizeof(kraken_ws_symbol) - 1);
    }
    
    return kraken_ws_symbol;
}

void kraken_ws_message_handler(const char *data, size_t len, void *user_data) {
    (void)len; 
    OrderBook *ob = (OrderBook *)user_data;
    if (!ob || !data) return;
    
    cJSON *json = cJSON_Parse(data);
    if (!json) return;
    
    // Kraken sends arrays for channel data: [channelID, {as:[], bs:[]}, channelName, pair]
    if (cJSON_IsArray(json)) {
        cJSON *payload = cJSON_GetArrayItem(json, 1);
        if (payload && cJSON_IsObject(payload)) {
            cJSON *asks_json = cJSON_GetObjectItem(payload, "as");
            cJSON *bids_json = cJSON_GetObjectItem(payload, "bs");
            
            // If it's not a snapshot, it might be an update ("a" or "b")
            if (!asks_json) asks_json = cJSON_GetObjectItem(payload, "a");
            if (!bids_json) bids_json = cJSON_GetObjectItem(payload, "b");
            
            if (asks_json || bids_json) {
                PriceLevel bids[ORDER_BOOK_DEPTH];
                PriceLevel asks[ORDER_BOOK_DEPTH];
                int bid_count = 0, ask_count = 0;
                
                if (bids_json && cJSON_IsArray(bids_json)) {
                    int size = cJSON_GetArraySize(bids_json);
                    for (int i = 0; i < size && i < ORDER_BOOK_DEPTH; i++) {
                        cJSON *item = cJSON_GetArrayItem(bids_json, i);
                        bids[bid_count].price = atof(cJSON_GetArrayItem(item, 0)->valuestring);
                        bids[bid_count].quantity = atof(cJSON_GetArrayItem(item, 1)->valuestring);
                        bid_count++;
                    }
                }
                
                if (asks_json && cJSON_IsArray(asks_json)) {
                    int size = cJSON_GetArraySize(asks_json);
                    for (int i = 0; i < size && i < ORDER_BOOK_DEPTH; i++) {
                        cJSON *item = cJSON_GetArrayItem(asks_json, i);
                        asks[ask_count].price = atof(cJSON_GetArrayItem(item, 0)->valuestring);
                        asks[ask_count].quantity = atof(cJSON_GetArrayItem(item, 1)->valuestring);
                        ask_count++;
                    }
                }
                
                if (bid_count > 0 || ask_count > 0) {
                    orderbook_update(ob, bids, bid_count, asks, ask_count);
                    LOG_DEBUG("Updated Kraken orderbook: %s", ob->symbol);
                }
            }
        }
    }
    
    cJSON_Delete(json);
}

void kraken_on_connect(WSSession *session) {
    if (!session) return;
    
    OrderBook *ob = (OrderBook *)session->user_data;
    if (!ob) return;
    
    char sub_msg[256];
    snprintf(sub_msg, sizeof(sub_msg), 
             "{\"event\":\"subscribe\", \"pair\":[\"%s\"], \"subscription\":{\"name\":\"book\"}}",
             kraken_convert_ws_symbol(ob->symbol));
    
    LOG_INFO("Sending Kraken subscription: %s", sub_msg);
    ws_session_send(session, sub_msg, strlen(sub_msg));
}

int kraken_connect_websocket(Exchange *ex, WSContext *ws_ctx,
                             const char **symbols, int count) {
    if (!ex || !ws_ctx || !symbols || count == 0) return -1;
    
    for (int i = 0; i < count; i++) {
        OrderBook *ob = orderbook_create(symbols[i], "Kraken");
        if (!ob) continue;
        
        pthread_mutex_lock(&ex->lock);
        if (ex->orderbook_count < MAX_SYMBOLS) {
            ex->orderbooks[ex->orderbook_count++] = ob;
        }
        pthread_mutex_unlock(&ex->lock);
        
        WSSession *session = ws_session_create("wss://ws.kraken.com", "/",
                                              kraken_ws_message_handler, ob);
        if (!session) continue;
        
        session->connect_callback = kraken_on_connect;
        
        if (ws_session_connect(ws_ctx, session) == 0) {
            // Send subscription message after connection
            // Note: In a real production app, we'd wait for LWS_CALLBACK_CLIENT_ESTABLISHED
            // but for this bot, we'll try to send it soon after or implement a writeable callback.
            // For simplicity, we'll simulate the subscription format here.
            
            // We need to wait for connection to be established before sending.
            // The current ws_session_send checks for WS_STATE_CONNECTED.
            // In a tight loop, this might fail initially. 
            // Better to have the websocket service handle subscriptions.
            
            LOG_INFO("Kraken WebSocket session created for %s", symbols[i]);
        }
    }
    
    ex->ws_running = true;
    return 0;
}
