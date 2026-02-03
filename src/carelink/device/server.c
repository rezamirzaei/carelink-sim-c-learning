#include "server.h"
#include "../crypto/constant_time.h"
#include <string.h>

static uint32_t server_rand(Server* srv) {
    srv->rng_state = srv->rng_state * 1103515245 + 12345;
    return (srv->rng_state >> 16) & 0x7fff;
}

static void server_random_nonce8(Server* srv, uint8_t nonce[8]) {
    for (int i = 0; i < 8; ++i) {
        nonce[i] = (uint8_t)(server_rand(srv) & 0xff);
    }
}

static DataMessage make_server_data_msg(uint32_t seq, const Payload* p, const uint8_t session_key[32]) {
    DataMessage msg = {0};
    msg.seq = seq;
    msg.payload_len = p->len;
    memcpy(msg.payload, p->bytes, p->len);
    data_tag(session_key, seq, msg.payload, msg.payload_len, msg.tag);
    return msg;
}

void server_init(Server* srv, Scheduler* scheduler, Logger* log, LinkEndpoint* radio, ServerConfig cfg) {
    memset(srv, 0, sizeof(Server));
    srv->scheduler = scheduler;
    srv->log = log;
    srv->radio = radio;
    srv->cfg = cfg;
    srv->rng_state = 0x53455256; /* "SERV" */
    srv->link_state = SERVER_LINK_STATE_SCANNING;
    srv->has_session_key = false;
}

void server_start(Server* srv) {
    scheduler_spawn(srv->scheduler, server_radio_rx_task, srv, "srv_rx", 2);
    scheduler_spawn(srv->scheduler, server_radio_tx_task, srv, "srv_tx", 1);
}

ServerStatus server_get_status(const Server* srv) {
    return srv->status;
}

static void handle_advertisement(Server* srv, const Advertisement* adv) {
    srv->status.last_battery_percent = adv->battery_percent;

    if (srv->link_state != SERVER_LINK_STATE_SCANNING) return;

    srv->status.device_id = adv->device_id;
    memcpy(srv->device_nonce, adv->device_nonce, 8);
    server_random_nonce8(srv, srv->server_nonce);

    ConnectRequest req = {0};
    memcpy(req.server_nonce, srv->server_nonce, 8);
    req.conn_interval_ms = srv->cfg.desired_conn_interval_ms;

    Packet pkt = {0};
    pkt.type = PACKET_TYPE_CONNECT_REQUEST;
    pkt.data.connect_req = req;
    link_endpoint_send(srv->radio, pkt);

    srv->link_state = SERVER_LINK_STATE_CONNECTING;
    srv->connect_deadline = scheduler_now(srv->scheduler) + SIM_S(2);

    logger_logf(srv->log, scheduler_now(srv->scheduler), LOG_LEVEL_INFO, "[server] sent connect_req");
}

static void handle_connect_ack(Server* srv, const ConnectAck* ack) {
    if (srv->link_state != SERVER_LINK_STATE_CONNECTING) return;

    uint8_t expected_tag[32];
    connect_ack_tag(srv->cfg.psk, 16, srv->status.device_id, srv->device_nonce, srv->server_nonce, expected_tag);

    if (!constant_time_equal(expected_tag, ack->tag, 32)) {
        logger_logf(srv->log, scheduler_now(srv->scheduler), LOG_LEVEL_WARN, "[server] bad connect_ack");
        return;
    }

    derive_session_key(srv->cfg.psk, 16, srv->device_nonce, srv->server_nonce, srv->session_key);
    srv->has_session_key = true;

    /* Send first authenticated packet to confirm connection */
    Payload confirm_payload = make_command(CMD_REQUEST_STATUS, 0);
    uint32_t seq = ++srv->status.tx_seq;
    DataMessage confirm_msg = make_server_data_msg(seq, &confirm_payload, srv->session_key);

    Packet pkt = {0};
    pkt.type = PACKET_TYPE_DATA_MESSAGE;
    pkt.data.data_msg = confirm_msg;
    link_endpoint_send(srv->radio, pkt);

    srv->link_state = SERVER_LINK_STATE_CONNECTED;
    srv->status.handshake_complete = true;
    srv->status.connected = true;

    logger_logf(srv->log, scheduler_now(srv->scheduler), LOG_LEVEL_INFO, "[server] connected");
}

static void handle_device_data(Server* srv, const DataMessage* msg) {
    if (!srv->has_session_key) return;

    if (!verify_data_tag(srv->session_key, msg->seq, msg->payload, msg->payload_len, msg->tag)) {
        logger_logf(srv->log, scheduler_now(srv->scheduler), LOG_LEVEL_WARN, "[server] bad tag");
        return;
    }

    srv->status.rx_seq = msg->seq;

    if (msg->payload_len >= 2 && msg->payload[0] == (uint8_t)APP_MSG_TELEMETRY) {
        srv->status.last_battery_percent = msg->payload[1];
    }

    if (msg->payload_len >= 2 && msg->payload[0] == (uint8_t)APP_MSG_EVENT) {
        EventCode ev = (EventCode)msg->payload[1];
        const char* name = (ev == EVENT_FALL_DETECTED) ? "fall" : "button";
        logger_logf(srv->log, scheduler_now(srv->scheduler), LOG_LEVEL_INFO, "[server] event=%s", name);
    }
}

static void handle_packet(Server* srv, const Packet* pkt) {
    switch (pkt->type) {
        case PACKET_TYPE_ADVERTISEMENT:
            handle_advertisement(srv, &pkt->data.adv);
            break;
        case PACKET_TYPE_CONNECT_ACK:
            handle_connect_ack(srv, &pkt->data.connect_ack);
            break;
        case PACKET_TYPE_DATA_MESSAGE:
            handle_device_data(srv, &pkt->data.data_msg);
            break;
        default:
            break;
    }
}

SimDuration server_radio_rx_task(Scheduler* sched, void* user_data) {
    Server* srv = (Server*)user_data;
    (void)sched;

    Packet pkt;
    if (link_endpoint_try_receive(srv->radio, &pkt)) {
        handle_packet(srv, &pkt);
    }

    return SIM_MS(10); /* Poll every 10ms */
}

SimDuration server_radio_tx_task(Scheduler* sched, void* user_data) {
    Server* srv = (Server*)user_data;

    if (srv->link_state == SERVER_LINK_STATE_CONNECTING && scheduler_now(sched) >= srv->connect_deadline) {
        logger_logf(srv->log, scheduler_now(sched), LOG_LEVEL_WARN, "[server] connect timeout -> scanning");
        srv->link_state = SERVER_LINK_STATE_SCANNING;
        srv->has_session_key = false;
        memset(&srv->status, 0, sizeof(ServerStatus));
        srv->sent_config = false;
    }

    if (srv->link_state == SERVER_LINK_STATE_CONNECTED && srv->has_session_key) {
        if (!srv->sent_config) {
            Payload payload = make_command(CMD_SET_CONN_INTERVAL_MS, srv->cfg.desired_conn_interval_ms);
            uint32_t seq = ++srv->status.tx_seq;
            DataMessage msg = make_server_data_msg(seq, &payload, srv->session_key);

            Packet pkt = {0};
            pkt.type = PACKET_TYPE_DATA_MESSAGE;
            pkt.data.data_msg = msg;
            link_endpoint_send(srv->radio, pkt);

            srv->sent_config = true;
            logger_logf(srv->log, scheduler_now(sched), LOG_LEVEL_INFO,
                       "[server] sent conn_interval=%ums", srv->cfg.desired_conn_interval_ms);
        }
    }

    return SIM_MS(50);
}
