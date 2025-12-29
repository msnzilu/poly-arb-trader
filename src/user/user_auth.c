#include "user/user_auth.h"
#include "utils/logger.h"
#include <stdio.h>
#include <string.h>
#include <sqlite3.h>

#include <pthread.h>
static sqlite3 *db = NULL;
static pthread_mutex_t db_lock = PTHREAD_MUTEX_INITIALIZER;

int user_auth_init_db(const char *db_path) {
    int rc = sqlite3_open(db_path, &db);
    if (rc != SQLITE_OK) {
        LOG_ERROR("Cannot open database: %s", sqlite3_errmsg(db));
        return -1;
    }

    const char *sql = "CREATE TABLE IF NOT EXISTS users ("
                      "username TEXT PRIMARY KEY, "
                      "password TEXT NOT NULL, "
                      "is_admin INTEGER DEFAULT 0, "
                      "created_at DATETIME DEFAULT CURRENT_TIMESTAMP);"
                      "CREATE TABLE IF NOT EXISTS user_exchanges ("
                      "username TEXT, "
                      "exchange_name TEXT, "
                      "api_key TEXT, "
                      "api_secret TEXT, "
                      "PRIMARY KEY (username, exchange_name), "
                      "FOREIGN KEY (username) REFERENCES users(username));";

    char *err_msg = NULL;
    rc = sqlite3_exec(db, sql, 0, 0, &err_msg);
    if (rc != SQLITE_OK) {
        LOG_ERROR("SQL error: %s", err_msg);
        sqlite3_free(err_msg);
        return -1;
    }

    LOG_INFO("Authentication database initialized: %s", db_path);
    return 0;
}

bool user_auth_register(const char *username, const char *password, bool is_admin) {
    if (!db || !username || !password) return false;

    pthread_mutex_lock(&db_lock);
    const char *sql = "INSERT INTO users (username, password, is_admin) VALUES (?, ?, ?);";
    sqlite3_stmt *stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        pthread_mutex_unlock(&db_lock);
        return false;
    }
    
    sqlite3_bind_text(stmt, 1, username, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, password, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 3, is_admin ? 1 : 0);
    
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    if (rc == SQLITE_DONE) {
        LOG_INFO("User registered: %s (Admin: %s)", username, is_admin ? "YES" : "NO");
        pthread_mutex_unlock(&db_lock);
        return true;
    }
    
    LOG_ERROR("Registration failed for %s: %s", username, sqlite3_errmsg(db));
    pthread_mutex_unlock(&db_lock);
    return false;
}

bool user_auth_is_admin(const char *username) {
    if (!db || !username) return false;

    pthread_mutex_lock(&db_lock);
    const char *sql = "SELECT is_admin FROM users WHERE username = ?;";
    sqlite3_stmt *stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        pthread_mutex_unlock(&db_lock);
        return false;
    }
    
    sqlite3_bind_text(stmt, 1, username, -1, SQLITE_STATIC);
    
    bool is_admin = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        is_admin = (sqlite3_column_int(stmt, 0) != 0);
    }
    
    sqlite3_finalize(stmt);
    pthread_mutex_unlock(&db_lock);
    return is_admin;
}

bool user_auth_verify(const char *username, const char *password) {
    if (!db || !username || !password) return false;

    pthread_mutex_lock(&db_lock);
    const char *sql = "SELECT password FROM users WHERE username = ?;";
    sqlite3_stmt *stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        pthread_mutex_unlock(&db_lock);
        return false;
    }
    
    sqlite3_bind_text(stmt, 1, username, -1, SQLITE_STATIC);
    
    bool verified = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *db_pass = (const char*)sqlite3_column_text(stmt, 0);
        if (db_pass && strcmp(db_pass, password) == 0) {
            verified = true;
        }
    }
    
    sqlite3_finalize(stmt);
    pthread_mutex_unlock(&db_lock);
    return verified;
}

