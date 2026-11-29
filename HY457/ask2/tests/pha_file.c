#include <stdio.h>
#include <string.h>

int main(void) {
    FILE *fp;
    const char *msg = "secret test data\n";

    fp = fopen("tests/preload_test.txt", "w");
    if (fp == NULL) {
        perror("fopen");
        return 1;
    }

    fwrite(msg, 1, strlen(msg), fp);
    fclose(fp);

    return 0;
}