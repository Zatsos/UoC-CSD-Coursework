#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>

int main(void) {
    int sockfd;
    struct sockaddr_in addr;

    printf("PHA connect test running\n");

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("socket");
        return 1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(80);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    addr.sin_port = htons(8080); /* example.com */

    connect(sockfd, (struct sockaddr *)&addr, sizeof(addr));

    close(sockfd);

    printf("PHA connect test finished\n");
    return 0;
}