bool user_auth_exists(const char *username) {
    if (!db || !username) return false;

    pthread_mutex_lock(&db_lock);
    const char *sql = "SELECT 1 FROM users WHERE username = ?;";
    sqlite3_stmt *stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        pthread_mutex_unlock(&db_lock);
        return false;
    }
    
    sqlite3_bind_text(stmt, 1, username, -1, SQLITE_STATIC);
    
    bool exists = (sqlite3_step(stmt) == SQLITE_ROW);
    sqlite3_finalize(stmt);
    pthread_mutex_unlock(&db_lock);
    return exists;
}

int user_auth_get_all_users(UserListEntry *users, int max_users) {
    if (!db || !users) return 0;

    const char *sql = "SELECT username, is_admin, created_at FROM users ORDER BY created_at DESC;";
    sqlite3_stmt *stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return 0;
    
    int count = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW && count < max_users) {
        const char *user = (const char*)sqlite3_column_text(stmt, 0);
        int admin = sqlite3_column_int(stmt, 1);
        const char *created = (const char*)sqlite3_column_text(stmt, 2);
        
        if (user) strncpy(users[count].username, user, 63);
        users[count].is_admin = (admin != 0);
        if (created) strncpy(users[count].created_at, created, 31);
        
        count++;
    }
    
    sqlite3_finalize(stmt);
    return count;
}

bool user_auth_delete_user(const char *username) {
    if (!db || !username) return false;

    const char *sql = "DELETE FROM users WHERE username = ?;";
    sqlite3_stmt *stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return false;
    
    sqlite3_bind_text(stmt, 1, username, -1, SQLITE_STATIC);
    
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    if (rc == SQLITE_DONE) {
        LOG_INFO("Administrator deleted user: %s", username);
        return true;
    }
    
    return false;
}
bool user_auth_set_admin(const char *username, bool is_admin) {
    if (!db || !username) return false;

    const char *sql = "UPDATE users SET is_admin = ? WHERE username = ?;";
    sqlite3_stmt *stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return false;
    
    sqlite3_bind_int(stmt, 1, is_admin ? 1 : 0);
    sqlite3_bind_text(stmt, 2, username, -1, SQLITE_STATIC);
    
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    if (rc == SQLITE_DONE) {
        LOG_INFO("Administrator status updated for user: %s (Admin: %s)", username, is_admin ? "YES" : "NO");
        return true;
    }
    
    return false;
}

bool user_auth_save_exchange_keys(const char *username, const char *exchange, const char *key, const char *secret) {
    if (!db || !username || !exchange || !key || !secret) return false;

    const char *sql = "INSERT INTO user_exchanges (username, exchange_name, api_key, api_secret) "
                      "VALUES (?, ?, ?, ?) "
                      "ON CONFLICT(username, exchange_name) DO UPDATE SET "
                      "api_key=excluded.api_key, api_secret=excluded.api_secret;";
    sqlite3_stmt *stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) return false;
    
    sqlite3_bind_text(stmt, 1, username, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, exchange, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, key, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, secret, -1, SQLITE_STATIC);
    
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    return (rc == SQLITE_DONE);
}

bool user_auth_get_exchange_keys(const char *username, const char *exchange, char *key_buf, char *secret_buf) {
    if (!db || !username || !exchange || !key_buf || !secret_buf) return false;

    pthread_mutex_lock(&db_lock);
    const char *sql = "SELECT api_key, api_secret FROM user_exchanges WHERE username = ? AND exchange_name = ?;";
    sqlite3_stmt *stmt;
    
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        pthread_mutex_unlock(&db_lock);
        return false;
    }
    
    sqlite3_bind_text(stmt, 1, username, -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, exchange, -1, SQLITE_STATIC);
    
    bool found = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *key = (const char*)sqlite3_column_text(stmt, 0);
        const char *secret = (const char*)sqlite3_column_text(stmt, 1);
        if (key) strcpy(key_buf, key);
        if (secret) strcpy(secret_buf, secret);
        found = true;
    }
    
    sqlite3_finalize(stmt);
    pthread_mutex_unlock(&db_lock);
    return found;
}
