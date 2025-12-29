#include "exchange/exchanges/binance.h"
#include "network/http_client.h"
#include "utils/auth.h"
#include "utils/logger.h"
#include "cJSON.h"
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h> 
#include <string.h>
#include <time.h>

#define BINANCE_API_BASE "https://api.binance.com"

static uint64_t get_current_timestamp_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return (uint64_t)ts.tv_sec * 1000 + (uint64_t)ts.tv_nsec / 1000000;
}

int binance_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask) {
    if (!ex || !symbol || !bid || !ask) return -1;
    
    char url[512];
    snprintf(url, sizeof(url), "%s/api/v3/ticker/bookTicker?symbol=%s",
             BINANCE_API_BASE, symbol);
    
    HttpResponse *resp = http_get(url, NULL, 0);
    if (!resp || resp->status_code != 200) {
        LOG_ERROR("Failed to fetch Binance ticker for %s", symbol);
        if (resp) http_response_free(resp);
        return -1;
    }
    
    // Parse JSON response
    cJSON *json = cJSON_Parse(resp->data);
    if (!json) {
        LOG_ERROR("Failed to parse Binance ticker JSON");
        http_response_free(resp);
        return -1;
    }
    
    cJSON *bid_price = cJSON_GetObjectItem(json, "bidPrice");
    cJSON *ask_price = cJSON_GetObjectItem(json, "askPrice");
    
    if (bid_price && ask_price) {
        *bid = atof(bid_price->valuestring);
        *ask = atof(ask_price->valuestring);
        
        LOG_DEBUG("Binance %s - Bid: %.2f, Ask: %.2f", symbol, *bid, *ask);
    } else {
        LOG_ERROR("Missing bid/ask in Binance response");
        cJSON_Delete(json);
        http_response_free(resp);
        return -1;
    }
    
    cJSON_Delete(json);
    http_response_free(resp);
    return 0;
}

int binance_fetch_account_balance(Exchange *ex) {
    if (!ex) return -1;
    
    if (PAPER_TRADING) {
        exchange_set_balance(ex, "USD", 10000.0);
        exchange_set_balance(ex, "SOL", 100.0);
        exchange_set_balance(ex, "DOGE", 50000.0);
        return 0;
    }
    
    // Build query string with timestamp
    char query[256];
    uint64_t timestamp = get_current_timestamp_ms();
    snprintf(query, sizeof(query), "timestamp=%lu", timestamp);
    
    // Sign the request
    char *signature = binance_sign_request(ex->api_secret, query);
    if (!signature) {
        LOG_ERROR("Failed to sign Binance request");
        return -1;
    }
    
    // Build full URL
    char url[512];
    snprintf(url, sizeof(url), "%s/api/v3/account?%s&signature=%s",
             BINANCE_API_BASE, query, signature);
    
    // Build headers
    char api_key_header[256];
    snprintf(api_key_header, sizeof(api_key_header), "X-MBX-APIKEY: %s", ex->api_key);
    const char *headers[] = { api_key_header };
    
    HttpResponse *resp = http_get(url, headers, 1);
    
    free(signature);
    
    if (!resp || resp->status_code != 200) {
        LOG_ERROR("Failed to fetch Binance account balance (status: %ld)", 
                 resp ? resp->status_code : 0);
        if (resp) http_response_free(resp);
        // Fall through for Demo Mode injection
    } else {
        // Parse JSON response
        cJSON *json = cJSON_Parse(resp->data);
        if (!json) {
            LOG_ERROR("Failed to parse Binance account JSON");
        } else {
            cJSON *balances = cJSON_GetObjectItem(json, "balances");
            if (balances && cJSON_IsArray(balances)) {
                int count = cJSON_GetArraySize(balances);
                
                for (int i = 0; i < count; i++) {
                    cJSON *balance = cJSON_GetArrayItem(balances, i);
                    cJSON *asset = cJSON_GetObjectItem(balance, "asset");
                    cJSON *free_amount = cJSON_GetObjectItem(balance, "free");
                    
                    if (asset && free_amount) {
                        const char *asset_name = asset->valuestring;
                        double amount = atof(free_amount->valuestring);
                        
                        pthread_mutex_lock(&ex->lock);
                            exchange_set_balance(ex, asset_name, amount);
                            LOG_INFO("Binance %s balance: %.8f", asset_name, amount);
                        pthread_mutex_unlock(&ex->lock);
                    }
                }
            }
            cJSON_Delete(json);
        }
        http_response_free(resp);
    }
    
    // Virtual funds already handled above if PAPER_TRADING
    return 0;
}

