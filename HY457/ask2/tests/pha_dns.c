#include <stdio.h>
#include <string.h>
#include <netdb.h>

int main(void) {
    struct addrinfo *res;

    printf("PHA DNS test running\n");

    if (getaddrinfo("example.com", NULL, NULL, &res) != 0) {
        printf("DNS lookup failed\n");
        return 1;
    }

    freeaddrinfo(res);

    printf("PHA DNS test finished\n");
    return 0;
}