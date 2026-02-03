#include "hkdf_sha256.h"
#include "hmac_sha256.h"
#include <string.h>

void hkdf_extract_sha256(const uint8_t* salt, size_t salt_len,
                         const uint8_t* ikm, size_t ikm_len,
                         uint8_t prk[SHA256_DIGEST_SIZE]) {
    uint8_t zero_salt[SHA256_DIGEST_SIZE] = {0};

    if (salt == NULL || salt_len == 0) {
        hmac_sha256(zero_salt, SHA256_DIGEST_SIZE, ikm, ikm_len, prk);
    } else {
        hmac_sha256(salt, salt_len, ikm, ikm_len, prk);
    }
}

int hkdf_expand_sha256(const uint8_t prk[SHA256_DIGEST_SIZE],
                       const uint8_t* info, size_t info_len,
                       uint8_t* okm, size_t okm_len) {
    if (okm_len > 255 * SHA256_DIGEST_SIZE) {
        return -1;
    }

    uint8_t t[SHA256_DIGEST_SIZE] = {0};
    size_t t_len = 0;
    uint8_t counter = 1;
    size_t okm_offset = 0;

    while (okm_offset < okm_len) {
        /* Build message: T(n-1) || info || counter */
        uint8_t msg[SHA256_DIGEST_SIZE + 256 + 1];
        size_t msg_len = 0;

        if (t_len > 0) {
            memcpy(msg, t, t_len);
            msg_len = t_len;
        }
        if (info_len > 0 && info != NULL) {
            memcpy(msg + msg_len, info, info_len);
            msg_len += info_len;
        }
        msg[msg_len++] = counter;

        hmac_sha256(prk, SHA256_DIGEST_SIZE, msg, msg_len, t);
        t_len = SHA256_DIGEST_SIZE;

        size_t remaining = okm_len - okm_offset;
        size_t to_copy = remaining < SHA256_DIGEST_SIZE ? remaining : SHA256_DIGEST_SIZE;
        memcpy(okm + okm_offset, t, to_copy);
        okm_offset += to_copy;

        ++counter;
    }

    return 0;
}

int hkdf_sha256(const uint8_t* salt, size_t salt_len,
                const uint8_t* ikm, size_t ikm_len,
                const uint8_t* info, size_t info_len,
                uint8_t* okm, size_t okm_len) {
    uint8_t prk[SHA256_DIGEST_SIZE];
    hkdf_extract_sha256(salt, salt_len, ikm, ikm_len, prk);
    return hkdf_expand_sha256(prk, info, info_len, okm, okm_len);
}
