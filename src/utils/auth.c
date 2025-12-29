#include "utils/auth.h"
#include "utils/logger.h"
#include <openssl/hmac.h>
#include <openssl/evp.h>
#include <openssl/sha.h>
#include <openssl/buffer.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// Helper for base64 decoding
int base64_decode(const char* input, unsigned char** output, size_t* output_len) {
    BIO *bio, *b64;
    size_t decode_len = strlen(input);
    *output = (unsigned char*)malloc(decode_len);
    
    bio = BIO_new_mem_buf(input, -1);
    b64 = BIO_new(BIO_f_base64());
    BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
    bio = BIO_push(b64, bio);
    
    *output_len = BIO_read(bio, *output, decode_len);
    BIO_free_all(bio);
    return (*output_len > 0) ? 0 : -1;
}

// Helper for base64 encoding
char* base64_encode(const unsigned char* input, size_t input_len) {
    BIO *bio, *b64;
    BUF_MEM *bufferPtr;
    
    b64 = BIO_new(BIO_f_base64());
    BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
    bio = BIO_new(BIO_s_mem());
    bio = BIO_push(b64, bio);
    
    BIO_write(bio, input, input_len);
    BIO_flush(bio);
    BIO_get_mem_ptr(bio, &bufferPtr);
    
    char* output = (char*)malloc(bufferPtr->length + 1);
    memcpy(output, bufferPtr->data, bufferPtr->length);
    output[bufferPtr->length] = '\0';
    
    BIO_free_all(bio);
    return output;
}

char* hmac_sha256(const char *key, const char *data) {
    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int len;
    
    HMAC(EVP_sha256(), key, strlen(key),
         (unsigned char*)data, strlen(data), digest, &len);
    
    // Convert to hex string
    char *hex = malloc(65);
    if (!hex) return NULL;
    
    for (unsigned int i = 0; i < len; i++) {
        sprintf(&hex[i*2], "%02x", digest[i]);
    }
    hex[64] = '\0';
    
    return hex;
}

char* binance_sign_request(const char *secret, const char *query_string) {
    return hmac_sha256(secret, query_string);
}

char* kraken_sign_request(const char *secret, const char *path, 
                         const char *nonce, const char *postdata) {
    // 1. SHA256(nonce + postdata)
    size_t nonce_len = strlen(nonce);
    size_t post_len = strlen(postdata);
    unsigned char *message = malloc(nonce_len + post_len);
    if (!message) return NULL;
    
    memcpy(message, nonce, nonce_len);
    memcpy(message + nonce_len, postdata, post_len);
    
    unsigned char sha256_digest[SHA256_DIGEST_LENGTH];
    SHA256(message, nonce_len + post_len, sha256_digest);
    free(message);
    
    // 2. HMAC-SHA512(path + sha256_digest, base64_decoded_secret)
    unsigned char *decoded_secret = NULL;
    size_t decoded_secret_len = 0;
    if (base64_decode(secret, &decoded_secret, &decoded_secret_len) != 0) {
        LOG_ERROR("Failed to decode Kraken API secret");
        return NULL;
    }
    
    size_t path_len = strlen(path);
    size_t hmac_input_len = path_len + SHA256_DIGEST_LENGTH;
    unsigned char *hmac_input = malloc(hmac_input_len);
    if (!hmac_input) {
        free(decoded_secret);
        return NULL;
    }
    
    memcpy(hmac_input, path, path_len);
    memcpy(hmac_input + path_len, sha256_digest, SHA256_DIGEST_LENGTH);
    
    unsigned char hmac_output[EVP_MAX_MD_SIZE];
    unsigned int hmac_len;
    HMAC(EVP_sha512(), decoded_secret, decoded_secret_len,
         hmac_input, hmac_input_len, hmac_output, &hmac_len);
    
    free(decoded_secret);
    free(hmac_input);
    
    // 3. Base64 encode the result
    return base64_encode(hmac_output, hmac_len);
}
