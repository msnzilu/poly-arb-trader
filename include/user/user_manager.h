#ifndef USER_MANAGER_H
#define USER_MANAGER_H

#include "exchange/exchange.h"
#include "engine/arbitrage.h"
#include <pthread.h>

#define MAX_USERS 10

typedef struct {
    char id[64];
    Exchange *exchanges[MAX_EXCHANGES];
    int exchange_count;
    ArbitrageEngine *engine;
    
    // User stats
    int total_scans;
    int opportunities_found;
    int opportunities_executed;
    double total_profit;
    char status[64];
    
    // Trade history
    TradeRecord history[50];
    int history_count;
    
    pthread_mutex_t lock;
} UserAccount;

typedef struct {
    UserAccount *users[MAX_USERS];
    int user_count;
    pthread_mutex_t lock;
} UserManager;

UserManager* user_manager_create(void);
void user_manager_destroy(UserManager *mgr);

UserAccount* user_manager_add_user(UserManager *mgr, const char *id);
UserAccount* user_manager_get_user(UserManager *mgr, const char *id);
void user_manager_remove_user(UserManager *mgr, const char *id);

#endif // USER_MANAGER_H
