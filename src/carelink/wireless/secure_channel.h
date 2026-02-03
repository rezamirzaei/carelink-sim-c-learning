#ifndef CARELINK_WIRELESS_SECURE_CHANNEL_H
#define CARELINK_WIRELESS_SECURE_CHANNEL_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

void connect_ack_tag(const uint8_t* psk, size_t psk_len,
                     uint32_t device_id,
                     const uint8_t device_nonce[8],
                     const uint8_t server_nonce[8],
                     uint8_t tag[32]);

void derive_session_key(const uint8_t* psk, size_t psk_len,
                        const uint8_t device_nonce[8],
                        const uint8_t server_nonce[8],
                        uint8_t session_key[32]);

void data_tag(const uint8_t session_key[32],
              uint32_t seq,
              const uint8_t* payload, size_t payload_len,
              uint8_t tag[32]);

bool verify_data_tag(const uint8_t session_key[32],
                     uint32_t seq,
                     const uint8_t* payload, size_t payload_len,
                     const uint8_t tag[32]);

#ifdef __cplusplus
}
#endif

#endif /* CARELINK_WIRELESS_SECURE_CHANNEL_H */
