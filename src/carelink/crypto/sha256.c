/*
 * =============================================================================
 * SHA256.C - SHA-256 Implementation
 * =============================================================================
 *
 * This implements the SHA-256 hash algorithm as specified in FIPS 180-4.
 *
 * HOW SHA-256 WORKS (simplified):
 * ------------------------------
 * 1. PADDING: Message is padded to a multiple of 512 bits (64 bytes)
 *    - Add a '1' bit, then '0' bits, then 64-bit message length
 *
 * 2. INITIALIZATION: Start with 8 specific 32-bit values (the h[] array)
 *    - These come from the fractional parts of square roots of first 8 primes
 *
 * 3. PROCESSING: For each 64-byte block:
 *    a. Expand 16 input words into 64 words (message schedule)
 *    b. Run 64 rounds of mixing with constants k[]
 *    c. Add results to h[]
 *
 * 4. OUTPUT: Concatenate final h[] values → 32-byte hash
 *
 * The mixing uses bitwise operations (AND, OR, XOR, rotations) that are:
 * - Fast on any CPU
 * - Create "diffusion" - small input changes affect all output bits
 */

#include "sha256.h"
#include <string.h>  /* For memcpy */

/*
 * K constants - first 32 bits of fractional parts of cube roots of first 64 primes.
 * These add "randomness" to each round to prevent patterns.
 */
static const uint32_t k[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u,
    0x923f82a4u, 0xab1c5ed5u, 0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
    0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u, 0xe49b69c1u, 0xefbe4786u,
    0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u,
    0x06ca6351u, 0x14292967u, 0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
    0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u, 0xa2bfe8a1u, 0xa81a664bu,
    0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au,
    0x5b9cca4fu, 0x682e6ff3u, 0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
    0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
};

/*
 * ROTR (Rotate Right) - shifts bits right, wrapping them around.
 *
 * Example: rotr(0b10110000, 3) = 0b00010110
 *          The rightmost 3 bits (000) wrap around to the left.
 *
 * This is a key operation for diffusion - mixing bits across the word.
 */
static uint32_t rotr(uint32_t x, uint32_t n) {
    return (x >> n) | (x << (32 - n));
}

/*
 * Ch (Choose) function: "For each bit, choose y's bit if x is 1, else z's bit"
 *
 * x acts as a selector:
 *   x bit = 1 → take y's bit
 *   x bit = 0 → take z's bit
 *
 * Example: ch(0b1010, 0b1100, 0b0011) = 0b1001
 *          Position 3: x=1, take y=1 → 1
 *          Position 2: x=0, take z=0 → 0
 *          Position 1: x=1, take y=0 → 0
 *          Position 0: x=0, take z=1 → 1
 */
static uint32_t ch(uint32_t x, uint32_t y, uint32_t z) {
    return (x & y) ^ (~x & z);
}

/*
 * Maj (Majority) function: "For each bit position, take the majority value"
 *
 * If 2 or more of {x, y, z} have 1 in that position, result is 1.
 *
 * Example: maj(0b1010, 0b1100, 0b0110) = 0b1110
 *          Position 3: 1,1,0 → majority 1
 *          Position 2: 0,1,1 → majority 1
 *          Position 1: 1,0,1 → majority 1
 *          Position 0: 0,0,0 → majority 0
 */
static uint32_t maj(uint32_t x, uint32_t y, uint32_t z) {
    return (x & y) ^ (x & z) ^ (y & z);
}

/*
 * Σ₀ (Big Sigma 0) - used in the main compression function.
 * Combines three rotations with XOR for diffusion.
 */
static uint32_t big_sigma0(uint32_t x) {
    return rotr(x, 2) ^ rotr(x, 13) ^ rotr(x, 22);
}

/*
 * Σ₁ (Big Sigma 1) - used in the main compression function.
 */
static uint32_t big_sigma1(uint32_t x) {
    return rotr(x, 6) ^ rotr(x, 11) ^ rotr(x, 25);
}

/*
 * σ₀ (Small Sigma 0) - used in message schedule expansion.
 * Note: includes a right shift (not rotation) at the end.
 */
static uint32_t small_sigma0(uint32_t x) {
    return rotr(x, 7) ^ rotr(x, 18) ^ (x >> 3);
}

