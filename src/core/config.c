#include "core/config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool PAPER_TRADING = true;
double MIN_PROFIT = DEFAULT_MIN_PROFIT_THRESHOLD;
double MAX_POS_SIZE = DEFAULT_MAX_POSITION_SIZE;
int WEB_PORT = DASHBOARD_PORT;
char DASHBOARD_USER[64] = "admin";
char DASHBOARD_PASS[64] = "password123";

ExchangeConfig EX_CONFIGS[MAX_EXCHANGES];

static void load_exchange_env(int index, const char *prefix) {
    char key_env[64], sec_env[64];
    snprintf(key_env, sizeof(key_env), "%s_API_KEY", prefix);
    snprintf(sec_env, sizeof(sec_env), "%s_SECRET_KEY", prefix);
    
    const char *key = getenv(key_env);
    const char *sec = getenv(sec_env);
    
    if (key) strncpy(EX_CONFIGS[index].key, key, 127);
    if (sec) strncpy(EX_CONFIGS[index].secret, sec, 127);
}

void config_load_env(void) {
    const char *paper = getenv("PAPER_TRADING");
    if (paper) PAPER_TRADING = (strcmp(paper, "true") == 0 || strcmp(paper, "1") == 0);
    
    const char *profit = getenv("MIN_PROFIT_THRESHOLD");
    if (profit) MIN_PROFIT = atof(profit);
    
    const char *pos = getenv("MAX_POSITION_SIZE");
    if (pos) MAX_POS_SIZE = atof(pos);
    
    const char *port = getenv("DASHBOARD_PORT");
    if (port) WEB_PORT = atoi(port);

    const char *user = getenv("DASHBOARD_USERNAME");
    if (user) strncpy(DASHBOARD_USER, user, sizeof(DASHBOARD_USER)-1);

    const char *pass = getenv("DASHBOARD_PASSWORD");
    if (pass) strncpy(DASHBOARD_PASS, pass, sizeof(DASHBOARD_PASS)-1);
    
    // Load for all 10 exchanges
    memset(EX_CONFIGS, 0, sizeof(EX_CONFIGS));
    load_exchange_env(0, "BINANCE");
    load_exchange_env(1, "KRAKEN");
    load_exchange_env(2, "COINBASE");
    load_exchange_env(3, "KUCOIN");
    load_exchange_env(4, "BYBIT");
    load_exchange_env(5, "OKX");
    load_exchange_env(6, "GATEIO");
    load_exchange_env(7, "HTX");
    load_exchange_env(8, "BITSTAMP");
    load_exchange_env(9, "BITFINEX");
}
