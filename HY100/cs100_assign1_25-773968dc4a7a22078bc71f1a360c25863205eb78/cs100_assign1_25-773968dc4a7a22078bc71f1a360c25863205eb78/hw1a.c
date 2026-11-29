#include <stdio.h>

int fribonacci(int N){
    if (N==0){
        return 0;
    }else if (N==1){
        return 1;
    }else{
        return fribonacci(N-1) + fribonacci(N-2);
    }
}

int main() {
    int N, i;
    scanf("%d", &N);
    for (i = 0; i < N; i++) {
        printf("%d\n", fribonacci(i));
    }
    return 0;
}
