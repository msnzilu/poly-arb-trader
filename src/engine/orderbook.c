#include "engine/orderbook.h"
#include "utils/logger.h"
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>

static uint64_t get_current_time_ms() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)(tv.tv_sec) * 1000 + (uint64_t)(tv.tv_usec) / 1000;
}

OrderBook* orderbook_create(const char *symbol, const char *exchange) {
    OrderBook *ob = calloc(1, sizeof(OrderBook));
    if (!ob) {
        LOG_ERROR("Failed to allocate memory for order book");
        return NULL;
    }
    
    strncpy(ob->symbol, symbol, sizeof(ob->symbol) - 1);
    strncpy(ob->exchange, exchange, sizeof(ob->exchange) - 1);
    
    pthread_mutex_init(&ob->lock, NULL);
    ob->last_update_time = get_current_time_ms();
    
    LOG_INFO("Created order book for %s on %s", symbol, exchange);
    return ob;
}

void orderbook_destroy(OrderBook *ob) {
    if (ob) {
        pthread_mutex_destroy(&ob->lock);
        free(ob);
    }
}

void orderbook_update(OrderBook *ob, const PriceLevel *bids, int bid_count,
                     const PriceLevel *asks, int ask_count) {
    if (!ob) return;
    
    pthread_mutex_lock(&ob->lock);
    
    // Update bids
    ob->bid_count = (bid_count < ORDER_BOOK_DEPTH) ? bid_count : ORDER_BOOK_DEPTH;
    memcpy(ob->bids, bids, ob->bid_count * sizeof(PriceLevel));
    
    // Update asks
    ob->ask_count = (ask_count < ORDER_BOOK_DEPTH) ? ask_count : ORDER_BOOK_DEPTH;
    memcpy(ob->asks, asks, ob->ask_count * sizeof(PriceLevel));
    
    ob->last_update_time = get_current_time_ms();
    
    pthread_mutex_unlock(&ob->lock);
}

double orderbook_get_best_bid(OrderBook *ob) {
    if (!ob || ob->bid_count == 0) return 0.0;
    
    pthread_mutex_lock(&ob->lock);
    double best_bid = ob->bids[0].price;
    pthread_mutex_unlock(&ob->lock);
    
    return best_bid;
}

double orderbook_get_best_ask(OrderBook *ob) {
    if (!ob || ob->ask_count == 0) return 0.0;
    
    pthread_mutex_lock(&ob->lock);
    double best_ask = ob->asks[0].price;
    pthread_mutex_unlock(&ob->lock);
    
    return best_ask;
}

void orderbook_print(OrderBook *ob) {
    if (!ob) return;
    
    pthread_mutex_lock(&ob->lock);
    
    printf("\n=== Order Book: %s on %s ===\n", ob->symbol, ob->exchange);
    printf("Asks:\n");
    for (int i = ob->ask_count - 1; i >= 0; i--) {
        printf("  %.2f @ %.8f\n", ob->asks[i].quantity, ob->asks[i].price);
    }
    printf("---\n");
    printf("Bids:\n");
    for (int i = 0; i < ob->bid_count; i++) {
        printf("  %.2f @ %.8f\n", ob->bids[i].quantity, ob->bids[i].price);
    }
    printf("================\n\n");
    
    pthread_mutex_unlock(&ob->lock);
}
