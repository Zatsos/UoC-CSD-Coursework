#include "report.h"
#include "log.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>

#define MAX_LINE 512
#define MAX_IPS 256
#define MAX_IP_LEN 64

static int is_ipv4_char(int c) {
    return isdigit(c) || c == '.';
}

static int ip_exists(char ips[MAX_IPS][MAX_IP_LEN], int count, const char *ip) {
    for (int i = 0; i < count; i++) {
        if (strcmp(ips[i], ip) == 0) {
            return 1;
        }
    }

    return 0;
}

static int extract_ips_from_report(const char *path, char ips[MAX_IPS][MAX_IP_LEN]) {
    FILE *fp;
    char line[MAX_LINE];
    int count = 0;

    fp = fopen(path, "r");
    if (fp == NULL) {
        log_error("Could not open report file '%s'", path);
        return -1;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        char candidate[MAX_IP_LEN];
        size_t len = strlen(line);

        for (size_t i = 0; i < len; i++) {
            if (!isdigit((unsigned char)line[i])) {
                continue;
            }

            size_t j = i;
            size_t k = 0;

            while (j < len && is_ipv4_char((unsigned char)line[j]) && k < MAX_IP_LEN - 1) {
                candidate[k++] = line[j++];
            }

            candidate[k] = '\0';

            struct in_addr addr;
            if (inet_pton(AF_INET, candidate, &addr) == 1) {
                if (!ip_exists(ips, count, candidate) && count < MAX_IPS) {
                    snprintf(ips[count], MAX_IP_LEN, "%s", candidate);
                    count++;
                }
            }

            i = j;
        }
    }

    fclose(fp);
    return count;
}

static void resolve_ip(const char *ip) {
    struct sockaddr_in sa;
    char host[NI_MAXHOST];

    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;

    if (inet_pton(AF_INET, ip, &sa.sin_addr) != 1) {
        log_error("Invalid IPv4 address '%s'", ip);
        return;
    }

    int ret = getnameinfo(
        (struct sockaddr *)&sa,
        sizeof(sa),
        host,
        sizeof(host),
        NULL,
        0,
        NI_NAMEREQD
    );

    if (ret == 0) {
        log_info("Address %s corresponds to %s", ip, host);
    } else {
        log_info("Address %s lookup failed: %s", ip, gai_strerror(ret));
    }
}

int resolve_report(const char *report_path) {
    char ips[MAX_IPS][MAX_IP_LEN];
    int count;

    memset(ips, 0, sizeof(ips));

    log_info("Application Started with argument '%s'", report_path);
    log_info("Running...");

    count = extract_ips_from_report(report_path, ips);
    if (count < 0) {
        return 1;
    }

    log_info("Extracted %d IP addresses from '%s'", count, report_path);

    for (int i = 0; i < count; i++) {
        resolve_ip(ips[i]);
    }

    log_info("Exiting...");
    return 0;
}