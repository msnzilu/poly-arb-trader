#ifndef BYBIT_H
#define BYBIT_H

#include "exchange/exchange.h"
#include "network/websocket.h"

int bybit_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask);
int bybit_fetch_account_balance(Exchange *ex);
int bybit_connect_websocket(Exchange *ex, WSContext *ws_ctx, const char **symbols, int count);

#endif