Order* binance_place_order(Exchange *ex, const char *symbol, OrderSide side,
                          double quantity, double price) {
    if (!ex || !symbol) return NULL;
    
    // Build query string
    char query[512];
    uint64_t timestamp = get_current_timestamp_ms();
    
    snprintf(query, sizeof(query), 
             "symbol=%s&side=%s&type=LIMIT&timeInForce=GTC&quantity=%.8f&price=%.2f&timestamp=%lu",
             symbol,
             side == ORDER_SIDE_BUY ? "BUY" : "SELL",
             quantity,
             price,
             timestamp);
    
    // Sign the request
    char *signature = binance_sign_request(ex->api_secret, query);
    if (!signature) {
        LOG_ERROR("Failed to sign Binance order");
        return NULL;
    }
    
    // Build full URL
    char url[1024];
    snprintf(url, sizeof(url), "%s/api/v3/order?%s&signature=%s",
             BINANCE_API_BASE, query, signature);
    
    // Build headers
    char api_key_header[256];
    snprintf(api_key_header, sizeof(api_key_header), "X-MBX-APIKEY: %s", ex->api_key);
    const char *headers[] = { 
        api_key_header,
        "Content-Type: application/x-www-form-urlencoded"
    };
    
    LOG_INFO("Placing Binance order: %s %s %.8f @ %.2f",
             side == ORDER_SIDE_BUY ? "BUY" : "SELL",
             symbol, quantity, price);
    
    HttpResponse *resp = http_post(url, "", headers, 2);
    
    free(signature);
    
    if (!resp || resp->status_code != 200) {
        LOG_ERROR("Failed to place Binance order (status: %ld)", 
                 resp ? resp->status_code : 0);
        if (resp) {
            LOG_ERROR("Response: %s", resp->data);
            http_response_free(resp);
        }
        return NULL;
    }
    
    // Parse response
    cJSON *json = cJSON_Parse(resp->data);
    if (!json) {
        LOG_ERROR("Failed to parse Binance order response");
        http_response_free(resp);
        return NULL;
    }
    
    Order *order = calloc(1, sizeof(Order));
    if (!order) {
        cJSON_Delete(json);
        http_response_free(resp);
        return NULL;
    }
    
    cJSON *order_id = cJSON_GetObjectItem(json, "orderId");
    if (order_id) {
        snprintf(order->order_id, sizeof(order->order_id), "%lld", 
                 (long long)order_id->valuedouble);
    }
    
    strncpy(order->symbol, symbol, sizeof(order->symbol) - 1);
    order->side = side;
    order->type = ORDER_TYPE_LIMIT;
    order->price = price;
    order->quantity = quantity;
    order->timestamp = timestamp;
    
    LOG_INFO("Binance order placed successfully: ID=%s", order->order_id);
    
    cJSON_Delete(json);
    http_response_free(resp);
    
    return order;
}

