#include <stdio.h>

int main() {
    int N,i,j,mesh;
    scanf("%d", &N);

    if (N <= 3) {
        return 0;
    }
    mesh = N / 2 - 1;

    for (i = 0; i < N; i++) {
        printf("*");
        if (i < mesh) {
            for (j = 0; j < mesh - i; j++)
                printf(" ");
            printf("*");
        } else if (i == mesh) {
            printf("*");
        } else {
            for (j = 0; j < i - mesh; j++)
                printf(" ");
            printf("*");
        }
        printf("\n");
    }
    return 0;
}