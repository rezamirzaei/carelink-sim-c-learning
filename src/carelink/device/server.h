#ifndef CARELINK_DEVICE_SERVER_H
#define CARELINK_DEVICE_SERVER_H

#include "app_protocol.h"
#include "../core/log.h"
#include "../core/sim_time.h"
#include "../rtos/scheduler.h"
#include "../wireless/link.h"
#include "../wireless/secure_channel.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    bool handshake_complete;
    bool connected;
    uint32_t device_id;
    uint32_t tx_seq;
    uint32_t rx_seq;
    uint8_t last_battery_percent;
} ServerStatus;

typedef struct {
    uint8_t psk[16];
    uint16_t desired_conn_interval_ms;
} ServerConfig;

typedef enum {
    SERVER_LINK_STATE_SCANNING = 0,
    SERVER_LINK_STATE_CONNECTING,
    SERVER_LINK_STATE_CONNECTED
} ServerLinkState;

typedef struct {
    Scheduler* scheduler;
    Logger* log;
    LinkEndpoint* radio;
    ServerConfig cfg;

    ServerLinkState link_state;
    SimTime connect_deadline;
    bool sent_config;

    uint8_t device_nonce[8];
    uint8_t server_nonce[8];
    uint8_t session_key[32];
    bool has_session_key;

    ServerStatus status;

    uint32_t rng_state;
} Server;

void server_init(Server* srv, Scheduler* scheduler, Logger* log, LinkEndpoint* radio, ServerConfig cfg);
void server_start(Server* srv);
ServerStatus server_get_status(const Server* srv);

/* Task functions for scheduler */
SimDuration server_radio_rx_task(Scheduler* sched, void* user_data);
SimDuration server_radio_tx_task(Scheduler* sched, void* user_data);

#ifdef __cplusplus
}
#endif

#endif /* CARELINK_DEVICE_SERVER_H */
