#include "device.h"
#include <string.h>

static uint32_t device_rand(Device* dev) {
    dev->rng_state = dev->rng_state * 1103515245 + 12345;
    return (dev->rng_state >> 16) & 0x7fff;
}

static void device_random_nonce8(Device* dev, uint8_t nonce[8]) {
    for (int i = 0; i < 8; ++i) {
        nonce[i] = (uint8_t)(device_rand(dev) & 0xff);
    }
}

static bool event_queue_push(Device* dev, DeviceEvent ev) {
    if (dev->event_count >= DEVICE_EVENT_QUEUE_SIZE) return false;
    dev->events[dev->event_head] = ev;
    dev->event_head = (dev->event_head + 1) % DEVICE_EVENT_QUEUE_SIZE;
    dev->event_count++;
    return true;
}

static bool event_queue_pop(Device* dev, DeviceEvent* out) {
    if (dev->event_count == 0) return false;
    *out = dev->events[dev->event_tail];
    dev->event_tail = (dev->event_tail + 1) % DEVICE_EVENT_QUEUE_SIZE;
    dev->event_count--;
    return true;
}

static DataMessage make_data_msg(uint32_t seq, const Payload* p, const uint8_t session_key[32]) {
    DataMessage msg = {0};
    msg.seq = seq;
    msg.payload_len = p->len;
    memcpy(msg.payload, p->bytes, p->len);
    data_tag(session_key, seq, msg.payload, msg.payload_len, msg.tag);
    return msg;
}

void device_init(Device* dev, Scheduler* scheduler, Logger* log, PowerTracker* power,
                 LinkEndpoint* radio, DeviceConfig cfg) {
    memset(dev, 0, sizeof(Device));
    dev->scheduler = scheduler;
    dev->log = log;
    dev->power = power;
    dev->radio = radio;
    dev->cfg = cfg;
    dev->rng_state = 0xD3C1CE;

    dev->status.device_id = cfg.device_id;
    dev->status.adv_interval_ms = cfg.adv_interval_ms;
    dev->status.conn_interval_ms = cfg.conn_interval_ms;

    dev->link_state = DEVICE_LINK_STATE_ADVERTISING;
    dev->has_session_key = false;
}

void device_start(Device* dev) {
    scheduler_spawn(dev->scheduler, device_sensor_task, dev, "sensor", 1);
    scheduler_spawn(dev->scheduler, device_radio_rx_task, dev, "radio_rx", 3);
    scheduler_spawn(dev->scheduler, device_radio_tx_task, dev, "radio_tx", 2);
}

void device_inject_fall(Device* dev) {
    event_queue_push(dev, DEVICE_EVENT_FALL_DETECTED);
}

void device_press_button(Device* dev) {
    event_queue_push(dev, DEVICE_EVENT_BUTTON_PRESSED);
}

void device_disconnect(Device* dev) {
    dev->link_state = DEVICE_LINK_STATE_ADVERTISING;
    dev->has_session_key = false;
    dev->status.connected = false;
    dev->status.handshake_complete = false;
    dev->status.tx_seq = 0;
    dev->status.rx_seq = 0;
    power_tracker_set_radio_mode(dev->power, RADIO_MODE_OFF);
    logger_logf(dev->log, scheduler_now(dev->scheduler), LOG_LEVEL_WARN, "[device] disconnected");
}

DeviceStatus device_get_status(const Device* dev) {
    return dev->status;
}

static void handle_connect_request(Device* dev, const ConnectRequest* req) {
    if (dev->link_state != DEVICE_LINK_STATE_ADVERTISING) return;

    memcpy(dev->server_nonce, req->server_nonce, 8);
    dev->status.conn_interval_ms = req->conn_interval_ms;

    uint8_t tag[32];
    connect_ack_tag(dev->cfg.psk, 16, dev->cfg.device_id, dev->device_nonce, dev->server_nonce, tag);

    ConnectAck ack = {0};
    memcpy(ack.tag, tag, 32);

    derive_session_key(dev->cfg.psk, 16, dev->device_nonce, dev->server_nonce, dev->session_key);
    dev->has_session_key = true;

    power_tracker_set_radio_mode(dev->power, RADIO_MODE_TX);

    Packet pkt = {0};
    pkt.type = PACKET_TYPE_CONNECT_ACK;
    pkt.data.connect_ack = ack;
    link_endpoint_send(dev->radio, pkt);

    power_tracker_set_radio_mode(dev->power, RADIO_MODE_RX);

    dev->link_state = DEVICE_LINK_STATE_HANDSHAKING;
    dev->handshake_deadline = scheduler_now(dev->scheduler) + SIM_S(2);

    logger_logf(dev->log, scheduler_now(dev->scheduler), LOG_LEVEL_INFO, "[device] connect_req received");
}

