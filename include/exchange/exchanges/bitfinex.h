#ifndef BITFINEX_H
#define BITFINEX_H

#include "exchange/exchange.h"
#include "network/websocket.h"

int bitfinex_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask);
int bitfinex_fetch_account_balance(Exchange *ex);
int bitfinex_connect_websocket(Exchange *ex, WSContext *ws_ctx, const char **symbols, int count);

#endif
