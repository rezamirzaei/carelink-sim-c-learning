#ifndef CARELINK_CRYPTO_HKDF_SHA256_H
#define CARELINK_CRYPTO_HKDF_SHA256_H

#include "sha256.h"

#ifdef __cplusplus
extern "C" {
#endif

void hkdf_extract_sha256(const uint8_t* salt, size_t salt_len,
                         const uint8_t* ikm, size_t ikm_len,
                         uint8_t prk[SHA256_DIGEST_SIZE]);

int hkdf_expand_sha256(const uint8_t prk[SHA256_DIGEST_SIZE],
                       const uint8_t* info, size_t info_len,
                       uint8_t* okm, size_t okm_len);

int hkdf_sha256(const uint8_t* salt, size_t salt_len,
                const uint8_t* ikm, size_t ikm_len,
                const uint8_t* info, size_t info_len,
                uint8_t* okm, size_t okm_len);

#ifdef __cplusplus
}
#endif

#endif /* CARELINK_CRYPTO_HKDF_SHA256_H */
