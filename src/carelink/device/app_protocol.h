#ifndef CARELINK_DEVICE_APP_PROTOCOL_H
#define CARELINK_DEVICE_APP_PROTOCOL_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    APP_MSG_TELEMETRY = 0x01,
    APP_MSG_EVENT = 0x02,
    APP_MSG_COMMAND = 0x03
} AppMsgType;

typedef enum {
    EVENT_FALL_DETECTED = 0x01,
    EVENT_BUTTON_PRESSED = 0x02
} EventCode;

typedef enum {
    CMD_SET_CONN_INTERVAL_MS = 0x01,
    CMD_REQUEST_STATUS = 0x02
} CommandCode;

typedef struct {
    CommandCode code;
    uint16_t value;
} Command;

typedef struct {
    uint8_t bytes[64];
    uint8_t len;
} Payload;

static inline Payload make_telemetry(uint8_t battery_percent) {
    Payload p = {0};
    p.bytes[0] = (uint8_t)APP_MSG_TELEMETRY;
    p.bytes[1] = battery_percent;
    p.len = 2;
    return p;
}

static inline Payload make_event(EventCode event) {
    Payload p = {0};
    p.bytes[0] = (uint8_t)APP_MSG_EVENT;
    p.bytes[1] = (uint8_t)event;
    p.len = 2;
    return p;
}

static inline Payload make_command(CommandCode code, uint16_t value) {
    Payload p = {0};
    p.bytes[0] = (uint8_t)APP_MSG_COMMAND;
    p.bytes[1] = (uint8_t)code;
    p.bytes[2] = (uint8_t)(value & 0xff);
    p.bytes[3] = (uint8_t)((value >> 8) & 0xff);
    p.len = 4;
    return p;
}

static inline bool decode_command(const uint8_t* payload, size_t len, Command* out) {
    if (len < 2) return false;
    if (payload[0] != (uint8_t)APP_MSG_COMMAND) return false;

    out->code = (CommandCode)payload[1];
    out->value = 0;
    if (len >= 4) {
        out->value = (uint16_t)payload[2] | ((uint16_t)payload[3] << 8);
    }
    return true;
}

#ifdef __cplusplus
}
#endif

#endif /* CARELINK_DEVICE_APP_PROTOCOL_H */
