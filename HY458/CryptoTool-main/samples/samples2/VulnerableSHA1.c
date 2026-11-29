#include <stdio.h>
#include <string.h>
#include <openssl/sha.h>

void hash_sha1(const char *input) {
    unsigned char digest[SHA_DIGEST_LENGTH];
    SHA1((unsigned char *)input, strlen(input), digest);

    printf("SHA-1 hash: ");
    for (int i = 0; i < SHA_DIGEST_LENGTH; i++) {
        printf("%02x", digest[i]);
    }
    printf("\n");
}

int main() {
    const char *data = "SensitiveData";
    printf("Original: %s\n", data);
    hash_sha1(data); // Insecure hash
    return 0;
}