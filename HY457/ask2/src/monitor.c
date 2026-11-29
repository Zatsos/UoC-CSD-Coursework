#include "monitor.h"
#include "log.h"
#include "syscall_table.h"
#include "syscall_stats.h"
#include "net_inspect.h"

#include <sys/ptrace.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/user.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>

int monitor_executable(const char *path) {
    pid_t pid;

    log_info("Application Started with argument '%s'", path);
    log_info("Initialized data structures");

    syscall_stats_init();
    net_inspect_init();

    pid = fork();

    if (pid == 0) {
        ptrace(PTRACE_TRACEME, 0, NULL, NULL);
        execl(path, path, NULL);

        perror("exec failed");
        exit(1);
    } else if (pid > 0) {
        int status;
        struct user_regs_struct regs;
        int in_syscall = 0;

        log_info("Running...");

        waitpid(pid, &status, 0);
        ptrace(PTRACE_SYSCALL, pid, NULL, NULL);

        while (1) {
            waitpid(pid, &status, 0);

            if (WIFEXITED(status)) {
                break;
            }

            ptrace(PTRACE_GETREGS, pid, NULL, &regs);

            if (!in_syscall) {
                long syscall = regs.orig_rax;

                if (syscall >= 0) {
                    printf("%s (%ld)\n", get_syscall_name(syscall), syscall);
                    syscall_stats_record(syscall);

                    if (syscall == 42) {
                        inspect_connect_syscall(pid, &regs);
                    }

                    if (syscall == 44) {
                        inspect_sendto_syscall(pid, &regs);
                    }
                }

                in_syscall = 1;
            } else {
                in_syscall = 0;
            }

            ptrace(PTRACE_SYSCALL, pid, NULL, NULL);
        }

        log_info("Subprocess exited");

        if (syscall_stats_write_report("output/report.txt") == 0) {
            log_info("Stored report to 'output/report.txt'");
        } else {
            log_error("Failed to store report to 'output/report.txt'");
        }
    } else {
        perror("fork failed");
        return 1;
    }

    return 0;
}