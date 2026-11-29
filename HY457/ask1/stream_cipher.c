#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void stream_xor(const unsigned char *input,
                unsigned char *output,
                size_t len,
                unsigned int seed) {
    size_t i;

    srand(seed);

    for (i = 0; i < len; i++) {
        unsigned char keystream_byte = (unsigned char)(rand() % 256);
        output[i] = input[i] ^ keystream_byte;
    }
}

void print_hex(const unsigned char *data, size_t len) {
    size_t i;

    for (i = 0; i < len; i++) {
        printf("%02X", data[i]);
    }
    printf("\n");
}

int main(void) {
    const unsigned char plaintext1[] = "Attack at dawn";
    const unsigned char plaintext2[] = "Attack at dusk";
    unsigned char cipher1[sizeof(plaintext1)];
    unsigned char cipher2[sizeof(plaintext2)];
    unsigned char decrypted1[sizeof(plaintext1)];
    unsigned char decrypted2[sizeof(plaintext2)];
    unsigned char xor_ciphers[sizeof(plaintext1)];
    unsigned char xor_plains[sizeof(plaintext1)];
    unsigned int seed = 12345;
    size_t i;
    size_t len = strlen((const char *)plaintext1);

    stream_xor(plaintext1, cipher1, len, seed);
    stream_xor(plaintext2, cipher2, len, seed);

    stream_xor(cipher1, decrypted1, len, seed);
    stream_xor(cipher2, decrypted2, len, seed);

    decrypted1[len] = '\0';
    decrypted2[len] = '\0';

    printf("Plaintext 1: %s\n", plaintext1);
    printf("Plaintext 2: %s\n", plaintext2);

    printf("Ciphertext 1 (hex): ");
    print_hex(cipher1, len);

    printf("Ciphertext 2 (hex): ");
    print_hex(cipher2, len);

    printf("Decrypted 1: %s\n", decrypted1);
    printf("Decrypted 2: %s\n", decrypted2);

    for (i = 0; i < len; i++) {
        xor_ciphers[i] = cipher1[i] ^ cipher2[i];
        xor_plains[i] = plaintext1[i] ^ plaintext2[i];
    }

    printf("\nReusing the same seed causes keystream reuse:\n");
    printf("C1 XOR C2 = ");
    print_hex(xor_ciphers, len);
    printf("P1 XOR P2 = ");
    print_hex(xor_plains, len);
    printf("These are equal when the same keystream is reused.\n");

    return 0;
}