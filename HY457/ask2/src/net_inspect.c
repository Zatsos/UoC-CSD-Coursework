#include "net_inspect.h"
#include "log.h"

#include <sys/ptrace.h>
#include <sys/user.h>
#include <sys/types.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/tcp.h>
#include <netinet/udp.h>
#include <net/ethernet.h>
#include <sys/socket.h>

#include <pcap.h>

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>

#define MAX_HOSTS 256
#define MAX_PORTS 256

typedef struct {
    char ip[INET_ADDRSTRLEN];
    unsigned long packets;
    unsigned long bytes;
    int src_ports[MAX_PORTS];
    int src_port_count;
    int dst_ports[MAX_PORTS];
    int dst_port_count;
    int has_tcp;
    int has_udp;
} host_stat_t;

static char connections[MAX_CONNECTIONS][MAX_CONNECTION_LEN];
static int connection_count = 0;

static char captured_data[MAX_CAPTURED_DATA][MAX_CAPTURED_LEN];
static int captured_count = 0;

static host_stat_t hosts[MAX_HOSTS];
static int host_count = 0;

/* ===================== shared helpers ===================== */

static void add_unique_port(int *ports, int *count, int port) {
    for (int i = 0; i < *count; i++) {
        if (ports[i] == port) {
            return;
        }
    }

    if (*count < MAX_PORTS) {
        ports[*count] = port;
        (*count)++;
    }
}

static host_stat_t *get_host_stat(const char *ip) {
    for (int i = 0; i < host_count; i++) {
        if (strcmp(hosts[i].ip, ip) == 0) {
            return &hosts[i];
        }
    }

    if (host_count >= MAX_HOSTS) {
        return NULL;
    }

    memset(&hosts[host_count], 0, sizeof(hosts[host_count]));
    snprintf(hosts[host_count].ip, sizeof(hosts[host_count].ip), "%s", ip);

    host_count++;
    return &hosts[host_count - 1];
}

