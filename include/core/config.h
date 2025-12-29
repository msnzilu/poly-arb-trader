#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>

#define MAX_EXCHANGES 10
#define MAX_SYMBOLS 10
#define MAX_USERS 10
#define DASHBOARD_PORT 8080
#define LOG_FILE "bot.log"
#define ORDER_BOOK_DEPTH 20

// Default trade parameters
#define DEFAULT_MIN_PROFIT_THRESHOLD 0.005 // 0.5%
#define DEFAULT_MAX_POSITION_SIZE 100.0   // $100

// Global config variables
extern bool PAPER_TRADING;
extern double MIN_PROFIT;
extern double MAX_POS_SIZE;
extern int WEB_PORT;
extern char DASHBOARD_USER[64];
extern char DASHBOARD_PASS[64];

// Exchange specific config
typedef struct {
    char key[128];
    char secret[128];
} ExchangeConfig;

extern ExchangeConfig EX_CONFIGS[MAX_EXCHANGES];

void config_load_env(void);

#endif // CONFIG_H
