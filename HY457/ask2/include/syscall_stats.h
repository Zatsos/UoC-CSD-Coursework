#ifndef SYSCALL_STATS_H
#define SYSCALL_STATS_H

#define MAX_SYSCALLS 512

void syscall_stats_init(void);
void syscall_stats_record(long syscall);
int syscall_stats_write_report(const char *path);

#endif