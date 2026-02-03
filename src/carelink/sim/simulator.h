/*
 * =============================================================================
 * SIMULATOR.H - Main Simulation Controller
 * =============================================================================
 *
 * MINDSET:
 * --------
 * The Simulator is the "glue" that connects all the pieces together:
 *
 *   ┌─────────────────────────────────────────────────────────────┐
 *   │                      SIMULATOR                              │
 *   │  ┌─────────┐  ┌─────────────┐  ┌───────────────────────┐   │
 *   │  │  Logger │  │ PowerTracker│  │      Scheduler        │   │
 *   │  └─────────┘  └─────────────┘  └───────────────────────┘   │
 *   │       │              │                    │                │
 *   │       └──────────────┼────────────────────┘                │
 *   │                      │                                      │
 *   │              ┌───────┴───────┐                             │
 *   │              │  Wireless Link │                             │
 *   │              └───────┬───────┘                             │
 *   │                      │                                      │
 *   │         ┌────────────┴────────────┐                        │
 *   │         │                         │                        │
 *   │    ┌────┴────┐              ┌────┴────┐                   │
 *   │    │  Device │◄────────────►│  Server │                   │
 *   │    └─────────┘   packets    └─────────┘                   │
 *   └─────────────────────────────────────────────────────────────┘
 *
 * WHAT EACH COMPONENT DOES:
 * -------------------------
 * - Logger:       Records events for debugging ("device connected", "packet sent")
 * - PowerTracker: Simulates battery drain based on CPU/radio activity
 * - Scheduler:    Runs tasks and manages simulation time
 * - Link:         Simulates wireless communication (with latency, packet loss)
 * - Device:       The medical device (sends health data, battery status)
 * - Server:       The cloud/phone (receives data, sends commands)
 *
 * HOW TO USE:
 * -----------
 * 1. Call simulator_init() to create and start the simulation
 * 2. Call simulator_tick() repeatedly to advance time
 * 3. Use simulator_inject_fall() etc. to trigger events
 * 4. Read status from device/server/power for UI display
 *
 * The UI (main.cpp) does this in a loop, showing the simulation in real-time.
 */

#ifndef CARELINK_SIM_SIMULATOR_H
#define CARELINK_SIM_SIMULATOR_H

#include "../core/log.h"
#include "../core/sim_time.h"
#include "../device/device.h"
#include "../device/server.h"
#include "../power/power_tracker.h"
#include "../rtos/scheduler.h"
#include "../wireless/link.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * The Simulator structure contains ALL simulation state.
 *
 * By putting everything in one struct, we can easily:
 * - Reset the simulation (just re-initialize this struct)
 * - Pass the whole simulation to functions
 * - Keep state separate from globals (good for testing)
 */
typedef struct {
    Logger log;          /* Log messages from all components */
    PowerTracker power;  /* Battery/power consumption tracking */
    Scheduler scheduler; /* Task scheduler */
    Link link;           /* Wireless link between device and server */
    Device device;       /* The medical device */
    Server server;       /* The server/phone */
} Simulator;

/*
 * Initialize a new simulation.
 *
 * This:
 * - Sets up all components with default values
 * - Connects them together
 * - Starts the device and server tasks
 * - Logs "simulation started"
 */
void simulator_init(Simulator* sim);

/*
 * Advance the simulation by a time duration.
 *
 * This is the main "tick" function called by the UI.
 * During this time, tasks will run, packets will be sent, etc.
 *
 * Example: simulator_tick(&sim, SIM_MS(20)) advances by 20ms
 */
void simulator_tick(Simulator* sim, SimDuration duration);

/*
 * Inject a simulated "fall detected" event.
 * The device will send an alert to the server.
 */
void simulator_inject_fall(Simulator* sim);

/*
 * Inject a simulated "button press" event.
 * Could trigger a manual alert or status request.
 */
void simulator_press_button(Simulator* sim);

/* ─────────────────────────────────────────────────────────────────────────────
 * ACCESSOR FUNCTIONS - Get pointers to simulation components
 * ───────────────────────────────────────────────────────────────────────────── */

/* Get current simulation time */
SimTime simulator_now(const Simulator* sim);

/* Get the logger (for reading log entries) */
Logger* simulator_get_logger(Simulator* sim);

/* Get the power tracker (for reading battery status) */
PowerTracker* simulator_get_power(Simulator* sim);

/* Get the wireless link (for adjusting packet loss, latency) */
Link* simulator_get_link(Simulator* sim);

/* Get the device (for reading device status) */
Device* simulator_get_device(Simulator* sim);

/* Get the server (for reading server status) */
Server* simulator_get_server(Simulator* sim);

/* Get snapshots of all running tasks (for UI display) */
size_t simulator_get_tasks(const Simulator* sim, TaskSnapshot* out, size_t max_tasks);

#ifdef __cplusplus
}
#endif

#endif /* CARELINK_SIM_SIMULATOR_H */
