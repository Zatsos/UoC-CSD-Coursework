#include <stdio.h>
#include <string.h>

int main() {
    int N;
    char word[21];
    char full[40 * 40] = "";
    scanf("%d", &N);

    for (int i = 0; i < N; i++) {
        scanf("%s", word);
        strcat(full, word);
    }

    int len = strlen(full);
    int palindrome = 1;

    for (int i = 0; i < len / 2; i++) {
        if (full[i] != full[len - 1 - i]) {
            palindrome = 0;
            break;
        }
    }

    if (palindrome)
        printf("Input is a palindrome\n");
    else
        printf("Input is not a palindrome\n");

    return 0;
}
