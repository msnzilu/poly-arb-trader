#ifndef ORDERBOOK_H
#define ORDERBOOK_H

#include "core/config.h"  // Add this line at the top
#include <stdint.h>
#include <pthread.h>

// Price level in order book
typedef struct {
    double price;
    double quantity;
} PriceLevel;

// Order book structure
typedef struct {
    char symbol[20];
    char exchange[20];
    
    PriceLevel bids[ORDER_BOOK_DEPTH];
    PriceLevel asks[ORDER_BOOK_DEPTH];
    
    int bid_count;
    int ask_count;
    
    uint64_t last_update_time;  // milliseconds since epoch
    pthread_mutex_t lock;
} OrderBook;

// Order book operations
OrderBook* orderbook_create(const char *symbol, const char *exchange);
void orderbook_destroy(OrderBook *ob);
void orderbook_update(OrderBook *ob, const PriceLevel *bids, int bid_count,
                     const PriceLevel *asks, int ask_count);
double orderbook_get_best_bid(OrderBook *ob);
double orderbook_get_best_ask(OrderBook *ob);
void orderbook_print(OrderBook *ob);

#endif // ORDERBOOK_H
