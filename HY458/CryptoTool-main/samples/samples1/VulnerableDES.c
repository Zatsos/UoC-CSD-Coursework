//Vulnerable C Code: Weak Encryption (Hardcoded Key and Weak Algorithm)
#include <stdio.h>
#include <string.h>
#include <openssl/des.h>

void encrypt_decrypt_DES(const char *input, int encrypt) {
    DES_cblock key = {0x12, 0x34, 0x56, 0x78, 0x90, 0xAB, 0xCD, 0xEF}; // Hardcoded weak key
    DES_key_schedule schedule;
    DES_set_key_checked(&key, &schedule);

    char output[256];
    memset(output, 0, sizeof(output));

    if (encrypt) {
        DES_ecb_encrypt((DES_cblock *)input, (DES_cblock *)output, &schedule, DES_ENCRYPT);
        printf("Encrypted: %s\n", output);
    } else {
        DES_ecb_encrypt((DES_cblock *)input, (DES_cblock *)output, &schedule, DES_DECRYPT);
        printf("Decrypted: %s\n", output);
    }
}

int main() {
    char data[] = "SensitiveData"; // Input data
    printf("Original: %s\n", data);
    encrypt_decrypt_DES(data, 1); // Encrypt
    encrypt_decrypt_DES(data, 0); // Decrypt
    return 0;
}