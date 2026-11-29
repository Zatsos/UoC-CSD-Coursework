#include "monitor.h"
#include "report.h"
#include "net_inspect.h"

#include <stdio.h>
#include <string.h>

static void usage(const char *prog) {
    fprintf(stderr,
        "Usage:\n"
        "  %s --monitor <executable>\n"
        "  %s --resolve <report.txt>\n"
        "  %s --analyze <traffic.pcap> <source-ip>\n",
        prog, prog, prog
    );
}

int main(int argc, char **argv) {
    if (argc < 3) {
        usage(argv[0]);
        return 1;
    }

    if (strcmp(argv[1], "--monitor") == 0) {
        if (argc != 3) {
            usage(argv[0]);
            return 1;
        }

        return monitor_executable(argv[2]);
    }

    if (strcmp(argv[1], "--resolve") == 0) {
        if (argc != 3) {
            usage(argv[0]);
            return 1;
        }

        return resolve_report(argv[2]);
    }

    if (strcmp(argv[1], "--analyze") == 0) {
        if (argc != 4) {
            usage(argv[0]);
            return 1;
        }

        return analyze_pcap_file(argv[2], argv[3]);
    }

    usage(argv[0]);
    return 1;
}