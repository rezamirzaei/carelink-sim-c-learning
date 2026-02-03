#include "carelink/crypto/sha256.h"
#include <stdio.h>
#include <string.h>

static int from_hex(const char* hex, uint8_t* out, size_t out_len) {
    size_t hex_len = strlen(hex);
    if (hex_len != out_len * 2) return -1;

    for (size_t i = 0; i < out_len; ++i) {
        unsigned int byte;
        if (sscanf(hex + i * 2, "%2x", &byte) != 1) return -1;
        out[i] = (uint8_t)byte;
    }
    return 0;
}

static int test_sha256_empty(void) {
    uint8_t digest[SHA256_DIGEST_SIZE];
    uint8_t expected[SHA256_DIGEST_SIZE];

    sha256_hash(NULL, 0, digest);
    from_hex("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", expected, 32);

    if (memcmp(digest, expected, SHA256_DIGEST_SIZE) != 0) {
        printf("FAIL: SHA-256 empty\n");
        return 1;
    }
    printf("PASS: SHA-256 empty\n");
    return 0;
}

static int test_sha256_abc(void) {
    uint8_t digest[SHA256_DIGEST_SIZE];
    uint8_t expected[SHA256_DIGEST_SIZE];
    const char* msg = "abc";

    sha256_hash((const uint8_t*)msg, 3, digest);
    from_hex("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", expected, 32);

    if (memcmp(digest, expected, SHA256_DIGEST_SIZE) != 0) {
        printf("FAIL: SHA-256 abc\n");
        return 1;
    }
    printf("PASS: SHA-256 abc\n");
    return 0;
}

int main(void) {
    int failures = 0;
    failures += test_sha256_empty();
    failures += test_sha256_abc();

    if (failures == 0) {
        printf("\nAll SHA-256 tests passed!\n");
    } else {
        printf("\n%d test(s) failed!\n", failures);
    }

    return failures;
}
