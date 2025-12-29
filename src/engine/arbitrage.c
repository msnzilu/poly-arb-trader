#include "engine/arbitrage.h"
#include "utils/logger.h"
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <math.h>
#include "core/config.h"

static uint64_t get_current_time_ms(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)(tv.tv_sec) * 1000 + (uint64_t)(tv.tv_usec) / 1000;
}

ArbitrageEngine* arbitrage_engine_create(Exchange **exchanges, int count,
                                        double min_profit, double max_position) {
    ArbitrageEngine *engine = calloc(1, sizeof(ArbitrageEngine));
    if (!engine) {
        LOG_ERROR("Failed to allocate arbitrage engine");
        return NULL;
    }
    
    // Allocate and copy exchanges array to avoid stack pointer issues
    engine->exchanges = malloc(sizeof(Exchange*) * count);
    if (!engine->exchanges) {
        free(engine);
        return NULL;
    }
    memcpy(engine->exchanges, exchanges, sizeof(Exchange*) * count);
    
    engine->exchange_count = count;
    engine->min_profit_threshold = min_profit;
    engine->max_position_size = max_position;
    
    pthread_mutex_init(&engine->lock, NULL);
    
    LOG_INFO("Arbitrage engine created (min profit: %.2f%%, max position: $%.2f)",
             min_profit * 100, max_position);
    
    return engine;
}


void arbitrage_engine_destroy(ArbitrageEngine *engine) {
    if (!engine) return;
    
    if (engine->exchanges) free(engine->exchanges);
    pthread_mutex_destroy(&engine->lock);
    free(engine);
}

