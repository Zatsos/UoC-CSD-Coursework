#include "log.h"

#include <stdio.h>
#include <stdarg.h>
#include <time.h>

static void timestamp(char *buf, size_t size) {
    time_t now = time(NULL);
    struct tm tm_now;

    localtime_r(&now, &tm_now);
    strftime(buf, size, "%d-%b-%y %H:%M:%S", &tm_now);
}

static void log_msg(const char *level, const char *fmt, va_list args) {
    char ts[64];

    timestamp(ts, sizeof(ts));
    fprintf(stdout, "[%s] [%s] ", level, ts);
    vfprintf(stdout, fmt, args);
    fprintf(stdout, "\n");
}

void log_info(const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    log_msg("INFO", fmt, args);
    va_end(args);
}

void log_error(const char *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    log_msg("ERROR", fmt, args);
    va_end(args);
}