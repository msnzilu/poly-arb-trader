#ifndef OKX_H
#define OKX_H

#include "exchange/exchange.h"
#include "network/websocket.h"

int okx_fetch_ticker(Exchange *ex, const char *symbol, double *bid, double *ask);
int okx_fetch_account_balance(Exchange *ex);
int okx_connect_websocket(Exchange *ex, WSContext *ws_ctx, const char **symbols, int count);

#endif
