#include "exchange/exchange.h"
#include "exchange/exchanges/binance.h"
#include "exchange/exchanges/kraken.h"
#include "exchange/exchanges/coinbase.h"
#include "exchange/exchanges/kucoin.h"
#include "exchange/exchanges/bybit.h"
#include "exchange/exchanges/okx.h"
#include "exchange/exchanges/gateio.h"
#include "exchange/exchanges/htx.h"
#include "exchange/exchanges/bitstamp.h"
#include "exchange/exchanges/bitfinex.h"
#include "utils/logger.h"
#include <stdlib.h>
#include <string.h>

Exchange* exchange_create(ExchangeType type, const char *api_key, const char *api_secret) {
    Exchange *ex = calloc(1, sizeof(Exchange));
    if (!ex) return NULL;
    
    ex->type = type;
    strncpy(ex->api_key, api_key, sizeof(ex->api_key) - 1);
    strncpy(ex->api_secret, api_secret, sizeof(ex->api_secret) - 1);
    
    switch(type) {
        case EXCHANGE_BINANCE: strncpy(ex->name, "Binance", sizeof(ex->name) - 1); break;
        case EXCHANGE_KRAKEN: strncpy(ex->name, "Kraken", sizeof(ex->name) - 1); break;
        case EXCHANGE_COINBASE: strncpy(ex->name, "Coinbase", sizeof(ex->name) - 1); break;
        case EXCHANGE_KUCOIN: strncpy(ex->name, "KuCoin", sizeof(ex->name) - 1); break;
        case EXCHANGE_BYBIT: strncpy(ex->name, "Bybit", sizeof(ex->name) - 1); break;
        case EXCHANGE_OKX: strncpy(ex->name, "OKX", sizeof(ex->name) - 1); break;
        case EXCHANGE_GATEIO: strncpy(ex->name, "Gate.io", sizeof(ex->name) - 1); break;
        case EXCHANGE_HTX: strncpy(ex->name, "HTX", sizeof(ex->name) - 1); break;
        case EXCHANGE_BITSTAMP: strncpy(ex->name, "Bitstamp", sizeof(ex->name) - 1); break;
        case EXCHANGE_BITFINEX: strncpy(ex->name, "Bitfinex", sizeof(ex->name) - 1); break;
        default: strncpy(ex->name, "Unknown", sizeof(ex->name) - 1); break;
    }
    
    pthread_mutex_init(&ex->lock, NULL);
    ex->ws_running = false;
    ex->orderbook_count = 0;
    
    LOG_INFO("Created exchange: %s", ex->name);
    return ex;
}

void exchange_destroy(Exchange *ex) {
    if (!ex) return;
    pthread_mutex_lock(&ex->lock);
    for (int i = 0; i < ex->orderbook_count; i++) {
        if (ex->orderbooks[i]) orderbook_destroy(ex->orderbooks[i]);
    }
    pthread_mutex_unlock(&ex->lock);
    pthread_mutex_destroy(&ex->lock);
    free(ex);
}

void exchange_update_keys(Exchange *ex, const char *api_key, const char *api_secret) {
    if (!ex) return;
    pthread_mutex_lock(&ex->lock);
    strncpy(ex->api_key, api_key, sizeof(ex->api_key) - 1);
    strncpy(ex->api_secret, api_secret, sizeof(ex->api_secret) - 1);
    ex->initialized = true;
    pthread_mutex_unlock(&ex->lock);
    LOG_INFO("Updated API keys for %s", ex->name);
}

int exchange_connect_websocket(Exchange *ex, const char **symbols, int symbol_count) {
    (void)ex; (void)symbols; (void)symbol_count;
    // Note: main.c handles direct calls to specific connect types for now
    return 0;
}

int exchange_disconnect_websocket(Exchange *ex) {
    if (!ex) return -1;
    ex->ws_running = false;
    return 0;
}

OrderBook* exchange_get_orderbook(Exchange *ex, const char *symbol) {
    if (!ex || !symbol) return NULL;
    pthread_mutex_lock(&ex->lock);
    for (int i = 0; i < ex->orderbook_count; i++) {
        if (ex->orderbooks[i] && strcmp(ex->orderbooks[i]->symbol, symbol) == 0) {
            pthread_mutex_unlock(&ex->lock);
            return ex->orderbooks[i];
        }
    }
    pthread_mutex_unlock(&ex->lock);
    return NULL;
}

