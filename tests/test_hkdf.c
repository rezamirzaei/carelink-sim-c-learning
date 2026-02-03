#include "carelink/crypto/hkdf_sha256.h"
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

static int test_hkdf_rfc5869_case1(void) {
    /* RFC 5869 Test Case 1 */
    uint8_t ikm[22];
    memset(ikm, 0x0b, 22);

    uint8_t salt[13];
    from_hex("000102030405060708090a0b0c", salt, 13);

    uint8_t info[10];
    from_hex("f0f1f2f3f4f5f6f7f8f9", info, 10);

    uint8_t prk[32];
    hkdf_extract_sha256(salt, 13, ikm, 22, prk);

    uint8_t expected_prk[32];
    from_hex("077709362c2e32df0ddc3f0dc47bba6390b6c73bb50f9c3122ec844ad7c2b3e5", expected_prk, 32);

    if (memcmp(prk, expected_prk, 32) != 0) {
        printf("FAIL: HKDF extract\n");
        return 1;
    }
    printf("PASS: HKDF extract\n");

    uint8_t okm[42];
    hkdf_expand_sha256(prk, info, 10, okm, 42);

    uint8_t expected_okm[42];
    from_hex("3cb25f25faacd57a90434f64d0362f2a2d2d0a90cf1a5a4c5db02d56ecc4c5bf34007208d5b887185865", expected_okm, 42);

    if (memcmp(okm, expected_okm, 42) != 0) {
        printf("FAIL: HKDF expand\n");
        return 1;
    }
    printf("PASS: HKDF expand\n");

    return 0;
}

int main(void) {
    int failures = 0;
    failures += test_hkdf_rfc5869_case1();

    if (failures == 0) {
        printf("\nAll HKDF tests passed!\n");
    } else {
        printf("\n%d test(s) failed!\n", failures);
    }

    return failures;
}
