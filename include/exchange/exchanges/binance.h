#ifndef BINANCE_H
#define BINANCE_H

#include "exchange/exchange.h"
#include "network/websocket.h"

// Binance-specific functions
int binance_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask);
int binance_fetch_account_balance(Exchange *ex);
Order* binance_place_order(Exchange *ex, const char *symbol, OrderSide side,
                          double quantity, double price);
int binance_connect_websocket(Exchange *ex, WSContext *ws_ctx, const char **symbols, int count);
void binance_ws_message_handler(const char *data, size_t len, void *user_data);

// Helper functions
char* binance_build_query_string(const char *symbol, OrderSide side, 
                                 double quantity, double price);

#endif // BINANCE_H