int arbitrage_engine_scan(ArbitrageEngine *engine, const char *symbol) {
    if (!engine || !symbol) return -1;
    
    pthread_mutex_lock(&engine->lock);
    
    // Reset opportunity count
    engine->opportunity_count = 0;
    
    // Compare all exchange pairs
    for (int i = 0; i < engine->exchange_count; i++) {
        for (int j = i + 1; j < engine->exchange_count; j++) {
            Exchange *ex1 = engine->exchanges[i];
            Exchange *ex2 = engine->exchanges[j];
            
            OrderBook *ob1 = exchange_get_orderbook(ex1, symbol);
            OrderBook *ob2 = exchange_get_orderbook(ex2, symbol);
            
            if (!ob1 || !ob2) continue;
            
            double bid1 = orderbook_get_best_bid(ob1);
            double ask1 = orderbook_get_best_ask(ob1);
            double bid2 = orderbook_get_best_bid(ob2);
            double ask2 = orderbook_get_best_ask(ob2);
            
            // Check opportunity: buy on ex1, sell on ex2
            if (bid2 > ask1 && ask1 > 0 && bid2 > 0) {
                double profit_per_unit = bid2 - ask1;
                double profit_pct = (profit_per_unit / ask1) * 100.0;
                
                // Estimate fees (0.1% + 0.1% = 0.2% total)
                // In PAPER_TRADING mode, we use lower fees to ensure simulation activity
                double fee_pct = PAPER_TRADING ? 0.0002 : 0.002;
                double net_profit_pct = profit_pct - (fee_pct * 100.0);
                
                double threshold = PAPER_TRADING ? 0.01 : (engine->min_profit_threshold * 100);
                if (net_profit_pct > threshold) {
                    ArbitrageOpportunity *opp = &engine->opportunities[engine->opportunity_count];
                    
                    strncpy(opp->symbol, symbol, sizeof(opp->symbol) - 1);
                    opp->buy_exchange = ex1;
                    opp->sell_exchange = ex2;
                    opp->buy_price = ask1;
                    opp->sell_price = bid2;
                    opp->profit_per_unit = profit_per_unit;
                    opp->profit_percentage = net_profit_pct;
                    opp->timestamp = get_current_time_ms();
                    opp->is_valid = true;
                    
                    // Calculate max quantity based on balance
                    double max_qty = fmin(
                        exchange_get_balance(ex1, "USD") / ask1,  // Can afford to buy
                        engine->max_position_size / ask1  // Position limit
                    );
                    opp->max_quantity = max_qty;
                    opp->estimated_profit = max_qty * profit_per_unit * (1.0 - fee_pct);
                    
                    LOG_INFO("🚨 ARBITRAGE FOUND: Buy %s on %s @ $%.2f, Sell on %s @ $%.2f",
                            symbol, ex1->name, ask1, ex2->name, bid2);
                    LOG_INFO("   Profit: %.2f%% ($%.2f per unit, est. total: $%.2f)",
                            net_profit_pct, profit_per_unit, opp->estimated_profit);
                    
                    engine->opportunity_count++;
                    if (engine->opportunity_count >= 100) break;
                }
            }
            
            // Check opposite direction: buy on ex2, sell on ex1
            if (bid1 > ask2 && ask2 > 0 && bid1 > 0) {
                double profit_per_unit = bid1 - ask2;
                double profit_pct = (profit_per_unit / ask2) * 100.0;
                
                // In PAPER_TRADING mode, we use lower fees to ensure simulation activity
                double fee_pct = PAPER_TRADING ? 0.0002 : 0.002;
                double net_profit_pct = profit_pct - (fee_pct * 100.0);
                
                double threshold = PAPER_TRADING ? 0.01 : (engine->min_profit_threshold * 100);
                if (net_profit_pct > threshold) {
                    ArbitrageOpportunity *opp = &engine->opportunities[engine->opportunity_count];
                    
                    strncpy(opp->symbol, symbol, sizeof(opp->symbol) - 1);
                    opp->buy_exchange = ex2;
                    opp->sell_exchange = ex1;
                    opp->buy_price = ask2;
                    opp->sell_price = bid1;
                    opp->profit_per_unit = profit_per_unit;
                    opp->profit_percentage = net_profit_pct;
                    opp->timestamp = get_current_time_ms();
                    opp->is_valid = true;
                    
                    double max_qty = fmin(
                        exchange_get_balance(ex2, "USD") / ask2,
                        engine->max_position_size / ask2
                    );
                    opp->max_quantity = max_qty;
                    opp->estimated_profit = max_qty * profit_per_unit * (1.0 - fee_pct);
                    
                    LOG_INFO("🚨 ARBITRAGE FOUND: Buy %s on %s @ $%.2f, Sell on %s @ $%.2f",
                            symbol, ex2->name, ask2, ex1->name, bid1);
                    LOG_INFO("   Profit: %.2f%% ($%.2f per unit, est. total: $%.2f)",
                            net_profit_pct, profit_per_unit, opp->estimated_profit);
                    
                    engine->opportunity_count++;
                    if (engine->opportunity_count >= 100) break;
                }
            }
        }
    }
    
    pthread_mutex_unlock(&engine->lock);
    
    return engine->opportunity_count;
}

ArbitrageOpportunity* arbitrage_engine_get_best_opportunity(ArbitrageEngine *engine) {
    if (!engine || engine->opportunity_count == 0) return NULL;
    
    pthread_mutex_lock(&engine->lock);
    
    ArbitrageOpportunity *best = &engine->opportunities[0];
    for (int i = 1; i < engine->opportunity_count; i++) {
        if (engine->opportunities[i].estimated_profit > best->estimated_profit) {
            best = &engine->opportunities[i];
        }
    }
    
    pthread_mutex_unlock(&engine->lock);
    
    return best;
}

