#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <float.h>

const double ENGLISH_FREQ[26] = {
    8.167, 1.492, 2.782, 4.253, 12.702, 2.228, 2.015,
    6.094, 6.966, 0.153, 0.772, 4.025, 2.406, 6.749,
    7.507, 1.929, 0.095, 5.987, 6.327, 9.056, 2.758,
    0.978, 2.360, 0.150, 1.974, 0.074
};

char shift_char(char c, int key) {
    if (isupper((unsigned char)c)) {
        return ((c - 'A' + key) % 26) + 'A';
    }
    if (islower((unsigned char)c)) {
        return ((c - 'a' + key) % 26) + 'a';
    }
    return c;
}

void encrypt(char *text, int key) {
    for (int i = 0; text[i] != '\0'; i++) {
        text[i] = shift_char(text[i], key);
    }
}

void decrypt(char *text, int key) {
    encrypt(text, (26 - key) % 26);
}

void decrypt_to_buffer(const char *cipher, char *output, int key) {
    int i;
    for (i = 0; cipher[i] != '\0'; i++) {
        char c = cipher[i];
        if (isupper((unsigned char)c)) {
            output[i] = ((c - 'A' - key + 26) % 26) + 'A';
        } else if (islower((unsigned char)c)) {
            output[i] = ((c - 'a' - key + 26) % 26) + 'a';
        } else {
            output[i] = c;
        }
    }
    output[i] = '\0';
}

void brute_force(const char *cipher) {
    char temp[1024];

    for (int key = 0; key < 26; key++) {
        decrypt_to_buffer(cipher, temp, key);
        printf("Key %2d: %s\n", key, temp);
    }
}

double chi_squared_score(const char *text) {
    int counts[26] = {0};
    int total_letters = 0;

    for (int i = 0; text[i] != '\0'; i++) {
        if (isalpha((unsigned char)text[i])) {
            char c = tolower((unsigned char)text[i]);
            counts[c - 'a']++;
            total_letters++;
        }
    }

    if (total_letters == 0) {
        return DBL_MAX;
    }

    double chi = 0.0;

    for (int i = 0; i < 26; i++) {
        double observed = counts[i];
        double expected = total_letters * (ENGLISH_FREQ[i] / 100.0);

        if (expected > 0.0) {
            double diff = observed - expected;
            chi += (diff * diff) / expected;
        }
    }

    return chi;
}

int find_best_shift_frequency(const char *cipher) {
    char candidate[1024];
    double best_score = DBL_MAX;
    int best_key = 0;

    for (int key = 0; key < 26; key++) {
        decrypt_to_buffer(cipher, candidate, key);
        double score = chi_squared_score(candidate);

        if (score < best_score) {
            best_score = score;
            best_key = key;
        }
    }

    return best_key;
}

void break_with_frequency(const char *cipher) {
    char result[1024];
    int key = find_best_shift_frequency(cipher);

    decrypt_to_buffer(cipher, result, key);

    printf("Detected key: %d\n", key);
    printf("Decrypted text: %s\n", result);
}

int main(void) {
    char text[] = "Hello World";
    int key = 5;
    char encrypted[1024];

    strcpy(encrypted, text);
    encrypt(encrypted, key);

    printf("Original:   %s\n", text);
    printf("Encrypted:  %s\n", encrypted);

    char decrypted[1024];
    strcpy(decrypted, encrypted);
    decrypt(decrypted, key);
    printf("Decrypted:  %s\n\n", decrypted);

    printf("Brute force:\n");
    brute_force(encrypted);

    printf("\nFrequency attack:\n");
    break_with_frequency(encrypted);

    return 0;
}