static void handle_server_data(Device* dev, const DataMessage* msg) {
    if (!dev->has_session_key) return;

    if (!verify_data_tag(dev->session_key, msg->seq, msg->payload, msg->payload_len, msg->tag)) {
        logger_logf(dev->log, scheduler_now(dev->scheduler), LOG_LEVEL_WARN, "[device] bad tag");
        return;
    }

    dev->status.rx_seq = msg->seq;

    if (dev->link_state == DEVICE_LINK_STATE_HANDSHAKING) {
        dev->link_state = DEVICE_LINK_STATE_CONNECTED;
        dev->status.handshake_complete = true;
        dev->status.connected = true;
        logger_logf(dev->log, scheduler_now(dev->scheduler), LOG_LEVEL_INFO, "[device] connected");
    }

    Command cmd;
    if (decode_command(msg->payload, msg->payload_len, &cmd)) {
        if (cmd.code == CMD_SET_CONN_INTERVAL_MS) {
            dev->status.conn_interval_ms = cmd.value;
            logger_logf(dev->log, scheduler_now(dev->scheduler), LOG_LEVEL_INFO,
                       "[device] set conn_interval=%ums", dev->status.conn_interval_ms);
        }
    }
}

static void handle_packet(Device* dev, const Packet* pkt) {
    switch (pkt->type) {
        case PACKET_TYPE_CONNECT_REQUEST:
            handle_connect_request(dev, &pkt->data.connect_req);
            break;
        case PACKET_TYPE_DATA_MESSAGE:
            handle_server_data(dev, &pkt->data.data_msg);
            break;
        default:
            break;
    }
}

SimDuration device_sensor_task(Scheduler* sched, void* user_data) {
    Device* dev = (Device*)user_data;

    switch (dev->sensor_phase) {
        case 0:
            power_tracker_set_sensor_active(dev->power, true);
            scheduler_do_work(sched, 600);
            dev->sensor_phase = 1;
            return -1; /* yield */
        case 1:
            power_tracker_set_sensor_active(dev->power, false);
            dev->sensor_phase = 0;
            return SIM_MS(100);
        default:
            dev->sensor_phase = 0;
            return SIM_MS(100);
    }
}

SimDuration device_radio_rx_task(Scheduler* sched, void* user_data) {
    Device* dev = (Device*)user_data;
    (void)sched;

    Packet pkt;
    if (link_endpoint_try_receive(dev->radio, &pkt)) {
        handle_packet(dev, &pkt);
    }

    return SIM_MS(10); /* Poll every 10ms */
}

SimDuration device_radio_tx_task(Scheduler* sched, void* user_data) {
    Device* dev = (Device*)user_data;

    if (dev->link_state == DEVICE_LINK_STATE_ADVERTISING) {
        device_random_nonce8(dev, dev->device_nonce);

        uint8_t battery = (uint8_t)power_tracker_battery_percent(dev->power);

        Advertisement adv = {0};
        adv.device_id = dev->cfg.device_id;
        memcpy(adv.device_nonce, dev->device_nonce, 8);
        adv.battery_percent = battery;

        power_tracker_set_radio_mode(dev->power, RADIO_MODE_TX);
        scheduler_do_work(sched, 400);

        Packet pkt = {0};
        pkt.type = PACKET_TYPE_ADVERTISEMENT;
        pkt.data.adv = adv;
        link_endpoint_send(dev->radio, pkt);

        power_tracker_set_radio_mode(dev->power, RADIO_MODE_OFF);

        return SIM_MS(dev->status.adv_interval_ms);
    }

    if (dev->link_state == DEVICE_LINK_STATE_HANDSHAKING) {
        power_tracker_set_radio_mode(dev->power, RADIO_MODE_RX);
        if (scheduler_now(sched) >= dev->handshake_deadline) {
            logger_logf(dev->log, scheduler_now(sched), LOG_LEVEL_WARN,
                       "[device] handshake timeout -> advertising");
            device_disconnect(dev);
        }
        return SIM_MS(50);
    }

    /* Connected */
    power_tracker_set_radio_mode(dev->power, RADIO_MODE_RX);
    if (!dev->has_session_key) {
        device_disconnect(dev);
        return SIM_MS(50);
    }

    DeviceEvent ev;
    bool has_event = event_queue_pop(dev, &ev);

    Payload payload;
    if (has_event) {
        payload = make_event(ev == DEVICE_EVENT_FALL_DETECTED ? EVENT_FALL_DETECTED : EVENT_BUTTON_PRESSED);
    } else {
        payload = make_telemetry((uint8_t)power_tracker_battery_percent(dev->power));
    }

    uint32_t seq = ++dev->status.tx_seq;
    DataMessage msg = make_data_msg(seq, &payload, dev->session_key);

    power_tracker_set_radio_mode(dev->power, RADIO_MODE_TX);
    scheduler_do_work(sched, 800);

    Packet pkt = {0};
    pkt.type = PACKET_TYPE_DATA_MESSAGE;
    pkt.data.data_msg = msg;
    link_endpoint_send(dev->radio, pkt);

    power_tracker_set_radio_mode(dev->power, RADIO_MODE_RX);

    return SIM_MS(dev->status.conn_interval_ms);
}