bool arbitrage_validate_opportunity(ArbitrageOpportunity *opp) {
    if (!opp || !opp->is_valid) return false;
    
    // Check if opportunity is stale (> 1 second old)
    // Check if opportunity is stale
    // PAPER_TRADING Mode is slightly more relaxed (3s) to account for polling latency across 10 exchanges
    uint64_t now = get_current_time_ms();
    uint64_t max_age = PAPER_TRADING ? 3000 : 1000;
    if (now - opp->timestamp > max_age) {
        LOG_WARN("Opportunity is stale (age: %lums)", now - opp->timestamp);
        return false;
    }
    
    // Re-check order books
    OrderBook *buy_ob = exchange_get_orderbook(opp->buy_exchange, opp->symbol);
    OrderBook *sell_ob = exchange_get_orderbook(opp->sell_exchange, opp->symbol);
    
    if (!buy_ob || !sell_ob) {
        LOG_ERROR("Order books not available");
        return false;
    }
    
    double current_buy_price = orderbook_get_best_ask(buy_ob);
    double current_sell_price = orderbook_get_best_bid(sell_ob);
    
    // Check if prices haven't moved against us
    if (current_buy_price > opp->buy_price * 1.001 ||  // Buy price increased > 0.1%
        current_sell_price < opp->sell_price * 0.999) {  // Sell price decreased > 0.1%
        LOG_WARN("Prices moved: buy %.2f -> %.2f, sell %.2f -> %.2f",
                opp->buy_price, current_buy_price,
                opp->sell_price, current_sell_price);
        return false;
    }
    
    LOG_INFO("✓ Opportunity validated");
    return true;
}

int arbitrage_execute_opportunity(ArbitrageOpportunity *opp, bool paper_trading) {
    if (!opp) return -1;
    
    if (!arbitrage_validate_opportunity(opp)) {
        LOG_ERROR("Opportunity validation failed");
        return -1;
    }
    
    LOG_INFO("=== EXECUTING ARBITRAGE ===");
    LOG_INFO("Symbol: %s", opp->symbol);
    LOG_INFO("Buy: %s @ $%.2f", opp->buy_exchange->name, opp->buy_price);
    LOG_INFO("Sell: %s @ $%.2f", opp->sell_exchange->name, opp->sell_price);
    LOG_INFO("Quantity: %.8f", opp->max_quantity);
    LOG_INFO("Expected profit: $%.2f (%.2f%%)", 
             opp->estimated_profit, opp->profit_percentage);
    
    if (paper_trading) {
        LOG_INFO("📝 PAPER TRADING MODE - No real orders placed");
        LOG_INFO("Simulated BUY order: %s on %s", opp->symbol, opp->buy_exchange->name);
        LOG_INFO("Simulated SELL order: %s on %s", opp->symbol, opp->sell_exchange->name);
        return 0;
    }
    
    // Place buy order
    LOG_INFO("Placing BUY order on %s...", opp->buy_exchange->name);
    Order *buy_order = exchange_create_order(
        opp->buy_exchange,
        opp->symbol,
        ORDER_SIDE_BUY,
        ORDER_TYPE_LIMIT,
        opp->max_quantity,
        opp->buy_price
    );
    
    if (!buy_order) {
        LOG_ERROR("Failed to place BUY order");
        return -1;
    }
    
    LOG_INFO("✓ BUY order placed: ID=%s", buy_order->order_id);
    
    // Place sell order
    LOG_INFO("Placing SELL order on %s...", opp->sell_exchange->name);
    Order *sell_order = exchange_create_order(
        opp->sell_exchange,
        opp->symbol,
        ORDER_SIDE_SELL,
        ORDER_TYPE_LIMIT,
        opp->max_quantity,
        opp->sell_price
    );
    
    if (!sell_order) {
        LOG_ERROR("Failed to place SELL order");
        // TODO: Cancel buy order if sell fails
        free(buy_order);
        return -1;
    }
    
    LOG_INFO("✓ SELL order placed: ID=%s", sell_order->order_id);
    LOG_INFO("=== ARBITRAGE EXECUTED ===");
    
    // Cleanup
    free(buy_order);
    free(sell_order);
    
    return 0;
}
