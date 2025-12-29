#ifndef USER_AUTH_H
#define USER_AUTH_H

#include <stdbool.h>
#include <sqlite3.h>

typedef struct {
    char username[64];
    char password_hash[128];
    bool is_admin;
    char created_at[32];
} AuthUser;

int user_auth_init_db(const char *db_path);
bool user_auth_register(const char *username, const char *password, bool is_admin);
bool user_auth_verify(const char *username, const char *password);
bool user_auth_exists(const char *username);
bool user_auth_is_admin(const char *username);

typedef struct {
    char username[64];
    bool is_admin;
    char created_at[32];
} UserListEntry;

int user_auth_get_all_users(UserListEntry *users, int max_users);
bool user_auth_delete_user(const char *username);
bool user_auth_set_admin(const char *username, bool is_admin);

// Exchange persistence
bool user_auth_save_exchange_keys(const char *username, const char *exchange, const char *key, const char *secret);
bool user_auth_get_exchange_keys(const char *username, const char *exchange, char *key_buf, char *secret_buf);

#endif // USER_AUTH_H
