#include "secure_channel.h"
#include "../crypto/hmac_sha256.h"
#include "../crypto/hkdf_sha256.h"
#include "../crypto/constant_time.h"
#include <string.h>

static void append_u32_be(uint8_t* out, size_t* offset, uint32_t v) {
    out[(*offset)++] = (uint8_t)((v >> 24) & 0xff);
    out[(*offset)++] = (uint8_t)((v >> 16) & 0xff);
    out[(*offset)++] = (uint8_t)((v >> 8) & 0xff);
    out[(*offset)++] = (uint8_t)(v & 0xff);
}

void connect_ack_tag(const uint8_t* psk, size_t psk_len,
                     uint32_t device_id,
                     const uint8_t device_nonce[8],
                     const uint8_t server_nonce[8],
                     uint8_t tag[32]) {
    uint8_t msg[4 + 8 + 8 + 5];
    size_t offset = 0;

    append_u32_be(msg, &offset, device_id);
    memcpy(msg + offset, device_nonce, 8);
    offset += 8;
    memcpy(msg + offset, server_nonce, 8);
    offset += 8;
    memcpy(msg + offset, "ACKv1", 5);
    offset += 5;

    hmac_sha256(psk, psk_len, msg, offset, tag);
}

void derive_session_key(const uint8_t* psk, size_t psk_len,
                        const uint8_t device_nonce[8],
                        const uint8_t server_nonce[8],
                        uint8_t session_key[32]) {
    uint8_t ikm[16];
    memcpy(ikm, device_nonce, 8);
    memcpy(ikm + 8, server_nonce, 8);

    const char* info = "carelink-session-v1";
    hkdf_sha256(psk, psk_len, ikm, 16, (const uint8_t*)info, strlen(info), session_key, 32);
}

void data_tag(const uint8_t session_key[32],
              uint32_t seq,
              const uint8_t* payload, size_t payload_len,
              uint8_t tag[32]) {
    uint8_t msg[4 + 64];
    size_t offset = 0;

    append_u32_be(msg, &offset, seq);
    if (payload_len > 0 && payload != NULL) {
        memcpy(msg + offset, payload, payload_len);
        offset += payload_len;
    }

    hmac_sha256(session_key, 32, msg, offset, tag);
}

bool verify_data_tag(const uint8_t session_key[32],
                     uint32_t seq,
                     const uint8_t* payload, size_t payload_len,
                     const uint8_t tag[32]) {
    uint8_t expected[32];
    data_tag(session_key, seq, payload, payload_len, expected);
    return constant_time_equal(expected, tag, 32);
}
