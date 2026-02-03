/*
 * =============================================================================
 * SHA256.H - SHA-256 Cryptographic Hash Function
 * =============================================================================
 *
 * MINDSET:
 * --------
 * A HASH FUNCTION takes any input data and produces a fixed-size "fingerprint".
 *
 * Think of it like a blender:
 *   - You put in any amount of ingredients (the data)
 *   - You always get exactly one smoothie cup out (the hash)
 *   - Same ingredients → same smoothie (deterministic)
 *   - Different ingredients → different smoothie (collision resistant)
 *   - You can't un-blend to get ingredients back (one-way)
 *
 * SHA-256 specifically:
 *   - "SHA" = Secure Hash Algorithm
 *   - "256" = Output is 256 bits = 32 bytes
 *   - Designed by the NSA, standardized by NIST
 *   - Used in Bitcoin, TLS, digital signatures, etc.
 *
 * WHY DO WE NEED HASHING?
 * -----------------------
 * In our medical device:
 * 1. Integrity checking: "Has this data been tampered with?"
 * 2. Authentication tags: Combined with keys (HMAC) to prove sender identity
 * 3. Key derivation: Stretch a password into encryption keys (HKDF)
 *
 * EXAMPLE:
 * --------
 * Input:  "hello"
 * Output: 2cf24dba5fb0a30e26e83b2ac5b9e29e1b161e5c1fa7425e73043362938b9824
 *
 * Input:  "hello."  (just added a period!)
 * Output: 48c4e8f3e51b2d7c1e6e4f3e51b2d7c1e6e4f3e51b2d7c1e6e4f3e51b2d7c1e6...
 *         (completely different - the "avalanche effect")
 */

#ifndef CARELINK_CRYPTO_SHA256_H
#define CARELINK_CRYPTO_SHA256_H

#include <stddef.h>  /* For size_t */
#include <stdint.h>  /* For uint8_t, uint32_t, uint64_t */

#ifdef __cplusplus
extern "C" {
#endif

/* The hash output is always exactly 32 bytes (256 bits) */
#define SHA256_DIGEST_SIZE 32

/* SHA-256 processes data in 64-byte (512-bit) blocks internally */
#define SHA256_BLOCK_SIZE 64

/*
 * SHA-256 Context
 *
 * SHA-256 works by:
 * 1. Starting with 8 special 32-bit numbers (h[0..7])
 * 2. Processing input in 64-byte chunks
 * 3. Each chunk "mixes" with h[] to update them
 * 4. Final h[] values form the hash output
 *
 * The context stores the current state so you can add data incrementally:
 *   sha256_init(&ctx);
 *   sha256_update(&ctx, part1, len1);  // Add first part
 *   sha256_update(&ctx, part2, len2);  // Add more
 *   sha256_finalize(&ctx, output);     // Get final hash
 */
typedef struct {
    uint32_t h[8];      /* The 8 state variables (current hash state) */

    uint8_t buffer[SHA256_BLOCK_SIZE];  /* Partial block buffer */
    /* SHA-256 needs full 64-byte blocks. If you add data that doesn't
     * fill a block, we buffer it here until we have enough. */

    size_t buffer_size; /* How many bytes are currently in buffer (0-63) */

    uint64_t total_len; /* Total bytes processed so far */
    /* The final hash includes the message length, so we track it */
} Sha256Context;

/*
 * Initialize a SHA-256 context with the standard initial hash values.
 * Must be called before using the context.
 */
void sha256_init(Sha256Context* ctx);

/*
 * Add data to the hash calculation.
 * Can be called multiple times to hash data in chunks.
 *
 * Parameters:
 *   ctx  - The hash context (must be initialized)
 *   data - Pointer to data to hash (can be NULL if len is 0)
 *   len  - Number of bytes to hash
 */
void sha256_update(Sha256Context* ctx, const uint8_t* data, size_t len);

/*
 * Finish the hash calculation and get the result.
 *
 * This adds padding and the length, then outputs the final hash.
 * After calling this, the context is reset (can be reused).
 *
 * Parameters:
 *   ctx    - The hash context
 *   digest - Output buffer, must be at least SHA256_DIGEST_SIZE bytes
 */
void sha256_finalize(Sha256Context* ctx, uint8_t digest[SHA256_DIGEST_SIZE]);

/*
 * Convenience function: hash data in one call.
 * Equivalent to: init → update → finalize
 *
 * Use this when you have all the data at once.
 */
void sha256_hash(const uint8_t* data, size_t len, uint8_t digest[SHA256_DIGEST_SIZE]);

#ifdef __cplusplus
}
#endif

#endif /* CARELINK_CRYPTO_SHA256_H */