static void print_ports(const char *label, int *ports, int count) {
    printf("%s: ", label);

    if (count == 0) {
        printf("-\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        printf("%d", ports[i]);
        if (i + 1 < count) {
            printf(", ");
        }
    }

    printf("\n");
}

/* ===================== ptrace memory helpers ===================== */

static int read_tracee_memory(pid_t pid, unsigned long addr, void *buf, size_t len) {
    size_t copied = 0;
    unsigned char *out = buf;

    while (copied < len) {
        errno = 0;
        long word = ptrace(PTRACE_PEEKDATA, pid, addr + copied, NULL);

        if (word == -1 && errno != 0) {
            return -1;
        }

        size_t remaining = len - copied;
        size_t chunk = remaining < sizeof(long) ? remaining : sizeof(long);

        memcpy(out + copied, &word, chunk);
        copied += chunk;
    }

    return 0;
}

/* ===================== monitor connection storage ===================== */

static int connection_exists(const char *entry) {
    for (int i = 0; i < connection_count; i++) {
        if (strcmp(connections[i], entry) == 0) {
            return 1;
        }
    }

    return 0;
}

static void add_connection(const char *entry) {
    if (connection_count >= MAX_CONNECTIONS) {
        return;
    }

    if (connection_exists(entry)) {
        return;
    }

    snprintf(connections[connection_count], MAX_CONNECTION_LEN, "%s", entry);
    connection_count++;
}

static int looks_like_http_request(const char *buf) {
    return strncmp(buf, "GET ", 4) == 0 ||
           strncmp(buf, "POST ", 5) == 0 ||
           strncmp(buf, "HEAD ", 5) == 0 ||
           strncmp(buf, "PUT ", 4) == 0 ||
           strncmp(buf, "DELETE ", 7) == 0 ||
           strncmp(buf, "OPTIONS ", 8) == 0 ||
           strncmp(buf, "PATCH ", 6) == 0;
}

static void sanitize_text(char *buf) {
    for (size_t i = 0; buf[i] != '\0'; i++) {
        unsigned char c = (unsigned char)buf[i];

        if (c == '\r') {
            buf[i] = ' ';
        } else if (c != '\n' && c != '\t' && !isprint(c)) {
            buf[i] = '.';
        }
    }
}

static void add_captured_data(const char *data) {
    if (captured_count >= MAX_CAPTURED_DATA) {
        return;
    }

    snprintf(captured_data[captured_count], MAX_CAPTURED_LEN, "%s", data);
    captured_count++;
}

/* ===================== monitor API ===================== */

void net_inspect_init(void) {
    connection_count = 0;
    captured_count = 0;

    memset(connections, 0, sizeof(connections));
    memset(captured_data, 0, sizeof(captured_data));
}

void inspect_connect_syscall(pid_t pid, struct user_regs_struct *regs) {
    struct sockaddr_storage ss;
    struct sockaddr_in *addr4;
    char ip[INET_ADDRSTRLEN];
    char entry[MAX_CONNECTION_LEN];
    unsigned long sockaddr_ptr = regs->rsi;

    memset(&ss, 0, sizeof(ss));

    if (read_tracee_memory(pid, sockaddr_ptr, &ss, sizeof(ss)) != 0) {
        return;
    }

    if (ss.ss_family != AF_INET) {
        return;
    }

    addr4 = (struct sockaddr_in *)&ss;

    if (inet_ntop(AF_INET, &addr4->sin_addr, ip, sizeof(ip)) == NULL) {
        return;
    }

    snprintf(entry, sizeof(entry), "%s:%u", ip, ntohs(addr4->sin_port));
    add_connection(entry);

    log_info("Subprocess connected to %s", entry);
}

void inspect_sendto_syscall(pid_t pid, struct user_regs_struct *regs) {
    unsigned long buffer_ptr = regs->rsi;
    unsigned long length = regs->rdx;
    char buf[MAX_CAPTURED_LEN];

    if (length == 0) {
        return;
    }

    if (length >= MAX_CAPTURED_LEN) {
        length = MAX_CAPTURED_LEN - 1;
    }

    memset(buf, 0, sizeof(buf));

    if (read_tracee_memory(pid, buffer_ptr, buf, length) != 0) {
        return;
    }

    buf[length] = '\0';
    sanitize_text(buf);

    if (!looks_like_http_request(buf)) {
        return;
    }

    add_captured_data(buf);
    log_info("Subprocess sent HTTP request data");
}

int net_inspect_write_connections(FILE *fp) {
    if (fp == NULL) {
        return -1;
    }

    for (int i = 0; i < connection_count; i++) {
        fprintf(fp, "%s\n", connections[i]);
    }

    return 0;
}

int net_inspect_write_captured_data(FILE *fp) {
    if (fp == NULL) {
        return -1;
    }

    for (int i = 0; i < captured_count; i++) {
        fprintf(fp, "%s\n", captured_data[i]);
    }

    return 0;
}

/* ===================== pcap analyzer ===================== */

static void process_packet(
    const struct pcap_pkthdr *header,
    const unsigned char *packet,
    const char *filter_ip
) {
    const struct ether_header *eth;
    const struct ip *ip_hdr;
    char src_ip[INET_ADDRSTRLEN];
    char dst_ip[INET_ADDRSTRLEN];
    int ip_header_len;
    host_stat_t *host;

    if (header->caplen < sizeof(struct ether_header)) {
        return;
    }

    eth = (const struct ether_header *)packet;

    if (ntohs(eth->ether_type) != ETHERTYPE_IP) {
        return;
    }

    if (header->caplen < sizeof(struct ether_header) + sizeof(struct ip)) {
        return;
    }

    ip_hdr = (const struct ip *)(packet + sizeof(struct ether_header));

    if (ip_hdr->ip_v != 4) {
        return;
    }

    inet_ntop(AF_INET, &ip_hdr->ip_src, src_ip, sizeof(src_ip));
    inet_ntop(AF_INET, &ip_hdr->ip_dst, dst_ip, sizeof(dst_ip));

    if (strcmp(src_ip, filter_ip) != 0) {
        return;
    }

    ip_header_len = ip_hdr->ip_hl * 4;

    if (header->caplen < sizeof(struct ether_header) + (unsigned int)ip_header_len) {
        return;
    }

    host = get_host_stat(dst_ip);
    if (host == NULL) {
        return;
    }

    host->packets++;
    host->bytes += header->len;

    if (ip_hdr->ip_p == IPPROTO_TCP) {
        const struct tcphdr *tcp_hdr;

        if (header->caplen < sizeof(struct ether_header) + (unsigned int)ip_header_len + sizeof(struct tcphdr)) {
            return;
        }

        tcp_hdr = (const struct tcphdr *)(packet + sizeof(struct ether_header) + ip_header_len);

        add_unique_port(host->src_ports, &host->src_port_count, ntohs(tcp_hdr->th_sport));
        add_unique_port(host->dst_ports, &host->dst_port_count, ntohs(tcp_hdr->th_dport));
        host->has_tcp = 1;
    } else if (ip_hdr->ip_p == IPPROTO_UDP) {
        const struct udphdr *udp_hdr;

        if (header->caplen < sizeof(struct ether_header) + (unsigned int)ip_header_len + sizeof(struct udphdr)) {
            return;
        }

        udp_hdr = (const struct udphdr *)(packet + sizeof(struct ether_header) + ip_header_len);

        add_unique_port(host->src_ports, &host->src_port_count, ntohs(udp_hdr->uh_sport));
        add_unique_port(host->dst_ports, &host->dst_port_count, ntohs(udp_hdr->uh_dport));
        host->has_udp = 1;
    }
}

static void print_pcap_results(void) {
    for (int i = 0; i < host_count; i++) {
        printf("IP: %s\n", hosts[i].ip);
        printf("%lu outgoing packets [%lu Bytes]\n", hosts[i].packets, hosts[i].bytes);

        print_ports("Source Ports", hosts[i].src_ports, hosts[i].src_port_count);
        print_ports("Destination Ports", hosts[i].dst_ports, hosts[i].dst_port_count);

        printf("Protocols: ");

        if (hosts[i].has_tcp && hosts[i].has_udp) {
            printf("TCP, UDP");
        } else if (hosts[i].has_tcp) {
            printf("TCP");
        } else if (hosts[i].has_udp) {
            printf("UDP");
        } else {
            printf("-");
        }

        printf("\n\n");
    }
}

int analyze_pcap_file(const char *pcap_path, const char *filter_ip) {
    char errbuf[PCAP_ERRBUF_SIZE];
    pcap_t *handle;
    struct pcap_pkthdr *header;
    const unsigned char *packet;
    int ret;

    memset(hosts, 0, sizeof(hosts));
    host_count = 0;

    log_info("Application Started with argument '%s'", pcap_path);
    log_info("Initialized data structures");
    log_info("Filtering traffic of %s", filter_ip);

    struct in_addr tmp;
    if (inet_pton(AF_INET, filter_ip, &tmp) != 1) {
        log_error("Invalid IPv4 filter '%s'", filter_ip);
        return 1;
    }

    handle = pcap_open_offline(pcap_path, errbuf);
    if (handle == NULL) {
        log_error("Could not open pcap file '%s': %s", pcap_path, errbuf);
        return 1;
    }

    if (pcap_datalink(handle) != DLT_EN10MB) {
        log_error("Unsupported link-layer type. Only Ethernet is supported.");
        pcap_close(handle);
        return 1;
    }

    while ((ret = pcap_next_ex(handle, &header, &packet)) >= 0) {
        if (ret == 0) {
            continue;
        }

        process_packet(header, packet, filter_ip);
    }

    if (ret == PCAP_ERROR) {
        log_error("Error while reading pcap file: %s", pcap_geterr(handle));
        pcap_close(handle);
        return 1;
    }

    print_pcap_results();

    pcap_close(handle);
    return 0;
}