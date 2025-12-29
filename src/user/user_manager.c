#include "user/user_manager.h"
#include "exchange/exchanges/binance.h"
#include "exchange/exchanges/kraken.h"
#include "exchange/exchanges/coinbase.h"
#include "exchange/exchanges/kucoin.h"
#include "exchange/exchanges/bybit.h"
#include "exchange/exchanges/okx.h"
#include "exchange/exchanges/gateio.h"
#include "exchange/exchanges/htx.h"
#include "exchange/exchanges/bitstamp.h"
#include "exchange/exchanges/bitfinex.h"
#include "utils/logger.h"
#include "core/config.h"
#include "user/user_auth.h"
#include <stdlib.h>
#include <string.h>

UserManager* user_manager_create(void) {
    UserManager *mgr = calloc(1, sizeof(UserManager));
    if (!mgr) return NULL;
    pthread_mutex_init(&mgr->lock, NULL);
    return mgr;
}

void user_manager_destroy(UserManager *mgr) {
    if (!mgr) return;
    pthread_mutex_lock(&mgr->lock);
    for (int i = 0; i < mgr->user_count; i++) {
        UserAccount *user = mgr->users[i];
        if (user) {
            for (int j = 0; j < user->exchange_count; j++) {
                exchange_destroy(user->exchanges[j]);
            }
            arbitrage_engine_destroy(user->engine);
            pthread_mutex_destroy(&user->lock);
            free(user);
        }
    }
    pthread_mutex_unlock(&mgr->lock);
    pthread_mutex_destroy(&mgr->lock);
    free(mgr);
}

UserAccount* user_manager_add_user(UserManager *mgr, const char *id) {
    if (!mgr || !id) return NULL;
    
    pthread_mutex_lock(&mgr->lock);
    
    // Check if user already exists in memory
    for (int i = 0; i < mgr->user_count; i++) {
        if (strcmp(mgr->users[i]->id, id) == 0) {
            UserAccount *existing = mgr->users[i];
            pthread_mutex_unlock(&mgr->lock);
            return existing;
        }
    }

    if (mgr->user_count >= MAX_USERS) {
        pthread_mutex_unlock(&mgr->lock);
        return NULL;
    }
    
    UserAccount *user = calloc(1, sizeof(UserAccount));
    if (!user) {
        pthread_mutex_unlock(&mgr->lock);
        return NULL;
    }
    
    strncpy(user->id, id, sizeof(user->id)-1);
    strncpy(user->status, "Initializing...", sizeof(user->status)-1);
    
    // Create contexts for all 10 exchanges (uninitialized by default)
    user->exchanges[0] = exchange_create(EXCHANGE_BINANCE, "", "");
    user->exchanges[1] = exchange_create(EXCHANGE_KRAKEN, "", "");
    user->exchanges[2] = exchange_create(EXCHANGE_COINBASE, "", "");
    user->exchanges[3] = exchange_create(EXCHANGE_KUCOIN, "", "");
    user->exchanges[4] = exchange_create(EXCHANGE_BYBIT, "", "");
    user->exchanges[5] = exchange_create(EXCHANGE_OKX, "", "");
    user->exchanges[6] = exchange_create(EXCHANGE_GATEIO, "", "");
    user->exchanges[7] = exchange_create(EXCHANGE_HTX, "", "");
    user->exchanges[8] = exchange_create(EXCHANGE_BITSTAMP, "", "");
    user->exchanges[9] = exchange_create(EXCHANGE_BITFINEX, "", "");
    
    user->exchange_count = 10;
    
    // Load persisted keys from database
    for (int i = 0; i < user->exchange_count; i++) {
        char key[128] = {0}, secret[128] = {0};
        if (user_auth_get_exchange_keys(user->id, user->exchanges[i]->name, key, secret)) {
            exchange_update_keys(user->exchanges[i], key, secret);
            user->exchanges[i]->initialized = true;
            LOG_INFO("[%s] Restored API keys for %s", user->id, user->exchanges[i]->name);
        }
    }
    
    // Engine will filter out uninitialized exchanges during scan
    user->engine = arbitrage_engine_create(user->exchanges, user->exchange_count, MIN_PROFIT, MAX_POS_SIZE);
    
    pthread_mutex_init(&user->lock, NULL);
    mgr->users[mgr->user_count++] = user;
    pthread_mutex_unlock(&mgr->lock);
    
    LOG_INFO("User account provisioned: %s", id);
    return user;
}

UserAccount* user_manager_get_user(UserManager *mgr, const char *id) {
    if (!mgr || !id) return NULL;
    pthread_mutex_lock(&mgr->lock);
    for (int i = 0; i < mgr->user_count; i++) {
        if (strcmp(mgr->users[i]->id, id) == 0) {
            pthread_mutex_unlock(&mgr->lock);
            return mgr->users[i];
        }
    }
    pthread_mutex_unlock(&mgr->lock);
    return NULL;
}

void user_manager_remove_user(UserManager *mgr, const char *id) {
    (void)mgr; (void)id;
}
