#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main() {
    srand(time(NULL));  //  Predictable seed for random numbers
    int random_number = rand();  //  Weak PRNG
    printf("Generated random number: %d\n", random_number);
    return 0;
}
