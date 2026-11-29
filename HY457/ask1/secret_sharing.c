#include <stdio.h>

typedef struct {
    int x;
    int y;
} Point;

void generate_shares(int secret, int a, Point shares[3]) {
    int i;

    for (i = 0; i < 3; i++) {
        shares[i].x = i + 1;
        shares[i].y = a * shares[i].x + secret;
    }
}

double reconstruct_secret(Point p1, Point p2) {
    double a = (double)(p2.y - p1.y) / (double)(p2.x - p1.x);
    double secret = (double)p1.y - a * (double)p1.x;
    return secret;
}

int main(void) {
    Point shares[3];
    int secret = 1234;
    int a = 17;
    double recovered;

    generate_shares(secret, a, shares);
    printf("Secret D = %d\n", secret);
    printf("Line: y = %dx + %d\n", a, secret);

    printf("Share 1: (%d, %d)\n", shares[0].x, shares[0].y);
    printf("Share 2: (%d, %d)\n", shares[1].x, shares[1].y);
    printf("Share 3: (%d, %d)\n", shares[2].x, shares[2].y);

    recovered = reconstruct_secret(shares[0], shares[2]);
    printf("Recovered secret from share 1 and share 3: %.0f\n", recovered);

    return 0;
}