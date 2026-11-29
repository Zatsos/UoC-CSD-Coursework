#include <stdio.h>
#include <string.h>
#define MAX_WORDS 100
#define MAX_LEN 50
 
int main(){
    int N;
    char words[MAX_WORDS][MAX_LEN];
    int count[MAX_WORDS] = {0};
    scanf("%d", &N);
    for (int i = 0; i < N; i++) {
        scanf("%s", words[i]);
    }

    int max = 0;
    char mostFreq[MAX_LEN];
    for (int i = 0; i < N; i++) {
        count[i] = 1;
        for (int j = i + 1; j < N; j++) {
            if (strcmp(words[i], words[j]) == 0) {
                count[i]++;
            }
        }
        if (count[i] > max) {
            max = count[i];
            strcpy(mostFreq, words[i]);
        }
    }

    printf("%s\n", mostFreq);
    
    return 0;
}