void binance_ws_message_handler(const char *data, size_t len, void *user_data) {
    (void)len; 
    OrderBook *ob = (OrderBook *)user_data;
    if (!ob || !data) return;
    
    cJSON *json = cJSON_Parse(data);
    if (!json) {
        LOG_ERROR("Failed to parse Binance WebSocket message");
        return;
    }
    
    // Binance depth update format
    cJSON *bids_json = cJSON_GetObjectItem(json, "b");
    cJSON *asks_json = cJSON_GetObjectItem(json, "a");
    
    if (bids_json && asks_json) {
        int bid_count = cJSON_GetArraySize(bids_json);
        int ask_count = cJSON_GetArraySize(asks_json);
        
        PriceLevel bids[ORDER_BOOK_DEPTH];
        PriceLevel asks[ORDER_BOOK_DEPTH];
        
        // Parse bids
        int actual_bid_count = bid_count < ORDER_BOOK_DEPTH ? bid_count : ORDER_BOOK_DEPTH;
        for (int i = 0; i < actual_bid_count; i++) {
            cJSON *bid = cJSON_GetArrayItem(bids_json, i);
            if (cJSON_IsArray(bid) && cJSON_GetArraySize(bid) >= 2) {
                bids[i].price = atof(cJSON_GetArrayItem(bid, 0)->valuestring);
                bids[i].quantity = atof(cJSON_GetArrayItem(bid, 1)->valuestring);
            }
        }
        
        // Parse asks
        int actual_ask_count = ask_count < ORDER_BOOK_DEPTH ? ask_count : ORDER_BOOK_DEPTH;
        for (int i = 0; i < actual_ask_count; i++) {
            cJSON *ask = cJSON_GetArrayItem(asks_json, i);
            if (cJSON_IsArray(ask) && cJSON_GetArraySize(ask) >= 2) {
                asks[i].price = atof(cJSON_GetArrayItem(ask, 0)->valuestring);
                asks[i].quantity = atof(cJSON_GetArrayItem(ask, 1)->valuestring);
            }
        }
        
        orderbook_update(ob, bids, actual_bid_count, asks, actual_ask_count);
        
        LOG_DEBUG("Updated Binance orderbook: %s (bids: %d, asks: %d)",
                 ob->symbol, actual_bid_count, actual_ask_count);
    }
    
    cJSON_Delete(json);
}

int binance_connect_websocket(Exchange *ex, WSContext *ws_ctx, 
                              const char **symbols, int count) {
    if (!ex || !ws_ctx || !symbols || count == 0) return -1;
    
    for (int i = 0; i < count; i++) {
        // Create order book for this symbol
        OrderBook *ob = orderbook_create(symbols[i], "Binance");
        if (!ob) {
            LOG_ERROR("Failed to create orderbook for %s", symbols[i]);
            continue;
        }
        
        // Add to exchange
        pthread_mutex_lock(&ex->lock);
        if (ex->orderbook_count < MAX_SYMBOLS) {
            ex->orderbooks[ex->orderbook_count++] = ob;
        }
        pthread_mutex_unlock(&ex->lock);
        
        // Convert symbol to lowercase for Binance WebSocket
        char lower_symbol[64];
        strncpy(lower_symbol, symbols[i], sizeof(lower_symbol) - 1);
        for (char *p = lower_symbol; *p; p++) *p = tolower(*p);
        
        // Build WebSocket path
        char path[256];
        snprintf(path, sizeof(path), "/ws/%s@depth20@100ms", lower_symbol);
        
        // Create WebSocket session
        WSSession *session = ws_session_create("wss://stream.binance.com:9443",
                                              path,
                                              binance_ws_message_handler,
                                              ob);
        if (!session) {
            LOG_ERROR("Failed to create WebSocket session for %s", symbols[i]);
            continue;
        }
        
        // Connect
        LOG_INFO("✓ Binance WebSocket session created for %s", symbols[i]);
        
        // Connect
        if (ws_session_connect(ws_ctx, session) != 0) {
            LOG_ERROR("Failed to connect WebSocket for %s", symbols[i]);
            ws_session_destroy(session);
            continue;
        }
        
        LOG_INFO("⚡ WebSocket connected to Binance stream: %s", path);
    }
    
    ex->ws_running = true;
    return 0;
}
