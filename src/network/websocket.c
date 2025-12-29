#include "network/websocket.h"
#include "utils/logger.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// LibWebSockets callback
static int ws_callback(struct lws *wsi, enum lws_callback_reasons reason,
                      void *user, void *in, size_t len) {
    WSSession *session = (WSSession *)user;
    
    switch (reason) {
        case LWS_CALLBACK_CLIENT_ESTABLISHED:
            LOG_INFO("WebSocket connected: %s", session ? session->url : "unknown");
            if (session) {
                session->state = WS_STATE_CONNECTED;
                session->reconnect_attempts = 0;
                if (session->connect_callback) {
                    session->connect_callback(session);
                }
            }
            break;
            
        case LWS_CALLBACK_CLIENT_RECEIVE:
            if (session && in && len > 0) {
                // Accumulate data in buffer
                if (session->buffer_len + len < WS_BUFFER_SIZE) {
                    memcpy(session->buffer + session->buffer_len, in, len);
                    session->buffer_len += len;
                    
                    // Check if message is complete (ends with })
                    if (lws_is_final_fragment(wsi)) {
                        session->buffer[session->buffer_len] = '\0';
                        
                        // Call message callback
                        if (session->message_callback) {
                            session->message_callback(session->buffer, 
                                                     session->buffer_len,
                                                     session->user_data);
                        }
                        
                        // Reset buffer
                        session->buffer_len = 0;
                    }
                } else {
                    LOG_ERROR("WebSocket buffer overflow, resetting");
                    session->buffer_len = 0;
                }
            }
            break;
            
        case LWS_CALLBACK_CLIENT_CONNECTION_ERROR:
            LOG_ERROR("WebSocket connection error: %s", 
                     in ? (char *)in : "unknown");
            if (session) {
                session->state = WS_STATE_ERROR;
            }
            break;
            
        case LWS_CALLBACK_CLIENT_CLOSED:
            LOG_WARN("WebSocket closed");
            if (session) {
                session->state = WS_STATE_DISCONNECTED;
            }
            break;
            
        case LWS_CALLBACK_CLIENT_WRITEABLE:
            // Can send data here if needed
            break;
            
        default:
            break;
    }
    
    return 0;
}

// Protocol definition
static struct lws_protocols protocols[] = {
    {
        .name = "crypto-arbitrage",
        .callback = ws_callback,
        .per_session_data_size = 0,
        .rx_buffer_size = WS_BUFFER_SIZE,
        .id = 0,
        .user = NULL,
        .tx_packet_size = 0
    },
    { 
        .name = NULL,
        .callback = NULL,
        .per_session_data_size = 0,
        .rx_buffer_size = 0,
        .id = 0,
        .user = NULL,
        .tx_packet_size = 0
    }
};

WSContext* ws_context_create(void) {
    WSContext *ctx = calloc(1, sizeof(WSContext));
    if (!ctx) {
        LOG_ERROR("Failed to allocate WebSocket context");
        return NULL;
    }
    
    struct lws_context_creation_info info;
    memset(&info, 0, sizeof(info));
    
    info.port = CONTEXT_PORT_NO_LISTEN;
    info.protocols = protocols;
    info.gid = -1;
    info.uid = -1;
    info.options = LWS_SERVER_OPTION_DO_SSL_GLOBAL_INIT;
    
    ctx->context = lws_create_context(&info);
    if (!ctx->context) {
        LOG_ERROR("Failed to create WebSocket context");
        free(ctx);
        return NULL;
    }
    
    LOG_INFO("WebSocket context created");
    return ctx;
}

void ws_context_destroy(WSContext *ctx) {
    if (!ctx) return;
    
    if (ctx->context) {
        lws_context_destroy(ctx->context);
    }
    
    for (int i = 0; i < ctx->session_count; i++) {
        ws_session_destroy(ctx->sessions[i]);
    }
    
    free(ctx);
}

static void* ws_service_thread(void *arg) {
    WSContext *ctx = (WSContext *)arg;
    
    LOG_INFO("WebSocket service thread started");
    
    while (ctx->running) {
        lws_service(ctx->context, 50);  // 50ms timeout
    }
    
    LOG_INFO("WebSocket service thread stopped");
    return NULL;
}