/*
 * σ₁ (Small Sigma 1) - used in message schedule expansion.
 */
static uint32_t small_sigma1(uint32_t x) {
    return rotr(x, 17) ^ rotr(x, 19) ^ (x >> 10);
}

/*
 * Load a 32-bit integer from bytes in BIG-ENDIAN order.
 *
 * Big-endian: Most significant byte first.
 * Network protocols and SHA use big-endian.
 *
 * Example: bytes [0x12, 0x34, 0x56, 0x78] → value 0x12345678
 */
static uint32_t load_be32(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) |  /* Byte 0 is most significant */
           ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8)  |
           ((uint32_t)p[3]);         /* Byte 3 is least significant */
}

/*
 * Store a 32-bit integer as bytes in BIG-ENDIAN order.
 */
static void store_be32(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)((v >> 24) & 0xff);  /* Extract most significant byte */
    p[1] = (uint8_t)((v >> 16) & 0xff);
    p[2] = (uint8_t)((v >> 8) & 0xff);
    p[3] = (uint8_t)(v & 0xff);          /* Least significant byte */
}

/*
 * Store a 64-bit integer as bytes in BIG-ENDIAN order.
 * Used for the message length at the end of padding.
 */
static void store_be64(uint8_t* p, uint64_t v) {
    for (int i = 7; i >= 0; --i) {
        p[i] = (uint8_t)(v & 0xff);
        v >>= 8;
    }
}

/*
 * Process one 64-byte block.
 * This is the core of SHA-256 - the "compression function".
 */
static void sha256_process_block(Sha256Context* ctx, const uint8_t block[64]) {
    uint32_t w[64];  /* Message schedule array */
    size_t i;

    /*
     * Step 1: Prepare the message schedule W[0..63]
     *
     * W[0..15] come directly from the input block (16 × 4 bytes = 64 bytes)
     * W[16..63] are derived from earlier W values
     */
    for (i = 0; i < 16; ++i) {
        w[i] = load_be32(block + i * 4);  /* Each W is 4 bytes */
    }
    for (i = 16; i < 64; ++i) {
        /* Each new W mixes several previous W values */
        w[i] = small_sigma1(w[i - 2]) + w[i - 7] + small_sigma0(w[i - 15]) + w[i - 16];
    }

    /*
     * Step 2: Initialize working variables with current hash state
     *
     * These 8 variables will be mixed for 64 rounds, then added back to h[]
     */
    uint32_t a = ctx->h[0];
    uint32_t b = ctx->h[1];
    uint32_t c = ctx->h[2];
    uint32_t d = ctx->h[3];
    uint32_t e = ctx->h[4];
    uint32_t f = ctx->h[5];
    uint32_t g = ctx->h[6];
    uint32_t hh = ctx->h[7];  /* Named 'hh' to avoid shadowing ctx->h */

    /*
     * Step 3: 64 rounds of compression
     *
     * Each round:
     * 1. Compute T1 and T2 using various bit-mixing functions
     * 2. Shift all variables down (a→b→c→d, e→f→g→h)
     * 3. Set new 'a' and 'e' using T1 and T2
     *
     * This thoroughly mixes the bits so that any input change
     * affects all output bits (the "avalanche effect").
     */
    for (i = 0; i < 64; ++i) {
        uint32_t t1 = hh + big_sigma1(e) + ch(e, f, g) + k[i] + w[i];
        uint32_t t2 = big_sigma0(a) + maj(a, b, c);

        /* Shift working variables */
        hh = g;
        g = f;
        f = e;
        e = d + t1;  /* New e includes t1 */
        d = c;
        c = b;
        b = a;
        a = t1 + t2;  /* New a includes both t1 and t2 */
    }

    /*
     * Step 4: Add compressed chunk to current hash value
     *
     * The final state becomes the starting state for the next block.
     * After all blocks, this is the hash output.
     */
    ctx->h[0] += a;
    ctx->h[1] += b;
    ctx->h[2] += c;
    ctx->h[3] += d;
    ctx->h[4] += e;
    ctx->h[5] += f;
    ctx->h[6] += g;
    ctx->h[7] += hh;
}

/*
 * Initialize SHA-256 context with the standard initial values.
 *
 * These specific values are the first 32 bits of the fractional parts
 * of the square roots of the first 8 prime numbers (2, 3, 5, 7, 11, 13, 17, 19).
 *
 * Using these "nothing up my sleeve" numbers ensures there's no hidden
 * weakness built into the starting state.
 */
