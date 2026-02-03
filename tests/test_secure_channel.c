#include "carelink/wireless/secure_channel.h"
#include <stdio.h>
#include <string.h>

static int test_secure_channel_tags(void) {
    uint8_t psk[16] = {
        0x01, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88,
        0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80
    };
    uint8_t dn[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    uint8_t sn[8] = {8, 7, 6, 5, 4, 3, 2, 1};

    uint8_t session_key[32];
    derive_session_key(psk, 16, dn, sn, session_key);

    uint8_t payload[5] = {'h', 'e', 'l', 'l', 'o'};
    uint8_t tag[32];
    data_tag(session_key, 123, payload, 5, tag);

    if (!verify_data_tag(session_key, 123, payload, 5, tag)) {
        printf("FAIL: verify_data_tag should pass\n");
        return 1;
    }
    printf("PASS: verify_data_tag correct\n");

    /* Modify payload */
    payload[0] ^= 0xff;
    if (verify_data_tag(session_key, 123, payload, 5, tag)) {
        printf("FAIL: verify_data_tag should fail after modification\n");
        return 1;
    }
    printf("PASS: verify_data_tag detects tampering\n");

    return 0;
}

int main(void) {
    int failures = 0;
    failures += test_secure_channel_tags();

    if (failures == 0) {
        printf("\nAll secure channel tests passed!\n");
    } else {
        printf("\n%d test(s) failed!\n", failures);
    }

    return failures;
}
