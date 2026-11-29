#include "syscall_stats.h"
#include "syscall_table.h"
#include "net_inspect.h"
#include <stdio.h>

static unsigned long counts[MAX_SYSCALLS];

void syscall_stats_init(void) {
    for (int i = 0; i < MAX_SYSCALLS; i++) {
        counts[i] = 0;
    }
}

void syscall_stats_record(long syscall) {
    if (syscall >= 0 && syscall < MAX_SYSCALLS) {
        counts[syscall]++;
    }
}

int syscall_stats_write_report(const char *path) {
    FILE *fp = fopen(path, "w");

    if (fp == NULL) {
        return -1;
    }

    fprintf(fp, "System Call Summary:\n");
    fprintf(fp, "====================\n");

    for (int i = 0; i < MAX_SYSCALLS; i++) {
        if (counts[i] > 0) {
            fprintf(fp, "%s (%d): %lu\n", get_syscall_name(i), i, counts[i]);
        }
    }

    fprintf(fp, "\nConnection Summary:\n");
    fprintf(fp, "===================\n");
    net_inspect_write_connections(fp);
    fprintf(fp, "\nCaptured Data Summary:\n");
    fprintf(fp, "======================\n");
    net_inspect_write_captured_data(fp);
    fclose(fp);
    return 0;
}