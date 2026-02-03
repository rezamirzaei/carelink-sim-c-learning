/*
 * =============================================================================
 * SCHEDULER.H - Real-Time Operating System (RTOS) Task Scheduler
 * =============================================================================
 *
 * MINDSET:
 * --------
 * In a medical device, we need to do many things "at once":
 * - Monitor sensors every 100ms
 * - Send radio packets every 500ms
 * - Process incoming commands
 * - Track battery usage
 *
 * But microcontrollers only have ONE CPU - they can only do one thing at a time!
 *
 * SOLUTION: A SCHEDULER
 * ---------------------
 * The scheduler rapidly switches between tasks, giving each a small time slice.
 * This creates the ILLUSION of parallel execution.
 *
 * Think of it like a chef cooking multiple dishes:
 * - Stir the soup for 10 seconds
 * - Flip the pancake
 * - Check the oven
 * - Back to stirring the soup
 * - ...
 *
 * TASK STATES:
 * ------------
 *   READY    → Task wants to run, waiting for its turn
 *   SLEEPING → Task is waiting for time to pass (e.g., "wake me in 100ms")
 *   WAITING  → Task is blocked on something (e.g., waiting for a packet)
 *   DONE     → Task has finished and won't run again
 *
 *                    ┌──────────┐
 *           spawn    │          │ task finishes
 *        ──────────→ │  READY   │ ───────────────→ DONE
 *                    │          │
 *                    └────┬─────┘
 *                         │ ↑
 *              sleep()    │ │ timer expires
 *                         ↓ │
 *                    ┌──────────┐
 *                    │ SLEEPING │
 *                    └──────────┘
 *                         │ ↑
 *              block()    │ │ wake()
 *                         ↓ │
 *                    ┌──────────┐
 *                    │ WAITING  │
 *                    └──────────┘
 *
 * PRIORITY:
 * ---------
 * Higher priority tasks run before lower priority ones.
 * Example: Radio receive (priority 3) runs before sensor polling (priority 1)
 * because missing a radio packet is worse than a slightly delayed sensor read.
 *
 * SIMULATED TIME:
 * ---------------
 * This scheduler uses SIMULATED time, not real time.
 * We can run hours of "device time" in seconds of real time.
 * Great for testing without waiting hours!
 */

#ifndef CARELINK_RTOS_SCHEDULER_H
#define CARELINK_RTOS_SCHEDULER_H

#include "../core/sim_time.h"
#include "../core/fixed_string.h"
#include "../power/power_tracker.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Maximum number of tasks the scheduler can manage */
#define MAX_TASKS 32

/* Maximum number of timed events (callbacks scheduled for specific times) */
#define MAX_EVENTS 64

/*
 * Task states - see diagram above
 */
typedef enum {
    TASK_STATE_READY = 0,   /* Wants to run */
    TASK_STATE_SLEEPING,    /* Waiting for time to pass */
    TASK_STATE_WAITING,     /* Blocked on external event */
    TASK_STATE_DONE         /* Finished */
} TaskState;

/* Forward declaration - Scheduler is defined below, but TaskFunc needs it */
struct Scheduler;

/*
 * Task function signature.
 *
 * A task is just a function with this signature. The scheduler calls it
 * repeatedly until it returns 0 (done).
 *
 * Parameters:
 *   sched     - Pointer to scheduler (for calling scheduler functions)
 *   user_data - Custom data pointer (whatever the task needs)
 *
 * Return value:
 *   > 0  : Sleep for this many microseconds, then run again
 *   = 0  : Task is done, don't call again
 *   < 0  : Yield (let other tasks run), but stay ready
 *
 * This "callback-based" design replaces C++ coroutines with simple C functions.
 */
typedef SimDuration (*TaskFunc)(struct Scheduler* sched, void* user_data);

/*
 * A single task's state and metadata.
 */
typedef struct {
    uint64_t id;           /* Unique task ID (for debugging) */
    FixedString name;      /* Human-readable name like "sensor" */
    int priority;          /* Higher = more important */
    TaskState state;       /* Current state (READY, SLEEPING, etc.) */
    FixedString waiting_on; /* What we're waiting for (if WAITING) */
    SimTime wake_time;     /* When to wake up (if SLEEPING) */
    SimTime last_ran;      /* Last time this task executed */
    TaskFunc func;         /* The actual task function to call */
    void* user_data;       /* Custom data passed to func */
    bool active;           /* False if task slot is unused or task finished */
} Task;

