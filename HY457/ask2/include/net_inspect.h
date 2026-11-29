#ifndef NET_INSPECT_H
#define NET_INSPECT_H

#include <stdio.h>
#include <sys/types.h>
#include <sys/user.h>

#define MAX_CONNECTIONS 256
#define MAX_CONNECTION_LEN 64

#define MAX_CAPTURED_DATA 256
#define MAX_CAPTURED_LEN 1024

int analyze_pcap_file(const char *pcap_path, const char *filter_ip);

void net_inspect_init(void);
void inspect_connect_syscall(pid_t pid, struct user_regs_struct *regs);
void inspect_sendto_syscall(pid_t pid, struct user_regs_struct *regs);

int net_inspect_write_connections(FILE *fp);
int net_inspect_write_captured_data(FILE *fp);

#endif