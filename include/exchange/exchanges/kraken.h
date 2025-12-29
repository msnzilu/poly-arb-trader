#ifndef KRAKEN_H
#define KRAKEN_H

#include "exchange/exchange.h"
#include "network/websocket.h"

// Kraken-specific functions
int kraken_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask);
int kraken_fetch_account_balance(Exchange *ex);
Order* kraken_place_order(Exchange *ex, const char *symbol, OrderSide side,
                          double quantity, double price);
int kraken_connect_websocket(Exchange *ex, WSContext *ws_ctx, const char **symbols, int count);
void kraken_ws_message_handler(const char *data, size_t len, void *user_data);

// Helper: Convert symbol format (BTCUSDT -> XBT/USD)
const char* kraken_convert_symbol(const char *symbol);

#endif // KRAKEN_H
