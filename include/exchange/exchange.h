#ifndef EXCHANGE_H
#define EXCHANGE_H

#include "engine/orderbook.h"
#include <stdbool.h>
#include <pthread.h>

// Exchange type enum
typedef enum {
    EXCHANGE_BINANCE,
    EXCHANGE_KRAKEN,
    EXCHANGE_COINBASE,
    EXCHANGE_KUCOIN,
    EXCHANGE_BYBIT,
    EXCHANGE_OKX,
    EXCHANGE_GATEIO,
    EXCHANGE_HTX,
    EXCHANGE_BITSTAMP,
    EXCHANGE_BITFINEX
} ExchangeType;

// Order side
typedef enum {
    ORDER_SIDE_BUY,
    ORDER_SIDE_SELL
} OrderSide;

// Order type
typedef enum {
    ORDER_TYPE_MARKET,
    ORDER_TYPE_LIMIT
} OrderType;

// Order structure
typedef struct {
    char order_id[64];
    char symbol[20];
    OrderSide side;
    OrderType type;
    double price;
    double quantity;
    double filled_quantity;
    bool is_filled;
    uint64_t timestamp;
} Order;

// Asset balance
typedef struct {
    char asset[8];
    double amount;
} AssetBalance;

#define MAX_BALANCES 10

// Exchange interface
typedef struct {
    ExchangeType type;
    char name[20];
    char api_key[128];
    char api_secret[128];
    
    OrderBook *orderbooks[MAX_SYMBOLS];
    int orderbook_count;
    
    pthread_t ws_thread;
    bool ws_running;
    
    AssetBalance balances[MAX_BALANCES];
    int balance_count;
    
    bool initialized;
    pthread_mutex_t lock;
} Exchange;

// Exchange operations
Exchange* exchange_create(ExchangeType type, const char *api_key, const char *api_secret);
void exchange_destroy(Exchange *ex);
void exchange_update_keys(Exchange *ex, const char *api_key, const char *api_secret);
int exchange_connect_websocket(Exchange *ex, const char **symbols, int symbol_count);
int exchange_disconnect_websocket(Exchange *ex);
OrderBook* exchange_get_orderbook(Exchange *ex, const char *symbol);
Order* exchange_create_order(Exchange *ex, const char *symbol, OrderSide side,
                            OrderType type, double quantity, double price);
double exchange_get_balance(Exchange *ex, const char *currency);
int exchange_fetch_balances(Exchange *ex);
void exchange_set_balance(Exchange *ex, const char *asset, double amount);
int exchange_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask);

#endif // EXCHANGE_H
