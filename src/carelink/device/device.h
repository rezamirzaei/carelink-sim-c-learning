#ifndef CARELINK_DEVICE_DEVICE_H
#define CARELINK_DEVICE_DEVICE_H

#include "app_protocol.h"
#include "../core/log.h"
#include "../core/sim_time.h"
#include "../power/power_tracker.h"
#include "../rtos/scheduler.h"
#include "../wireless/link.h"
#include "../wireless/secure_channel.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DEVICE_EVENT_QUEUE_SIZE 16

typedef enum {
    DEVICE_EVENT_FALL_DETECTED = 1,
    DEVICE_EVENT_BUTTON_PRESSED = 2
} DeviceEvent;

typedef struct {
    bool handshake_complete;
    bool connected;
    uint32_t device_id;
    uint16_t adv_interval_ms;
    uint16_t conn_interval_ms;
    uint32_t tx_seq;
    uint32_t rx_seq;
} DeviceStatus;

typedef struct {
    uint32_t device_id;
    uint8_t psk[16];
    uint16_t adv_interval_ms;
    uint16_t conn_interval_ms;
} DeviceConfig;

typedef enum {
    DEVICE_LINK_STATE_ADVERTISING = 0,
    DEVICE_LINK_STATE_HANDSHAKING,
    DEVICE_LINK_STATE_CONNECTED
} DeviceLinkState;

typedef struct {
    Scheduler* scheduler;
    Logger* log;
    PowerTracker* power;
    LinkEndpoint* radio;
    DeviceConfig cfg;

    /* Event queue */
    DeviceEvent events[DEVICE_EVENT_QUEUE_SIZE];
    size_t event_head;
    size_t event_tail;
    size_t event_count;

    DeviceLinkState link_state;
    SimTime handshake_deadline;

    uint8_t device_nonce[8];
    uint8_t server_nonce[8];
    uint8_t session_key[32];
    bool has_session_key;

    DeviceStatus status;

    uint32_t rng_state;

    /* State machine phase tracking */
    int sensor_phase;
    int radio_rx_phase;
    int radio_tx_phase;
} Device;

void device_init(Device* dev, Scheduler* scheduler, Logger* log, PowerTracker* power,
                 LinkEndpoint* radio, DeviceConfig cfg);
void device_start(Device* dev);
void device_inject_fall(Device* dev);
void device_press_button(Device* dev);
void device_disconnect(Device* dev);
DeviceStatus device_get_status(const Device* dev);

/* Task functions for scheduler */
SimDuration device_sensor_task(Scheduler* sched, void* user_data);
SimDuration device_radio_rx_task(Scheduler* sched, void* user_data);
SimDuration device_radio_tx_task(Scheduler* sched, void* user_data);

#ifdef __cplusplus
}
#endif

#endif /* CARELINK_DEVICE_DEVICE_H */
