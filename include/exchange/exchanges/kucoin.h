#ifndef KUCOIN_H
#define KUCOIN_H

#include "exchange/exchange.h"
#include "network/websocket.h"

int kucoin_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask);
int kucoin_fetch_account_balance(Exchange *ex);
int kucoin_connect_websocket(Exchange *ex, WSContext *ws_ctx, const char **symbols, int count);

#endif
