#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>

int main(void) {
    int sockfd;
    struct sockaddr_in addr;

    const char *request =
        "GET / HTTP/1.1\r\n"
        "Host: example.com\r\n"
        "User-Agent: pha-sendto-test\r\n"
        "Accept: */*\r\n"
        "\r\n";

    printf("PHA sendto HTTP test running\n");

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket");
        return 1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(80);
    inet_pton(AF_INET, "93.184.216.34", &addr.sin_addr);

    sendto(sockfd, request, strlen(request), 0,
           (struct sockaddr *)&addr, sizeof(addr));

    close(sockfd);

    printf("PHA sendto HTTP test finished\n");
    return 0;
}