#define _GNU_SOURCE

#include "file_monitor.h"
#include "hash.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include <unistd.h>
#include <time.h>
#include <netdb.h>
#include <errno.h>

#define LOG_PATH "logger.report.txt"
#define HASH_LEN 65

static FILE *(*real_fopen)(const char *path, const char *mode) = NULL;
static size_t (*real_fwrite)(const void *ptr, size_t size, size_t nmemb, FILE *stream) = NULL;
static int (*real_getaddrinfo)(const char *node, const char *service,
                               const struct addrinfo *hints,
                               struct addrinfo **res) = NULL;

static int inside_logger = 0;

typedef struct {
    FILE *fp;
    char path[512];
} tracked_file_t;

#define MAX_TRACKED 256
static tracked_file_t tracked[MAX_TRACKED];

static void init_real_functions(void) {
    if (real_fopen == NULL) {
        real_fopen = dlsym(RTLD_NEXT, "fopen");
    }

    if (real_fwrite == NULL) {
        real_fwrite = dlsym(RTLD_NEXT, "fwrite");
    }

    if (real_getaddrinfo == NULL) {
        real_getaddrinfo = dlsym(RTLD_NEXT, "getaddrinfo");
    }
}

static void current_timestamp(char *buf, size_t size) {
    time_t now = time(NULL);
    struct tm tm_now;

    localtime_r(&now, &tm_now);
    strftime(buf, size, "%Y-%m-%d %H:%M:%S", &tm_now);
}

void logger_write_header_once(void) {
    FILE *fp;

    init_real_functions();

    if (inside_logger) {
        return;
    }

    inside_logger = 1;

    fp = real_fopen(LOG_PATH, "a");
    if (fp != NULL) {
        static int written = 0;

        if (!written) {
            fprintf(fp, "UID file_name timestamp Action Denied Hash\n");
            fprintf(fp, "==========================================================================\n");
            written = 1;
        }

        fclose(fp);
    }

    inside_logger = 0;
}

static void log_file_event(const char *path, const char *action, int denied) {
    FILE *fp;
    char ts[64];
    char hash[HASH_LEN];

    init_real_functions();

    if (inside_logger) {
        return;
    }

    inside_logger = 1;

    current_timestamp(ts, sizeof(ts));

    if (path != NULL && !denied) {
        sha256_file(path, hash, sizeof(hash));
    } else {
        snprintf(hash, sizeof(hash), "-");
    }

    fp = real_fopen(LOG_PATH, "a");
    if (fp != NULL) {
        fprintf(fp, "%u %s %s %s %d %s\n",
                getuid(),
                path != NULL ? path : "-",
                ts,
                action,
                denied,
                hash);
        fclose(fp);
    }

    inside_logger = 0;
}

static void log_dns_event(const char *node) {
    FILE *fp;
    char ts[64];

    init_real_functions();

    if (inside_logger) {
        return;
    }

    inside_logger = 1;

    current_timestamp(ts, sizeof(ts));

    fp = real_fopen(LOG_PATH, "a");
    if (fp != NULL) {
        fprintf(fp, "\nNetwork Traffic\n");
        fprintf(fp, "===============\n");
        fprintf(fp, "[%s] %s\n", ts, node != NULL ? node : "-");
        fclose(fp);
    }

    inside_logger = 0;
}

static void track_file(FILE *fp, const char *path) {
    if (fp == NULL || path == NULL) {
        return;
    }

    for (int i = 0; i < MAX_TRACKED; i++) {
        if (tracked[i].fp == NULL) {
            tracked[i].fp = fp;
            snprintf(tracked[i].path, sizeof(tracked[i].path), "%s", path);
            return;
        }
    }
}

static const char *path_from_stream(FILE *fp) {
    for (int i = 0; i < MAX_TRACKED; i++) {
        if (tracked[i].fp == fp) {
            return tracked[i].path;
        }
    }

    return "-";
}

FILE *fopen(const char *path, const char *mode) {
    FILE *ret;
    int denied;

    init_real_functions();
    logger_write_header_once();

    ret = real_fopen(path, mode);
    denied = (ret == NULL);

    log_file_event(path, "open", denied);

    if (ret != NULL) {
        track_file(ret, path);
    }

    return ret;
}

size_t fwrite(const void *ptr, size_t size, size_t nmemb, FILE *stream) {
    size_t ret;
    const char *path;
    int denied;

    init_real_functions();

    ret = real_fwrite(ptr, size, nmemb, stream);
    denied = (ret < nmemb);

    path = path_from_stream(stream);

    fflush(stream);
    log_file_event(path, "write", denied);

    return ret;
}

int getaddrinfo(const char *node, const char *service,
                const struct addrinfo *hints,
                struct addrinfo **res) {
    init_real_functions();

    log_dns_event(node);

    return real_getaddrinfo(node, service, hints, res);
}