#include <stdio.h>
#include <unistd.h>

int main(void) {
    printf("PHA simple test running\n");
    getpid();
    printf("PHA simple test finished\n");
    return 0;
}