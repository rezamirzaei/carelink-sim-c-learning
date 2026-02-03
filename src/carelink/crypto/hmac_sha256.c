/*
 * =============================================================================
 * HMAC_SHA256.C - HMAC Implementation
 * =============================================================================
 *
 * Implements HMAC as defined in RFC 2104.
 * See hmac_sha256.h for the concept explanation.
 */

#include "hmac_sha256.h"
#include <string.h>  /* For memset, memcpy */

/* HMAC uses 64-byte blocks (same as SHA-256's internal block size) */
#define HMAC_BLOCK_SIZE 64

void hmac_sha256(const uint8_t* key, size_t key_len,
                 const uint8_t* message, size_t message_len,
                 uint8_t digest[SHA256_DIGEST_SIZE]) {

    uint8_t key_block[HMAC_BLOCK_SIZE];  /* Key padded/hashed to block size */
    uint8_t ipad[HMAC_BLOCK_SIZE];        /* Key XORed with 0x36 */
    uint8_t opad[HMAC_BLOCK_SIZE];        /* Key XORed with 0x5c */
    uint8_t inner_hash[SHA256_DIGEST_SIZE]; /* Result of inner hash */
    Sha256Context ctx;
    size_t i;

    /*
     * Step 1: Prepare the key
     *
     * If key is longer than block size, hash it first.
     * Then pad (or use) to exactly HMAC_BLOCK_SIZE bytes.
     */
    memset(key_block, 0, HMAC_BLOCK_SIZE);  /* Start with zeros */

    if (key_len > HMAC_BLOCK_SIZE) {
        /* Key too long: hash it to get a 32-byte key */
        sha256_hash(key, key_len, key_block);
        /* key_block now has 32 bytes of hashed key + 32 zeros */
    } else {
        /* Key fits: just copy it (rest stays zero-padded) */
        memcpy(key_block, key, key_len);
    }

    /*
     * Step 2: Create ipad and opad
     *
     * ipad = key_block XOR 0x36 (repeated)
     * opad = key_block XOR 0x5c (repeated)
     *
     * These magic values (0x36, 0x5c) were chosen by the HMAC designers
     * to have good bit-mixing properties.
     */
    for (i = 0; i < HMAC_BLOCK_SIZE; ++i) {
        ipad[i] = (uint8_t)(key_block[i] ^ 0x36);
        opad[i] = (uint8_t)(key_block[i] ^ 0x5c);
    }

    /*
     * Step 3: Inner hash
     *
     * inner_hash = SHA256(ipad || message)
     *
     * The || means concatenation - we hash ipad followed by message.
     */
    sha256_init(&ctx);
    sha256_update(&ctx, ipad, HMAC_BLOCK_SIZE);   /* First: ipad */
    sha256_update(&ctx, message, message_len);    /* Then: message */
    sha256_finalize(&ctx, inner_hash);            /* Get inner hash */

    /*
     * Step 4: Outer hash
     *
     * final = SHA256(opad || inner_hash)
     *
     * This second hashing step prevents length extension attacks.
     */
    sha256_init(&ctx);
    sha256_update(&ctx, opad, HMAC_BLOCK_SIZE);           /* First: opad */
    sha256_update(&ctx, inner_hash, SHA256_DIGEST_SIZE);  /* Then: inner hash */
    sha256_finalize(&ctx, digest);                        /* Final HMAC */
}
