#ifndef CARELINK_WIRELESS_PACKET_H
#define CARELINK_WIRELESS_PACKET_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    PACKET_TYPE_NONE = 0,
    PACKET_TYPE_ADVERTISEMENT,
    PACKET_TYPE_CONNECT_REQUEST,
    PACKET_TYPE_CONNECT_ACK,
    PACKET_TYPE_DATA_MESSAGE
} PacketType;

typedef enum {
    ROLE_DEVICE = 0,
    ROLE_SERVER
} Role;

typedef struct {
    uint32_t device_id;
    uint8_t device_nonce[8];
    uint8_t battery_percent;
} Advertisement;

typedef struct {
    uint8_t server_nonce[8];
    uint16_t conn_interval_ms;
} ConnectRequest;

typedef struct {
    uint8_t tag[32];
} ConnectAck;

typedef struct {
    uint32_t seq;
    uint8_t payload[64];
    uint8_t payload_len;
    uint8_t tag[32];
} DataMessage;

typedef struct {
    PacketType type;
    union {
        Advertisement adv;
        ConnectRequest connect_req;
        ConnectAck connect_ack;
        DataMessage data_msg;
    } data;
} Packet;

#ifdef __cplusplus
}
#endif

#endif /* CARELINK_WIRELESS_PACKET_H */
