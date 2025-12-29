#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include <stddef.h>

// HTTP response structure
typedef struct {
    char *data;
    size_t size;
    long status_code;
} HttpResponse;

// HTTP client operations
HttpResponse* http_get(const char *url, const char *headers[], int header_count);
HttpResponse* http_post(const char *url, const char *data, const char *headers[], int header_count);
void http_response_free(HttpResponse *response);

#endif // HTTP_CLIENT_H
