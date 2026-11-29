#include "hash.h"

#include <openssl/sha.h>

#include <stdio.h>

#define BUF_SIZE 4096

int sha256_file(const char *path, char *out_hex, unsigned long out_size) {
    FILE *fp;
    SHA256_CTX ctx;
    unsigned char buf[BUF_SIZE];
    unsigned char hash[SHA256_DIGEST_LENGTH];
    size_t n;

    if (out_size < SHA256_DIGEST_LENGTH * 2 + 1) {
        return -1;
    }

    fp = fopen(path, "rb");
    if (fp == NULL) {
        snprintf(out_hex, out_size, "-");
        return -1;
    }

    SHA256_Init(&ctx);

    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        SHA256_Update(&ctx, buf, n);
    }

    SHA256_Final(hash, &ctx);
    fclose(fp);

    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        snprintf(out_hex + i * 2, out_size - i * 2, "%02x", hash[i]);
    }

    out_hex[SHA256_DIGEST_LENGTH * 2] = '\0';
    return 0;
}