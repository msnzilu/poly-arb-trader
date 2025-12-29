#ifndef BITSTAMP_H
#define BITSTAMP_H

#include "exchange/exchange.h"
#include "network/websocket.h"

int bitstamp_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask);
int bitstamp_fetch_account_balance(Exchange *ex);
int bitstamp_connect_websocket(Exchange *ex, WSContext *ws_ctx, const char **symbols, int count);

#endif
