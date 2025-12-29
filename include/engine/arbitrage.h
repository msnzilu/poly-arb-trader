#ifndef ARBITRAGE_H
#define ARBITRAGE_H

#include "exchange/exchange.h"
#include <stdbool.h>

// Arbitrage opportunity
typedef struct {
    char symbol[20];
    Exchange *buy_exchange;
    Exchange *sell_exchange;
    
    double buy_price;
    double sell_price;
    double profit_per_unit;
    double profit_percentage;
    
    double max_quantity;  // Based on available balances and liquidity
    double estimated_profit;  // After fees
    
    uint64_t timestamp;
    bool is_valid;
} ArbitrageOpportunity;

// Executed trade record
typedef struct {
    char id[64];
    char symbol[20];
    char buy_ex[20];
    char sell_ex[20];
    double buy_price;
    double sell_price;
    double quantity;
    double realized_profit;
    uint64_t timestamp;
    char status[20]; // "EXECUTING", "SUCCESS", "FAILED"
} TradeRecord;

// Arbitrage engine
typedef struct {
    Exchange **exchanges;
    int exchange_count;
    
    double min_profit_threshold;
    double max_position_size;
    
    ArbitrageOpportunity opportunities[100];
    int opportunity_count;
    
    pthread_mutex_t lock;
} ArbitrageEngine;

// Engine operations
ArbitrageEngine* arbitrage_engine_create(Exchange **exchanges, int count,
                                        double min_profit, double max_position);
void arbitrage_engine_destroy(ArbitrageEngine *engine);

int arbitrage_engine_scan(ArbitrageEngine *engine, const char *symbol);
ArbitrageOpportunity* arbitrage_engine_get_best_opportunity(ArbitrageEngine *engine);

bool arbitrage_validate_opportunity(ArbitrageOpportunity *opp);
int arbitrage_execute_opportunity(ArbitrageOpportunity *opp, bool paper_trading);

#endif // ARBITRAGE_H
