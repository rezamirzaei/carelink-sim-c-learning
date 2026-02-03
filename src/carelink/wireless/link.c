#include "link.h"
#include <string.h>

/* Simple LCG for random numbers */
static uint32_t link_rand(Link* link) {
    link->rng_state = link->rng_state * 1103515245 + 12345;
    return (link->rng_state >> 16) & 0x7fff;
}

static double link_rand_double(Link* link) {
    return (double)link_rand(link) / 32767.0;
}

static void packet_queue_init(PacketQueue* q) {
    q->head = 0;
    q->tail = 0;
    q->size = 0;
}

static bool packet_queue_push(PacketQueue* q, Packet pkt) {
    if (q->size >= LINK_RX_QUEUE_SIZE) return false;
    q->packets[q->head] = pkt;
    q->head = (q->head + 1) % LINK_RX_QUEUE_SIZE;
    q->size++;
    return true;
}

static bool packet_queue_pop(PacketQueue* q, Packet* out) {
    if (q->size == 0) return false;
    *out = q->packets[q->tail];
    q->tail = (q->tail + 1) % LINK_RX_QUEUE_SIZE;
    q->size--;
    return true;
}

/* Delivery callback data */
typedef struct {
    PacketQueue* queue;
    Packet packet;
} DeliveryData;

static DeliveryData delivery_storage[128];
static size_t delivery_storage_idx = 0;

static void deliver_packet(void* data) {
    DeliveryData* dd = (DeliveryData*)data;
    packet_queue_push(dd->queue, dd->packet);
}

void link_init(Link* link, Scheduler* scheduler, Logger* log) {
    LinkParams params = {0.02, SIM_MS(30), SIM_MS(10)};
    link_init_with_params(link, scheduler, log, params);
}

void link_init_with_params(Link* link, Scheduler* scheduler, Logger* log, LinkParams params) {
    memset(link, 0, sizeof(Link));
    link->scheduler = scheduler;
    link->log = log;
    link->params = params;
    link->rng_state = 0xC0FFEE;

    link->device.link = link;
    link->device.role = ROLE_DEVICE;
    packet_queue_init(&link->device.rx_queue);

    link->server.link = link;
    link->server.role = ROLE_SERVER;
    packet_queue_init(&link->server.rx_queue);
}

void link_set_params(Link* link, LinkParams params) {
    link->params = params;
}

LinkParams link_get_params(const Link* link) {
    return link->params;
}

LinkCounters link_get_counters(const Link* link, Role role) {
    return (role == ROLE_DEVICE) ? link->device_counters : link->server_counters;
}

LinkEndpoint* link_get_device(Link* link) {
    return &link->device;
}

LinkEndpoint* link_get_server(Link* link) {
    return &link->server;
}

void link_endpoint_send(LinkEndpoint* ep, Packet packet) {
    Link* link = ep->link;
    LinkCounters* c = (ep->role == ROLE_DEVICE) ? &link->device_counters : &link->server_counters;
    c->sent++;

    double r = link_rand_double(link);
    if (r < link->params.packet_loss) {
        c->dropped++;
        logger_logf(link->log, scheduler_now(link->scheduler), LOG_LEVEL_WARN, "[radio] dropped packet");
        return;
    }

    PacketQueue* rx = (ep->role == ROLE_DEVICE) ? &link->server.rx_queue : &link->device.rx_queue;

    double jitter_r = link_rand_double(link);
    SimDuration jitter = (SimDuration)(jitter_r * (double)link->params.jitter);
    SimTime deliver_at = scheduler_now(link->scheduler) + link->params.latency + jitter;

    /* Store delivery data */
    DeliveryData* dd = &delivery_storage[delivery_storage_idx % 128];
    delivery_storage_idx++;
    dd->queue = rx;
    dd->packet = packet;

    scheduler_schedule_at(link->scheduler, deliver_at, deliver_packet, dd);
    c->delivered++;
}

bool link_endpoint_try_receive(LinkEndpoint* ep, Packet* out) {
    return packet_queue_pop(&ep->rx_queue, out);
}

bool link_endpoint_has_packet(const LinkEndpoint* ep) {
    return ep->rx_queue.size > 0;
}
