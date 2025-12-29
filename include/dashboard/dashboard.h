#ifndef DASHBOARD_H
#define DASHBOARD_H

#include "exchange/exchange.h"
#include "engine/arbitrage.h"
#include "user/user_manager.h"
#include <microhttpd.h>
#include <stdbool.h>

#define DASHBOARD_PORT 8080

typedef struct {
    struct MHD_Daemon *daemon;
    UserManager *user_mgr;
    
    pthread_mutex_t lock;
    bool running;
} Dashboard;

// Dashboard operations
Dashboard* dashboard_create(UserManager *user_mgr);
void dashboard_destroy(Dashboard *dash);
int dashboard_start(Dashboard *dash, int port);
void dashboard_stop(Dashboard *dash);

// Update statistics
void dashboard_update_stats(Dashboard *dash, UserAccount *user, int scans, int found, int executed, double profit);

// Utilities
enum MHD_Result serve_static_file(struct MHD_Connection *connection, const char *filename, const char *content_type);

#endif // DASHBOARD_H