/*
 * A scheduled event - a one-shot callback at a specific time.
 * Used for things like "deliver this packet in 30ms".
 */
typedef struct {
    SimTime at;            /* When to fire */
    uint64_t seq;          /* Sequence number (for ordering events at same time) */
    void (*fn)(void* data); /* Callback function */
    void* data;            /* Data to pass to callback */
    bool active;           /* False if this slot is unused */
} ScheduledEvent;

/*
 * The Scheduler - manages all tasks and time progression.
 */
typedef struct Scheduler {
    SimTime now;               /* Current simulation time */
    bool stop_requested;       /* Set true to stop the simulation */
    uint64_t next_task_id;     /* Counter for generating unique task IDs */
    uint64_t next_event_seq;   /* Counter for event ordering */

    PowerTracker* power;       /* Optional: track power consumption */

    Task tasks[MAX_TASKS];     /* Array of all tasks */
    size_t task_count;         /* How many tasks are registered */

    ScheduledEvent events[MAX_EVENTS]; /* Timed callbacks */
    size_t event_count;        /* How many events are scheduled */
} Scheduler;

/*
 * Snapshot of a task's state for UI display.
 * This is a simple copy that doesn't require understanding the full Task struct.
 */
typedef struct {
    uint64_t id;
    char name[FIXED_STRING_CAPACITY];
    int priority;
    TaskState state;
    char waiting_on[FIXED_STRING_CAPACITY];
    SimTime wake_time;
    SimTime last_ran;
} TaskSnapshot;

/* ─────────────────────────────────────────────────────────────────────────────
 * SCHEDULER FUNCTIONS
 * ───────────────────────────────────────────────────────────────────────────── */

/*
 * Initialize a new scheduler. Must be called before any other scheduler function.
 */
void scheduler_init(Scheduler* sched);

/*
 * Attach a power tracker to record energy consumption during execution.
 */
void scheduler_attach_power_tracker(Scheduler* sched, PowerTracker* power);

/*
 * Get current simulation time.
 */
SimTime scheduler_now(const Scheduler* sched);

/*
 * Request the scheduler to stop (e.g., on error or shutdown).
 */
void scheduler_request_stop(Scheduler* sched);

/*
 * Check if stop was requested.
 */
bool scheduler_stop_requested(const Scheduler* sched);

/*
 * Create a new task and add it to the scheduler.
 *
 * Parameters:
 *   sched     - The scheduler
 *   func      - Task function to call
 *   user_data - Data to pass to the function
 *   name      - Human-readable name for debugging
 *   priority  - Higher number = higher priority
 */
void scheduler_spawn(Scheduler* sched, TaskFunc func, void* user_data,
                     const char* name, int priority);

/*
 * Run the simulation for a specified duration.
 * This is the main "run" function - it executes tasks and advances time.
 */
void scheduler_run_for(Scheduler* sched, SimDuration duration);

/*
 * Run the simulation until a specific time.
 */
void scheduler_run_until(Scheduler* sched, SimTime until);

/*
 * Get a snapshot of all active tasks (for UI display).
 * Returns the number of tasks copied.
 */
size_t scheduler_tasks_snapshot(const Scheduler* sched, TaskSnapshot* out, size_t max_tasks);

/*
 * Schedule a one-shot callback at a specific time.
 * Used for delayed events like "packet arrives in 30ms".
 */
void scheduler_schedule_at(Scheduler* sched, SimTime when, void (*fn)(void* data), void* data);

/*
 * Wake a task that was in WAITING state.
 */
void scheduler_wake_task(Scheduler* sched, uint64_t task_id);

/*
 * Block a task (set to WAITING state with a reason).
 */
void scheduler_block_task(Scheduler* sched, uint64_t task_id, const char* reason);

/*
 * Put a task to sleep for a duration.
 */
void scheduler_sleep_task(Scheduler* sched, uint64_t task_id, SimDuration duration);

/*
 * Advance time while marking CPU as active (for power tracking).
 * Use this when simulating "work" that consumes power.
 */
void scheduler_do_work(Scheduler* sched, SimDuration duration);

#ifdef __cplusplus
}
#endif

#endif /* CARELINK_RTOS_SCHEDULER_H */
