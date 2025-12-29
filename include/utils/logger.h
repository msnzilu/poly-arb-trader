#ifndef LOGGER_H
#define LOGGER_H

#include "core/config.h"
#include <stdio.h>
#include <time.h>

// Log levels
typedef enum {
    LOG_DEBUG,
    LOG_INFO,
    LOG_WARNING,
    LOG_ERROR
} LogLevel;

// Initialize logger
int logger_init(const char *log_file);

// Log functions
void log_message(LogLevel level, const char *format, ...);
void logger_close(void);

// Convenience macros
#define LOG_DEBUG(...) log_message(LOG_DEBUG, __VA_ARGS__)
#define LOG_INFO(...) log_message(LOG_INFO, __VA_ARGS__)
#define LOG_WARN(...) log_message(LOG_WARNING, __VA_ARGS__)
#define LOG_ERROR(...) log_message(LOG_ERROR, __VA_ARGS__)

#endif // LOGGER_H
