/*
 * =============================================================================
 * HMAC_SHA256.H - Hash-based Message Authentication Code
 * =============================================================================
 *
 * MINDSET:
 * --------
 * Plain hashing (SHA-256) can verify data wasn't corrupted, but anyone can
 * compute a hash. HMAC adds a SECRET KEY to prove who sent the message.
 *
 * PROBLEM IT SOLVES:
 * ------------------
 * Imagine Alice sends Bob a message: "Transfer $100 to Carol"
 *
 * Without HMAC:
 *   - Eve intercepts and changes it to "Transfer $1000 to Eve"
 *   - Eve computes new hash
 *   - Bob can't tell it was modified!
 *
 * With HMAC:
 *   - Alice computes HMAC using shared secret key
 *   - Eve doesn't know the key, can't compute valid HMAC for modified message
 *   - Bob verifies HMAC with same key, detects tampering!
 *
 * HOW HMAC WORKS:
 * ---------------
 * HMAC(key, message) = Hash((key ⊕ opad) || Hash((key ⊕ ipad) || message))
 *
 * Where:
 *   - ⊕ is XOR (exclusive or)
 *   - || is concatenation
 *   - ipad = 0x36 repeated 64 times
 *   - opad = 0x5c repeated 64 times
 *
 * Simplified:
 * 1. Prepare key (pad to 64 bytes, or hash if longer)
 * 2. XOR key with ipad, prepend to message, hash → inner_hash
 * 3. XOR key with opad, prepend to inner_hash, hash → final HMAC
 *
 * This double-hashing structure prevents "length extension attacks"
 * that can affect plain hash(key || message).
 */

#ifndef CARELINK_CRYPTO_HMAC_SHA256_H
#define CARELINK_CRYPTO_HMAC_SHA256_H

#include "sha256.h"  /* We use SHA-256 as the underlying hash */

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Compute HMAC-SHA256.
 *
 * Parameters:
 *   key         - The secret key (shared between sender and receiver)
 *   key_len     - Length of key in bytes (any length works, but 32+ recommended)
 *   message     - The data to authenticate
 *   message_len - Length of message in bytes
 *   digest      - Output: 32-byte authentication tag
 *
 * Usage example:
 *   uint8_t key[] = "my-secret-key";
 *   uint8_t data[] = "important message";
 *   uint8_t tag[32];
 *   hmac_sha256(key, strlen(key), data, strlen(data), tag);
 *   // Send data + tag to receiver
 *   // Receiver computes HMAC with same key, compares tags
 */
void hmac_sha256(const uint8_t* key, size_t key_len,
                 const uint8_t* message, size_t message_len,
                 uint8_t digest[SHA256_DIGEST_SIZE]);

#ifdef __cplusplus
}
#endif

#endif /* CARELINK_CRYPTO_HMAC_SHA256_H */
