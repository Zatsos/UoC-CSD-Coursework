#include "syscall_table.h"

const char *get_syscall_name(long syscall) {
    switch (syscall) {
        case 0: return "read";
        case 1: return "write";
        case 2: return "open";
        case 3: return "close";
        case 9: return "mmap";
        case 12: return "brk";
        case 17: return "pread64";
        case 21: return "access";
        case 39: return "getpid";
        case 42: return "connect";
        case 44: return "sendto";
        case 57: return "fork";
        case 59: return "execve";
        case 158: return "arch_prctl";
        case 231: return "exit_group";
        case 257: return "openat";
        case 262: return "newfstatat";
        case 10: return "mprotect";
        case 11: return "munmap";
        case 16: return "ioctl";
        case 218: return "set_tid_address";
        case 273: return "set_robust_list";
        case 302: return "prlimit64";
        case 318: return "getrandom";
        case 334: return "rseq";
        case 41: return "socket";
        default: return "unknown";
    }
}