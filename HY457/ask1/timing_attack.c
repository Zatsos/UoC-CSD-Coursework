#include <stdio.h>
#include <string.h>
#include <time.h>

#define SECRET "CATS"
#define DELAY_NS 30000000L

static const char ALPHABET[] =
    "abcdefghijklmnopqrstuvwxyz"
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    "0123456789";

void sleep_delay(void) {
    struct timespec ts;
    ts.tv_sec = 0;
    ts.tv_nsec = DELAY_NS;
    nanosleep(&ts, NULL);
}

int insecure_check(const char *guess) {
    size_t i;
    size_t secret_len = strlen(SECRET);
    size_t guess_len = strlen(guess);

    for (i = 0; i < secret_len; i++) {
        if (i >= guess_len) {
            return 0;
        }
        if (guess[i] != SECRET[i]) {
            return 0;
        }
        sleep_delay();
    }

    return guess_len == secret_len;
}

long long elapsed_ns(struct timespec start, struct timespec end) {
    long long sec = (long long)(end.tv_sec - start.tv_sec);
    long long nsec = (long long)(end.tv_nsec - start.tv_nsec);
    return sec * 1000000000LL + nsec;
}

long long measure_guess(const char *guess, int trials) {
    int t;
    long long total = 0;

    for (t = 0; t < trials; t++) {
        struct timespec start, end;
        clock_gettime(CLOCK_MONOTONIC, &start);
        insecure_check(guess);
        clock_gettime(CLOCK_MONOTONIC, &end);
        total += elapsed_ns(start, end);
    }

    return total / trials;
}

void recover_password(char *recovered, int max_len) {
    int pos;
    int trials = 5;
    recovered[0] = '\0';

    for (pos = 0; pos < max_len; pos++) {
        long long best_time = -1;
        char best_char = '\0';
        size_t j;

        for (j = 0; j < strlen(ALPHABET); j++) {
            char guess[128];
            int k;

            strcpy(guess, recovered);
            guess[pos] = ALPHABET[j];

            for (k = pos + 1; k < max_len; k++) {
                guess[k] = 'A';
            }
            guess[max_len] = '\0';

            {
                long long avg = measure_guess(guess, trials);
                if (avg > best_time) {
                    best_time = avg;
                    best_char = ALPHABET[j];
                }
            }
        }

        recovered[pos] = best_char;
        recovered[pos + 1] = '\0';

        printf("Recovered so far: %s\n", recovered);
    }
}

int main(void) {
    char recovered[128];
    recover_password(recovered, 4);
    printf("Recovered password: %s\n", recovered);

    return 0;
}