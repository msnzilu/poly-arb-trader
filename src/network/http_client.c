#include "network/http_client.h"
#include "utils/logger.h"
#include <curl/curl.h>
#include <stdlib.h>
#include <string.h>

// Callback for writing response data
static size_t write_callback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t realsize = size * nmemb;
    HttpResponse *resp = (HttpResponse *)userp;
    
    char *ptr = realloc(resp->data, resp->size + realsize + 1);
    if (!ptr) {
        LOG_ERROR("Failed to allocate memory for HTTP response");
        return 0;
    }
    
    resp->data = ptr;
    memcpy(&(resp->data[resp->size]), contents, realsize);
    resp->size += realsize;
    resp->data[resp->size] = 0;
    
    return realsize;
}

HttpResponse* http_get(const char *url, const char *headers[], int header_count) {
    CURL *curl = curl_easy_init();
    if (!curl) {
        LOG_ERROR("Failed to initialize CURL");
        return NULL;
    }
    
    HttpResponse *response = calloc(1, sizeof(HttpResponse));
    if (!response) {
        curl_easy_cleanup(curl);
        return NULL;
    }
    
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 2L);
    
    // Add headers
    struct curl_slist *header_list = NULL;
    for (int i = 0; i < header_count; i++) {
        header_list = curl_slist_append(header_list, headers[i]);
    }
    if (header_list) {
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, header_list);
    }
    
    CURLcode res = curl_easy_perform(curl);
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response->status_code);
    
    if (res != CURLE_OK) {
        LOG_ERROR("HTTP GET failed: %s", curl_easy_strerror(res));
        http_response_free(response);
        response = NULL;
    }
    
    curl_slist_free_all(header_list);
    curl_easy_cleanup(curl);
    
    return response;
}

HttpResponse* http_post(const char *url, const char *data, const char *headers[], int header_count) {
    CURL *curl = curl_easy_init();
    if (!curl) {
        LOG_ERROR("Failed to initialize CURL");
        return NULL;
    }
    
    HttpResponse *response = calloc(1, sizeof(HttpResponse));
    if (!response) {
        curl_easy_cleanup(curl);
        return NULL;
    }
    
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, data);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 2L);
    
    // Add headers
    struct curl_slist *header_list = NULL;
    for (int i = 0; i < header_count; i++) {
        header_list = curl_slist_append(header_list, headers[i]);
    }
    if (header_list) {
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, header_list);
    }
    
    CURLcode res = curl_easy_perform(curl);
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response->status_code);
    
    if (res != CURLE_OK) {
        LOG_ERROR("HTTP POST failed: %s", curl_easy_strerror(res));
        http_response_free(response);
        response = NULL;
    }
    
    curl_slist_free_all(header_list);
    curl_easy_cleanup(curl);
    
    return response;
}

void http_response_free(HttpResponse *response) {
    if (response) {
        if (response->data) {
            free(response->data);
        }
        free(response);
    }
}
