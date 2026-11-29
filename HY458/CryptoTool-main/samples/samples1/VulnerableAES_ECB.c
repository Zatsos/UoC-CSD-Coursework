#include <stdio.h>
#include <string.h>
#include <openssl/aes.h>

void encrypt_decrypt_AES(const char *input, int encrypt) {
    // Hardcoded AES key (128-bit key)
    unsigned char key[AES_BLOCK_SIZE] = {
        0x12, 0x34, 0x56, 0x78, 0x90, 0xAB, 0xCD, 0xEF,
        0x12, 0x34, 0x56, 0x78, 0x90, 0xAB, 0xCD, 0xEF
    };

    // Hardcoded initialization vector (not used in ECB mode, just for demo)
    unsigned char iv[AES_BLOCK_SIZE] = {
        0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
        0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF
    };

    // AES block size is fixed at 16 bytes
    unsigned char output[AES_BLOCK_SIZE];
    AES_KEY aes_key;

    // Set AES encryption/decryption key
    if (encrypt) {
        AES_set_encrypt_key(key, 128, &aes_key);
    } else {
        AES_set_decrypt_key(key, 128, &aes_key);
    }

    // Print input data
    printf("%sput: ", encrypt ? "Plaintext" : "Ciphertext");
    for (int i = 0; i < AES_BLOCK_SIZE; i++) {
        printf("%02X", (unsigned char)input[i]);
    }
    printf("\n");

    // Perform AES encryption or decryption in ECB mode
    AES_ecb_encrypt((unsigned char *)input, output, &aes_key, encrypt ? AES_ENCRYPT : AES_DECRYPT);

    // Print output data
    printf("%s: ", encrypt ? "Ciphertext" : "Decrypted");
    for (int i = 0; i < AES_BLOCK_SIZE; i++) {
        printf("%02X", output[i]);
    }
    printf("\n");
}

int main() {
    // Input data (must be exactly 16 bytes for ECB mode)
    unsigned char data[AES_BLOCK_SIZE] = "SensitiveData123"; // Example plaintext

    // Encryption
    printf("Encrypting:\n");
    encrypt_decrypt_AES((char *)data, 1);

    // Decryption
    printf("\nDecrypting:\n");
    encrypt_decrypt_AES((char *)data, 0);

    return 0;
}
