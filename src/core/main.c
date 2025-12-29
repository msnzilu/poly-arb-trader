#include "user/user_manager.h"
#include "core/config.h"
#include "utils/logger.h"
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
#include "engine/arbitrage.h"
#include "network/websocket.h"
#include "dashboard/dashboard.h"
#include "user/user_auth.h"
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <string.h>

#include <curl/curl.h>
volatile sig_atomic_t running = 1;

void signal_handler(int signum) {
    (void)signum;
    LOG_INFO("Received shutdown signal...");
    running = 0;
}

void print_banner(void) {
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║                                                            ║\n");
    printf("║        ARBBOT PRO - MULTI-ACCOUNT TERMINAL                 ║\n");
    printf("║                     High-Performance C                     ║\n");
    printf("║                                                            ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf("\n");
}

int main(int argc, char *argv[]) {
    (void)argc; (void)argv;
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    print_banner();
    if (logger_init(LOG_FILE) != 0) return 1;
    
    curl_global_init(CURL_GLOBAL_ALL);
    
    config_load_env();
    LOG_INFO("=== ArbBot Multi-User Host Starting ===");
    LOG_INFO("Paper trading: %s | Port: %d", PAPER_TRADING ? "ON" : "OFF", WEB_PORT);

    if (user_auth_init_db("db/users.db") != 0) {
        LOG_ERROR("Failed to initialize authentication database");
        return 1;
    }

    UserManager *user_mgr = user_manager_create();
    if (!user_mgr) return 1;

    const char *default_user_id = getenv("DASHBOARD_USERNAME");
    const char *default_pass = getenv("DASHBOARD_PASSWORD");
    if (!default_user_id) default_user_id = "admin";
    if (!default_pass) default_pass = "password123";

    // Pre-register default user if not exists, and ensure admin status
    if (!user_auth_exists(default_user_id)) {
        LOG_INFO("Creating default administrator account: %s", default_user_id);
        user_auth_register(default_user_id, default_pass, true);
    } else {
        user_auth_set_admin(default_user_id, true);
    }

    UserAccount *user = user_manager_add_user(user_mgr, default_user_id);
    if (user) {
        LOG_INFO("Initializing exchanges for default user: %s", default_user_id);
        for (int i = 0; i < user->exchange_count; i++) {
            if (strlen(EX_CONFIGS[i].key) > 0) {
                exchange_update_keys(user->exchanges[i], EX_CONFIGS[i].key, EX_CONFIGS[i].secret);
                LOG_INFO("[%s] Pre-configured from environment: %s", user->id, user->exchanges[i]->name);
            } else if (PAPER_TRADING) {
                // Optionally auto-init Binance/Kraken in Paper Mode if no keys supplied
                // The user said "active only when they have keys added", so we'll wait for explicit keys or mock ones.
                // We won't auto-init here unless specified. 
                // But let's allow "MOCK" to be passed via env too.
            }
        }
    }

    Dashboard *dashboard = dashboard_create(user_mgr);
    if (dashboard) dashboard_start(dashboard, WEB_PORT);

    WSContext *ws_ctx = ws_context_create();
    if (ws_ctx) ws_context_start(ws_ctx);

    LOG_INFO("--- Multi-Account Trading Loop Active (10 Exchanges) ---");
    
    const char *symbols[] = {
        "BTCUSDT", "ETHUSDT", "SOLUSDT", "DOGEUSDT",
        "LINKUSDT", "PEPEUSDT", "ARBUSDT", "OPUSDT",
        "TIAUSDT", "NEARUSDT", "AVAXUSDT", "SHIBUSDT"
    };
    int symbol_count = 12;
    int tick = 0;

    while (running) {
        tick++;
        
        // We accumulate users to process to avoid holding mgr->lock during slow I/O
        int count = 0;
        UserAccount *active_users[MAX_USERS];
        
        pthread_mutex_lock(&user_mgr->lock);
        count = user_mgr->user_count;
        for (int i = 0; i < count; i++) active_users[i] = user_mgr->users[i];
        pthread_mutex_unlock(&user_mgr->lock);

        for (int i = 0; i < count; i++) {
            UserAccount *u = active_users[i];
            // No manager lock held here, we use user-level locks when needed
            
            for (int j = 0; j < u->exchange_count; j++) {
                Exchange *ex = u->exchanges[j];
                
                // ACTIVATE IF INITIALIZED OR DEMO MODE
                if ((ex->initialized || PAPER_TRADING) && !ex->ws_running) {
                    LOG_INFO("[%s] Activating %s feeds...", u->id, ex->name);
                    
                    if (strcmp(ex->name, "Binance") == 0) binance_connect_websocket(ex, ws_ctx, symbols, symbol_count);
                    else if (strcmp(ex->name, "Kraken") == 0) kraken_connect_websocket(ex, ws_ctx, symbols, symbol_count);
                    else if (strcmp(ex->name, "Coinbase") == 0) coinbase_connect_websocket(ex, ws_ctx, symbols, symbol_count);
                    else if (strcmp(ex->name, "KuCoin") == 0) kucoin_connect_websocket(ex, ws_ctx, symbols, symbol_count);
                    else if (strcmp(ex->name, "Bybit") == 0) bybit_connect_websocket(ex, ws_ctx, symbols, symbol_count);
                    else if (strcmp(ex->name, "OKX") == 0) okx_connect_websocket(ex, ws_ctx, symbols, symbol_count);
                    else if (strcmp(ex->name, "Gate.io") == 0) gateio_connect_websocket(ex, ws_ctx, symbols, symbol_count);
                    else if (strcmp(ex->name, "HTX") == 0) htx_connect_websocket(ex, ws_ctx, symbols, symbol_count);
                    else if (strcmp(ex->name, "Bitstamp") == 0) bitstamp_connect_websocket(ex, ws_ctx, symbols, symbol_count);
                    else if (strcmp(ex->name, "Bitfinex") == 0) bitfinex_connect_websocket(ex, ws_ctx, symbols, symbol_count);
                    
                    ex->ws_running = true;
                    // Fetch initial balances immediately
                    exchange_fetch_balances(ex);
                }

                // Periodic balance polling (every ~60 seconds if tick is 2s)
                if (tick % 30 == 0 && (ex->initialized || PAPER_TRADING)) {
                    exchange_fetch_balances(ex);
                }

                // REAL DATA POLLING FOR DEMO MODE
                // STAGGERED: Only poll ONE symbol per exchange per tick to avoid blocking (cycling through 8 symbols)
                if (PAPER_TRADING) {
                    int s = tick % symbol_count;
                    double bid = 0, ask = 0;
                    if (exchange_fetch_ticker(ex, symbols[s], &bid, &ask) == 0) {
                        OrderBook *ob = exchange_get_orderbook(ex, symbols[s]);
                        if (!ob) {
                            ob = orderbook_create(symbols[s], ex->name);
                            pthread_mutex_lock(&ex->lock);
                            if (ex->orderbook_count < MAX_SYMBOLS) ex->orderbooks[ex->orderbook_count++] = ob;
                            pthread_mutex_unlock(&ex->lock);
                        }
                        if (ob) {
                            PriceLevel b[1] = {{bid, 1.0}}, a[1] = {{ask, 1.0}};
                            orderbook_update(ob, b, 1, a, 1);
                        }
                    }
                }
            }

            bool any_active = false;
            for (int j = 0; j < u->exchange_count; j++) {
                if (u->exchanges[j]->ws_running) {
                    any_active = true;
                    break;
                }
            }
            if (!any_active) continue;

            for (int s = 0; s < symbol_count; s++) {
                strncpy(u->status, "Scanning for opportunities...", sizeof(u->status)-1);
                int found = arbitrage_engine_scan(u->engine, symbols[s]);
                if (found > 0) {
                    strncpy(u->status, "Best opportunity found, analyzing...", sizeof(u->status)-1);
                    ArbitrageOpportunity *best = arbitrage_engine_get_best_opportunity(u->engine);
                    double threshold = PAPER_TRADING ? 0.05 : (MIN_PROFIT * 100);
                    if (best && best->profit_percentage >= threshold) {
                        LOG_INFO("[%s] 🎯 Opportunity: %s (%.2f%%)", u->id, best->symbol, best->profit_percentage);
                        strncpy(u->status, "Executing arbitrage trade...", sizeof(u->status)-1);
                        
                        // 1. Initial record (EXECUTING)
                        pthread_mutex_lock(&u->lock);
                        TradeRecord *rec = &u->history[u->history_count % 50];
                        snprintf(rec->id, sizeof(rec->id), "ARB-%lu", best->timestamp);
                        strncpy(rec->symbol, best->symbol, sizeof(rec->symbol)-1);
                        strncpy(rec->buy_ex, best->buy_exchange->name, sizeof(rec->buy_ex)-1);
                        strncpy(rec->sell_ex, best->sell_exchange->name, sizeof(rec->sell_ex)-1);
                        rec->buy_price = best->buy_price;
                        rec->sell_price = best->sell_price;
                        rec->quantity = best->max_quantity;
                        rec->realized_profit = 0;
                        rec->timestamp = best->timestamp;
                        strncpy(rec->status, "EXECUTING", sizeof(rec->status)-1);
                        u->history_count++;
                        int current_idx = (u->history_count - 1) % 50;
                        pthread_mutex_unlock(&u->lock);

                        // 2. Perform execution
                        if (arbitrage_execute_opportunity(best, PAPER_TRADING) == 0) {
                            pthread_mutex_lock(&u->lock);
                            u->opportunities_executed++;
                            u->total_profit += best->estimated_profit;
                            
                            // Update record to SUCCESS
                            u->history[current_idx].realized_profit = best->estimated_profit;
                            strncpy(u->history[current_idx].status, "SUCCESS", sizeof(u->history[current_idx].status)-1);
                            pthread_mutex_unlock(&u->lock);
                        } else {
                            pthread_mutex_lock(&u->lock);
                            strncpy(u->history[current_idx].status, "FAILED", sizeof(u->history[current_idx].status)-1);
                            pthread_mutex_unlock(&u->lock);
                        }
                    }
                    u->opportunities_found += found;
                }
            }
            char scan_msg[64];
            snprintf(scan_msg, sizeof(scan_msg), "Monitoring %d pairs // Healthy", symbol_count);
            strncpy(u->status, scan_msg, sizeof(u->status)-1);
            u->total_scans++;
        }

        if (tick % 10 == 0) LOG_INFO("Status: %d active users monitored", count);
        sleep(2);
    }

    if (dashboard) { dashboard_stop(dashboard); dashboard_destroy(dashboard); }
    if (ws_ctx) { ws_context_stop(ws_ctx); ws_context_destroy(ws_ctx); }
    user_manager_destroy(user_mgr);
    curl_global_cleanup();
    logger_close();
    return 0;
}