int ws_context_start(WSContext *ctx) {
    if (!ctx) return -1;
    
    ctx->running = true;
    
    if (pthread_create(&ctx->thread, NULL, ws_service_thread, ctx) != 0) {
        LOG_ERROR("Failed to create WebSocket thread");
        ctx->running = false;
        return -1;
    }
    
    LOG_INFO("WebSocket service started");
    return 0;
}

void ws_context_stop(WSContext *ctx) {
    if (!ctx) return;
    
    ctx->running = false;
    
    if (ctx->thread) {
        pthread_join(ctx->thread, NULL);
    }
    
    LOG_INFO("WebSocket service stopped");
}

WSSession* ws_session_create(const char *url, const char *path,
                             void (*callback)(const char*, size_t, void*),
                             void *user_data) {
    WSSession *session = calloc(1, sizeof(WSSession));
    if (!session) {
        LOG_ERROR("Failed to allocate WebSocket session");
        return NULL;
    }
    
    session->url = strdup(url);
    session->path = strdup(path);
    session->message_callback = callback;
    session->connect_callback = NULL;
    session->user_data = user_data;
    session->state = WS_STATE_DISCONNECTED;
    
    // Parse URL to determine SSL and port
    if (strncmp(url, "wss://", 6) == 0) {
        session->use_ssl = true;
        session->port = 443;
    } else {
        session->use_ssl = false;
        session->port = 80;
    }
    
    LOG_INFO("WebSocket session created: %s%s", url, path);
    return session;
}

void ws_session_destroy(WSSession *session) {
    if (!session) return;
    
    if (session->url) free(session->url);
    if (session->path) free(session->path);
    free(session);
}

int ws_session_connect(WSContext *ctx, WSSession *session) {
    if (!ctx || !session) return -1;
    
    session->state = WS_STATE_CONNECTING;
    
    struct lws_client_connect_info ccinfo;
    memset(&ccinfo, 0, sizeof(ccinfo));
    
    // Extract hostname from URL
    char host[256];
    const char *url_start = session->url;
    if (strncmp(url_start, "wss://", 6) == 0) {
        url_start += 6;
    } else if (strncmp(url_start, "ws://", 5) == 0) {
        url_start += 5;
    }
    
    strncpy(host, url_start, sizeof(host) - 1);
    host[sizeof(host) - 1] = '\0';
    
    ccinfo.context = ctx->context;
    ccinfo.address = host;
    ccinfo.port = session->port;
    ccinfo.path = session->path;
    ccinfo.host = host;
    ccinfo.origin = host;
    ccinfo.protocol = protocols[0].name;
    ccinfo.userdata = session;
    
    if (session->use_ssl) {
        ccinfo.ssl_connection = LCCSCF_USE_SSL | 
                               LCCSCF_ALLOW_SELFSIGNED |
                               LCCSCF_SKIP_SERVER_CERT_HOSTNAME_CHECK;
    }
    
    session->wsi = lws_client_connect_via_info(&ccinfo);
    if (!session->wsi) {
        LOG_ERROR("Failed to initiate WebSocket connection");
        session->state = WS_STATE_ERROR;
        return -1;
    }
    
    // Add to context's session list
    if (ctx->session_count < 10) {
        ctx->sessions[ctx->session_count++] = session;
    }
    
    LOG_INFO("WebSocket connection initiated");
    return 0;
}

int ws_session_send(WSSession *session, const char *data, size_t len) {
    if (!session || !session->wsi || session->state != WS_STATE_CONNECTED) {
        return -1;
    }
    
    unsigned char buf[LWS_PRE + len];
    memcpy(&buf[LWS_PRE], data, len);
    
    int written = lws_write(session->wsi, &buf[LWS_PRE], len, LWS_WRITE_TEXT);
    if (written < 0) {
        LOG_ERROR("Failed to send WebSocket message");
        return -1;
    }
    
    return written;
}
