#include <stdio.h>
#include <string.h>
#include <openssl/md5.h>

void hash_md5(const char *input) {
    unsigned char digest[MD5_DIGEST_LENGTH];
    MD5((unsigned char *)input, strlen(input), digest);

    printf("MD5 hash: ");
    for (int i = 0; i < MD5_DIGEST_LENGTH; i++) {
        printf("%02x", digest[i]);
    }
    printf("\n");
}

int main() {
    const char *data = "SensitiveData";
    printf("Original: %s\n", data);
    hash_md5(data); // Insecure hash
    return 0;
}