#ifndef CARELINK_POWER_POWER_TRACKER_H
#define CARELINK_POWER_POWER_TRACKER_H

#include "../core/sim_time.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    RADIO_MODE_OFF = 0,
    RADIO_MODE_RX,
    RADIO_MODE_TX
} RadioMode;

typedef struct {
    double sleep_mA;
    double cpu_active_extra_mA;
    double radio_rx_mA;
    double radio_tx_mA;
    double sensor_mA;
} PowerProfile;

typedef struct {
    PowerProfile profile;
    double battery_capacity_mAh;
    double consumed_mAh;
    RadioMode radio_mode;
    bool sensor_active;

    /* Track current over time for display */
    double peak_current_mA;      /* Peak current since last reset */
    double accumulated_mA_us;    /* Accumulated mA * microseconds */
    SimDuration accumulated_time; /* Time accumulated */
} PowerTracker;

void power_tracker_init(PowerTracker* pt, double battery_capacity_mAh);
void power_tracker_init_with_profile(PowerTracker* pt, PowerProfile profile, double battery_capacity_mAh);
void power_tracker_reset(PowerTracker* pt, double battery_capacity_mAh);
void power_tracker_set_radio_mode(PowerTracker* pt, RadioMode mode);
void power_tracker_set_sensor_active(PowerTracker* pt, bool active);
void power_tracker_advance(PowerTracker* pt, SimDuration dt, bool cpu_active);
double power_tracker_current_mA(const PowerTracker* pt, bool cpu_active);
double power_tracker_remaining_mAh(const PowerTracker* pt);
double power_tracker_battery_percent(const PowerTracker* pt);

/* Get average current over accumulated period, then reset */
double power_tracker_get_average_current_and_reset(PowerTracker* pt);

/* Get peak current since last reset */
double power_tracker_get_peak_current(const PowerTracker* pt);

#ifdef __cplusplus
}
#endif

#endif /* CARELINK_POWER_POWER_TRACKER_H */
