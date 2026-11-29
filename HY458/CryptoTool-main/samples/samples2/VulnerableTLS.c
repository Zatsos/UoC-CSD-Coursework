#include <openssl/ssl.h>
#include <stdio.h>

void setup_ssl() {
    SSL_CTX *ctx;
    
    // Using outdated TLS versions
    ctx = SSL_CTX_new(TLSv1_method());   // Insecure (TLS 1.0)
    ctx = SSL_CTX_new(TLSv1_1_method()); // Insecure (TLS 1.1)

    printf("Using outdated TLS versions.\n");
}

int main() {
    setup_ssl();
    return 0;
}
