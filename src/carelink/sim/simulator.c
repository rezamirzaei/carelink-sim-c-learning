#include "simulator.h"
#include <string.h>

static const uint8_t kPsk[16] = {
    0x01, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88,
    0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80
};

void simulator_init(Simulator* sim) {
    memset(sim, 0, sizeof(Simulator));

    logger_init(&sim->log);
    power_tracker_init(&sim->power, 300.0);
    scheduler_init(&sim->scheduler);
    link_init(&sim->link, &sim->scheduler, &sim->log);

    scheduler_attach_power_tracker(&sim->scheduler, &sim->power);

    DeviceConfig dev_cfg = {0};
    dev_cfg.device_id = 0xC0A11E17u;
    memcpy(dev_cfg.psk, kPsk, 16);
    dev_cfg.adv_interval_ms = 500;
    dev_cfg.conn_interval_ms = 50;

    device_init(&sim->device, &sim->scheduler, &sim->log, &sim->power,
                link_get_device(&sim->link), dev_cfg);

    ServerConfig srv_cfg = {0};
    memcpy(srv_cfg.psk, kPsk, 16);
    srv_cfg.desired_conn_interval_ms = 75;

    server_init(&sim->server, &sim->scheduler, &sim->log, link_get_server(&sim->link), srv_cfg);

    device_start(&sim->device);
    server_start(&sim->server);

    logger_logf(&sim->log, scheduler_now(&sim->scheduler), LOG_LEVEL_INFO, "CareLink simulator started");
}

void simulator_tick(Simulator* sim, SimDuration duration) {
    scheduler_run_for(&sim->scheduler, duration);
}

void simulator_inject_fall(Simulator* sim) {
    device_inject_fall(&sim->device);
}

void simulator_press_button(Simulator* sim) {
    device_press_button(&sim->device);
}

SimTime simulator_now(const Simulator* sim) {
    return scheduler_now(&sim->scheduler);
}

Logger* simulator_get_logger(Simulator* sim) {
    return &sim->log;
}

PowerTracker* simulator_get_power(Simulator* sim) {
    return &sim->power;
}

Link* simulator_get_link(Simulator* sim) {
    return &sim->link;
}

Device* simulator_get_device(Simulator* sim) {
    return &sim->device;
}

Server* simulator_get_server(Simulator* sim) {
    return &sim->server;
}

size_t simulator_get_tasks(const Simulator* sim, TaskSnapshot* out, size_t max_tasks) {
    return scheduler_tasks_snapshot(&sim->scheduler, out, max_tasks);
}
