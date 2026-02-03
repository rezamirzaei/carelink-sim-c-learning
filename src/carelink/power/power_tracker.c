#include "power_tracker.h"

static PowerProfile default_profile(void) {
    PowerProfile p;
    p.sleep_mA = 0.010;
    p.cpu_active_extra_mA = 4.0;
    p.radio_rx_mA = 6.5;
    p.radio_tx_mA = 8.5;
    p.sensor_mA = 0.2;
    return p;
}

void power_tracker_init(PowerTracker* pt, double battery_capacity_mAh) {
    pt->profile = default_profile();
    pt->battery_capacity_mAh = battery_capacity_mAh;
    pt->consumed_mAh = 0.0;
    pt->radio_mode = RADIO_MODE_OFF;
    pt->sensor_active = false;
    pt->peak_current_mA = 0.0;
    pt->accumulated_mA_us = 0.0;
    pt->accumulated_time = 0;
}

void power_tracker_init_with_profile(PowerTracker* pt, PowerProfile profile, double battery_capacity_mAh) {
    pt->profile = profile;
    pt->battery_capacity_mAh = battery_capacity_mAh;
    pt->consumed_mAh = 0.0;
    pt->radio_mode = RADIO_MODE_OFF;
    pt->sensor_active = false;
    pt->peak_current_mA = 0.0;
    pt->accumulated_mA_us = 0.0;
    pt->accumulated_time = 0;
}

void power_tracker_reset(PowerTracker* pt, double battery_capacity_mAh) {
    pt->battery_capacity_mAh = battery_capacity_mAh;
    pt->consumed_mAh = 0.0;
    pt->radio_mode = RADIO_MODE_OFF;
    pt->sensor_active = false;
    pt->peak_current_mA = 0.0;
    pt->accumulated_mA_us = 0.0;
    pt->accumulated_time = 0;
}

void power_tracker_set_radio_mode(PowerTracker* pt, RadioMode mode) {
    pt->radio_mode = mode;
}

void power_tracker_set_sensor_active(PowerTracker* pt, bool active) {
    pt->sensor_active = active;
}

double power_tracker_current_mA(const PowerTracker* pt, bool cpu_active) {
    double mA = pt->profile.sleep_mA;
    if (cpu_active) {
        mA += pt->profile.cpu_active_extra_mA;
    }
    if (pt->sensor_active) {
        mA += pt->profile.sensor_mA;
    }
    switch (pt->radio_mode) {
        case RADIO_MODE_OFF:
            break;
        case RADIO_MODE_RX:
            mA += pt->profile.radio_rx_mA;
            break;
        case RADIO_MODE_TX:
            mA += pt->profile.radio_tx_mA;
            break;
    }
    return mA;
}

void power_tracker_advance(PowerTracker* pt, SimDuration dt, bool cpu_active) {
    if (dt <= 0) return;

    double mA = power_tracker_current_mA(pt, cpu_active);
    double hours = (double)dt / 1000000.0 / 3600.0;
    pt->consumed_mAh += mA * hours;
    if (pt->consumed_mAh < 0.0) pt->consumed_mAh = 0.0;

    /* Track for display - accumulate current * time */
    pt->accumulated_mA_us += mA * (double)dt;
    pt->accumulated_time += dt;

    /* Track peak current */
    if (mA > pt->peak_current_mA) {
        pt->peak_current_mA = mA;
    }
}

double power_tracker_remaining_mAh(const PowerTracker* pt) {
    double rem = pt->battery_capacity_mAh - pt->consumed_mAh;
    return rem > 0.0 ? rem : 0.0;
}

double power_tracker_battery_percent(const PowerTracker* pt) {
    if (pt->battery_capacity_mAh <= 0.0) return 0.0;
    double pct = (power_tracker_remaining_mAh(pt) / pt->battery_capacity_mAh) * 100.0;
    if (pct < 0.0) return 0.0;
    if (pct > 100.0) return 100.0;
    return pct;
}

double power_tracker_get_average_current_and_reset(PowerTracker* pt) {
    double avg = 0.0;
    if (pt->accumulated_time > 0) {
        avg = pt->accumulated_mA_us / (double)pt->accumulated_time;
    }
    /* Reset for next period */
    pt->accumulated_mA_us = 0.0;
    pt->accumulated_time = 0;
    pt->peak_current_mA = 0.0;
    return avg;
}

double power_tracker_get_peak_current(const PowerTracker* pt) {
    return pt->peak_current_mA;
}
