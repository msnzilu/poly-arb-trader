#ifndef AUTH_H
#define AUTH_H

#include <stddef.h>

// Generate HMAC SHA256 signature
char* hmac_sha256(const char *key, const char *data);

// Generate Binance signature
char* binance_sign_request(const char *secret, const char *query_string);
char* kraken_sign_request(const char *secret, const char *path, 
                         const char *nonce, const char *postdata);

// Helpers for base64
int base64_decode(const char* input, unsigned char** output, size_t* output_len);
char* base64_encode(const unsigned char* input, size_t input_len);

#endif // AUTH_H