void sha256_init(Sha256Context* ctx) {
    ctx->h[0] = 0x6a09e667u;  /* sqrt(2) */
    ctx->h[1] = 0xbb67ae85u;  /* sqrt(3) */
    ctx->h[2] = 0x3c6ef372u;  /* sqrt(5) */
    ctx->h[3] = 0xa54ff53au;  /* sqrt(7) */
    ctx->h[4] = 0x510e527fu;  /* sqrt(11) */
    ctx->h[5] = 0x9b05688cu;  /* sqrt(13) */
    ctx->h[6] = 0x1f83d9abu;  /* sqrt(17) */
    ctx->h[7] = 0x5be0cd19u;  /* sqrt(19) */
    ctx->buffer_size = 0;     /* No data in buffer yet */
    ctx->total_len = 0;       /* No data processed yet */
}

/*
 * Add data to the hash.
 *
 * Handles partial blocks by buffering data until we have 64 bytes.
 */
void sha256_update(Sha256Context* ctx, const uint8_t* data, size_t len) {
    ctx->total_len += len;  /* Track total message length */
    size_t offset = 0;

    /* If we have leftover data in buffer, try to complete a block */
    if (ctx->buffer_size > 0) {
        size_t to_copy = 64 - ctx->buffer_size;  /* Bytes needed to fill buffer */
        if (to_copy > len) to_copy = len;        /* Don't copy more than we have */

        memcpy(ctx->buffer + ctx->buffer_size, data, to_copy);
        ctx->buffer_size += to_copy;
        offset += to_copy;

        /* If buffer is now full, process it */
        if (ctx->buffer_size == 64) {
            sha256_process_block(ctx, ctx->buffer);
            ctx->buffer_size = 0;
        }
    }

    /* Process as many complete blocks as possible directly from input */
    while (offset + 64 <= len) {
        sha256_process_block(ctx, data + offset);
        offset += 64;
    }

    /* Buffer any remaining bytes */
    if (offset < len) {
        size_t rem = len - offset;
        memcpy(ctx->buffer, data + offset, rem);
        ctx->buffer_size = rem;
    }
}

/*
 * Finalize the hash and output the result.
 *
 * This adds the required padding:
 * 1. A '1' bit (0x80 byte - a 1 followed by 7 zeros)
 * 2. Zero bytes until we have 56 bytes in the last block
 * 3. The 64-bit message length in bits
 *
 * This ensures every hash is unique and can't be extended.
 */
void sha256_finalize(Sha256Context* ctx, uint8_t digest[SHA256_DIGEST_SIZE]) {
    uint64_t bit_len = ctx->total_len * 8;  /* Length in BITS */

    /* Append the '1' bit (as 0x80 = 0b10000000) */
    ctx->buffer[ctx->buffer_size++] = 0x80;

    /* If buffer now has >56 bytes, we need two final blocks */
    if (ctx->buffer_size > 56) {
        /* Pad rest of this block with zeros */
        while (ctx->buffer_size < 64) {
            ctx->buffer[ctx->buffer_size++] = 0x00;
        }
        sha256_process_block(ctx, ctx->buffer);
        ctx->buffer_size = 0;  /* Start fresh block for length */
    }

    /* Pad with zeros until we have 56 bytes */
    while (ctx->buffer_size < 56) {
        ctx->buffer[ctx->buffer_size++] = 0x00;
    }

    /* Append the 64-bit message length in bits */
    store_be64(ctx->buffer + 56, bit_len);

    /* Process the final block */
    sha256_process_block(ctx, ctx->buffer);

    /* Output the hash (h[0..7] as big-endian bytes) */
    for (size_t i = 0; i < 8; ++i) {
        store_be32(digest + i * 4, ctx->h[i]);
    }

    /* Reset context for potential reuse */
    sha256_init(ctx);
}

/*
 * Convenience function: hash data in one call.
 */
void sha256_hash(const uint8_t* data, size_t len, uint8_t digest[SHA256_DIGEST_SIZE]) {
    Sha256Context ctx;
    sha256_init(&ctx);
    sha256_update(&ctx, data, len);
    sha256_finalize(&ctx, digest);
}
