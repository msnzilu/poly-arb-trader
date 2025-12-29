#ifndef COINBASE_H
#define COINBASE_H

#include "exchange/exchange.h"
#include "network/websocket.h"

int coinbase_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask);
int coinbase_fetch_account_balance(Exchange *ex);
int coinbase_connect_websocket(Exchange *ex, WSContext *ws_ctx, const char **symbols, int count);

#endif
