#ifndef GATEIO_H
#define GATEIO_H

#include "exchange/exchange.h"
#include "network/websocket.h"

int gateio_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask);
int gateio_fetch_account_balance(Exchange *ex);
int gateio_connect_websocket(Exchange *ex, WSContext *ws_ctx, const char **symbols, int count);

#endif