Order* exchange_create_order(Exchange *ex, const char *symbol, OrderSide side,
                            OrderType type, double quantity, double price) {
    (void)type;
    if (!ex || !symbol) return NULL;
    switch(ex->type) {
        case EXCHANGE_BINANCE: return binance_place_order(ex, symbol, side, quantity, price);
        case EXCHANGE_KRAKEN: return kraken_place_order(ex, symbol, side, quantity, price);
        default: 
            // Simulation for others
            LOG_INFO("[SIM] %s order: %s %.2f @ %.2f", ex->name, side == ORDER_SIDE_BUY ? "BUY" : "SELL", quantity, price);
            Order *o = calloc(1, sizeof(Order));
            snprintf(o->order_id, sizeof(o->order_id), "SIM-%s-%ld", ex->name, time(NULL));
            return o;
    }
}

double exchange_get_balance(Exchange *ex, const char *currency) {
    if (!ex || !currency) return 0.0;
    double balance = 0.0;
    pthread_mutex_lock(&ex->lock);
    for (int i = 0; i < ex->balance_count; i++) {
        if (strcasecmp(ex->balances[i].asset, currency) == 0) {
            balance = ex->balances[i].amount;
            break;
        }
    }
    pthread_mutex_unlock(&ex->lock);
    return balance;
}

int exchange_fetch_balances(Exchange *ex) {
    if (!ex) return -1;
    switch(ex->type) {
        case EXCHANGE_BINANCE: return binance_fetch_account_balance(ex);
        case EXCHANGE_KRAKEN: return kraken_fetch_account_balance(ex);
        case EXCHANGE_COINBASE: return coinbase_fetch_account_balance(ex);
        case EXCHANGE_KUCOIN: return kucoin_fetch_account_balance(ex);
        case EXCHANGE_BYBIT: return bybit_fetch_account_balance(ex);
        case EXCHANGE_OKX: return okx_fetch_account_balance(ex);
        case EXCHANGE_GATEIO: return gateio_fetch_account_balance(ex);
        case EXCHANGE_HTX: return htx_fetch_account_balance(ex);
        case EXCHANGE_BITSTAMP: return bitstamp_fetch_account_balance(ex);
        case EXCHANGE_BITFINEX: return bitfinex_fetch_account_balance(ex);
        default: return -1;
    }
}

int exchange_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask) {
    if (!ex || !symbol || !bid || !ask) return -1;
    switch(ex->type) {
        case EXCHANGE_BINANCE: return binance_fetch_ticker(ex, symbol, bid, ask);
        case EXCHANGE_KRAKEN: return kraken_fetch_ticker(ex, symbol, bid, ask);
        case EXCHANGE_COINBASE: return coinbase_fetch_ticker(ex, symbol, bid, ask);
        case EXCHANGE_KUCOIN: return kucoin_fetch_ticker(ex, symbol, bid, ask);
        case EXCHANGE_BYBIT: return bybit_fetch_ticker(ex, symbol, bid, ask);
        case EXCHANGE_OKX: return okx_fetch_ticker(ex, symbol, bid, ask);
        case EXCHANGE_GATEIO: return gateio_fetch_ticker(ex, symbol, bid, ask);
        case EXCHANGE_HTX: return htx_fetch_ticker(ex, symbol, bid, ask);
        case EXCHANGE_BITSTAMP: return bitstamp_fetch_ticker(ex, symbol, bid, ask);
        case EXCHANGE_BITFINEX: return bitfinex_fetch_ticker(ex, symbol, bid, ask);
        default: return -1;
    }
}

void exchange_set_balance(Exchange *ex, const char *asset, double amount) {
    if (!ex || !asset) return;
    pthread_mutex_lock(&ex->lock);
    for (int i = 0; i < ex->balance_count; i++) {
        if (strcasecmp(ex->balances[i].asset, asset) == 0) {
            ex->balances[i].amount = amount;
            pthread_mutex_unlock(&ex->lock);
            return;
        }
    }
    if (ex->balance_count < MAX_BALANCES) {
        strncpy(ex->balances[ex->balance_count].asset, asset, 7);
        ex->balances[ex->balance_count].asset[7] = '\0';
        ex->balances[ex->balance_count].amount = amount;
        ex->balance_count++;
    }
    pthread_mutex_unlock(&ex->lock);
}

