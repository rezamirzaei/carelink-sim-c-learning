#ifndef CARELINK_CRYPTO_CONSTANT_TIME_H
#define CARELINK_CRYPTO_CONSTANT_TIME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

static inline int constant_time_equal(const uint8_t* a, const uint8_t* b, size_t len) {
    uint8_t diff = 0;
    for (size_t i = 0; i < len; ++i) {
        diff |= (uint8_t)(a[i] ^ b[i]);
    }
    return diff == 0;
}

#ifdef __cplusplus
}
#endif

#endif /* CARELINK_CRYPTO_CONSTANT_TIME_H */
