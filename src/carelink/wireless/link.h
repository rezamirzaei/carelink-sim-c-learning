#ifndef CARELINK_WIRELESS_LINK_H
#define CARELINK_WIRELESS_LINK_H

#include "packet.h"
#include "../core/sim_time.h"
#include "../core/log.h"
#include "../rtos/scheduler.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LINK_RX_QUEUE_SIZE 64

typedef struct {
    double packet_loss;
    SimDuration latency;
    SimDuration jitter;
} LinkParams;

typedef struct {
    uint64_t sent;
    uint64_t dropped;
    uint64_t delivered;
} LinkCounters;

typedef struct {
    Packet packets[LINK_RX_QUEUE_SIZE];
    size_t head;
    size_t tail;
    size_t size;
} PacketQueue;

typedef struct Link Link;

typedef struct {
    Link* link;
    Role role;
    PacketQueue rx_queue;
} LinkEndpoint;

struct Link {
    Scheduler* scheduler;
    Logger* log;
    LinkParams params;

    LinkEndpoint device;
    LinkEndpoint server;

    LinkCounters device_counters;
    LinkCounters server_counters;

    uint32_t rng_state;
};

void link_init(Link* link, Scheduler* scheduler, Logger* log);
void link_init_with_params(Link* link, Scheduler* scheduler, Logger* log, LinkParams params);
void link_set_params(Link* link, LinkParams params);
LinkParams link_get_params(const Link* link);
LinkCounters link_get_counters(const Link* link, Role role);

LinkEndpoint* link_get_device(Link* link);
LinkEndpoint* link_get_server(Link* link);

void link_endpoint_send(LinkEndpoint* ep, Packet packet);
bool link_endpoint_try_receive(LinkEndpoint* ep, Packet* out);
bool link_endpoint_has_packet(const LinkEndpoint* ep);

#ifdef __cplusplus
}
#endif

#endif /* CARELINK_WIRELESS_LINK_H */
