#ifndef WEBSOCKET_H
#define WEBSOCKET_H

#include "engine/orderbook.h"
#include <libwebsockets.h>
#include <stdbool.h>

#define WS_BUFFER_SIZE 65536
#define WS_MAX_RECONNECT_ATTEMPTS 5

// WebSocket connection state
typedef enum {
    WS_STATE_DISCONNECTED,
    WS_STATE_CONNECTING,
    WS_STATE_CONNECTED,
    WS_STATE_ERROR
} WSState;

// WebSocket session data
typedef struct WSSession {
    struct lws *wsi;
    char *url;
    char *path;
    int port;
    bool use_ssl;
    
    WSState state;
    int reconnect_attempts;
    
    // Buffer for incoming data
    char buffer[WS_BUFFER_SIZE];
    size_t buffer_len;
    
    // Order book to update
    OrderBook *orderbook;
    
    // Callback for processing messages
    void (*message_callback)(const char *data, size_t len, void *user_data);
    void (*connect_callback)(struct WSSession *session);
    void *user_data;
    
} WSSession;

// WebSocket context (manages all connections)
typedef struct {
    struct lws_context *context;
    WSSession *sessions[10];
    int session_count;
    
    bool running;
    pthread_t thread;
    
} WSContext;

// WebSocket operations
WSContext* ws_context_create(void);
void ws_context_destroy(WSContext *ctx);
int ws_context_start(WSContext *ctx);
void ws_context_stop(WSContext *ctx);

WSSession* ws_session_create(const char *url, const char *path, 
                             void (*callback)(const char*, size_t, void*),
                             void *user_data);
void ws_session_destroy(WSSession *session);
int ws_session_connect(WSContext *ctx, WSSession *session);
int ws_session_send(WSSession *session, const char *data, size_t len);

#endif // WEBSOCKET_H
