#ifndef HTX_H
#define HTX_H

#include "exchange/exchange.h"
#include "network/websocket.h"

int htx_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask);
int htx_fetch_account_balance(Exchange *ex);
int htx_connect_websocket(Exchange *ex, WSContext *ws_ctx, const char **symbols, int count);

#endif
