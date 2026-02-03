#include "scheduler.h"
#include <string.h>

void scheduler_init(Scheduler* sched) {
    memset(sched, 0, sizeof(Scheduler));
    sched->now = 0;
    sched->stop_requested = false;
    sched->next_task_id = 1;
    sched->next_event_seq = 1;
    sched->power = NULL;
    sched->task_count = 0;
    sched->event_count = 0;
}

void scheduler_attach_power_tracker(Scheduler* sched, PowerTracker* power) {
    sched->power = power;
}

SimTime scheduler_now(const Scheduler* sched) {
    return sched->now;
}

void scheduler_request_stop(Scheduler* sched) {
    sched->stop_requested = true;
}

bool scheduler_stop_requested(const Scheduler* sched) {
    return sched->stop_requested;
}

void scheduler_spawn(Scheduler* sched, TaskFunc func, void* user_data, const char* name, int priority) {
    if (sched->task_count >= MAX_TASKS || func == NULL) {
        return;
    }

    Task* t = &sched->tasks[sched->task_count++];
    t->id = sched->next_task_id++;
    fixed_string_set(&t->name, name);
    t->priority = priority;
    t->state = TASK_STATE_READY;
    fixed_string_clear(&t->waiting_on);
    t->wake_time = sched->now;
    t->last_ran = 0;
    t->func = func;
    t->user_data = user_data;
    t->active = true;
}

static void advance_time(Scheduler* sched, SimTime target, bool cpu_active) {
    if (target <= sched->now) return;

    SimDuration delta = target - sched->now;
    if (sched->power) {
        power_tracker_advance(sched->power, delta, cpu_active);
    }
    sched->now = target;
}

static void run_due_events(Scheduler* sched) {
    for (size_t i = 0; i < sched->event_count; ) {
        ScheduledEvent* e = &sched->events[i];
        if (e->active && e->at <= sched->now) {
            if (e->fn) {
                e->fn(e->data);
            }
            e->active = false;
            /* Compact array */
            sched->events[i] = sched->events[--sched->event_count];
        } else {
            ++i;
        }
    }
}

static void pump_sleeping_tasks(Scheduler* sched) {
    for (size_t i = 0; i < sched->task_count; ++i) {
        Task* t = &sched->tasks[i];
        if (t->active && t->state == TASK_STATE_SLEEPING && t->wake_time <= sched->now) {
            t->state = TASK_STATE_READY;
            fixed_string_clear(&t->waiting_on);
        }
    }
}

static Task* find_next_ready_task(Scheduler* sched) {
    Task* best = NULL;
    for (size_t i = 0; i < sched->task_count; ++i) {
        Task* t = &sched->tasks[i];
        if (t->active && t->state == TASK_STATE_READY) {
            if (best == NULL || t->priority > best->priority) {
                best = t;
            }
        }
    }
    return best;
}

static SimTime next_wake_time(const Scheduler* sched) {
    SimTime next = -1;

    for (size_t i = 0; i < sched->task_count; ++i) {
        const Task* t = &sched->tasks[i];
        if (t->active && t->state == TASK_STATE_SLEEPING) {
            if (next < 0 || t->wake_time < next) {
                next = t->wake_time;
            }
        }
    }

    for (size_t i = 0; i < sched->event_count; ++i) {
        const ScheduledEvent* e = &sched->events[i];
        if (e->active) {
            if (next < 0 || e->at < next) {
                next = e->at;
            }
        }
    }

    return next;
}

void scheduler_run_for(Scheduler* sched, SimDuration duration) {
    scheduler_run_until(sched, sched->now + duration);
}

void scheduler_run_until(Scheduler* sched, SimTime until) {
    while (!sched->stop_requested && sched->now < until) {
        pump_sleeping_tasks(sched);
        run_due_events(sched);

        Task* t = find_next_ready_task(sched);
        if (t) {
            t->last_ran = sched->now;
            SimDuration result = t->func(sched, t->user_data);

            if (result == 0) {
                /* Task completed */
                t->state = TASK_STATE_DONE;
                t->active = false;
            } else if (result > 0) {
                /* Sleep for duration */
                t->state = TASK_STATE_SLEEPING;
                t->wake_time = sched->now + result;
            }
            /* result < 0 means yield (stay ready) */
            continue;
        }

        /* No ready tasks - advance time */
        SimTime next = next_wake_time(sched);
        if (next < 0 || next > until) {
            next = until;
        }
        if (next <= sched->now) {
            advance_time(sched, sched->now + 1, false);
        } else {
            advance_time(sched, next, false);
        }
    }
}

size_t scheduler_tasks_snapshot(const Scheduler* sched, TaskSnapshot* out, size_t max_tasks) {
    size_t count = 0;
    for (size_t i = 0; i < sched->task_count && count < max_tasks; ++i) {
        const Task* t = &sched->tasks[i];
        if (!t->active) continue;

        TaskSnapshot* s = &out[count++];
        s->id = t->id;
        strncpy(s->name, t->name.buf, FIXED_STRING_CAPACITY);
        s->priority = t->priority;
        s->state = t->state;
        strncpy(s->waiting_on, t->waiting_on.buf, FIXED_STRING_CAPACITY);
        s->wake_time = t->wake_time;
        s->last_ran = t->last_ran;
    }
    return count;
}

void scheduler_schedule_at(Scheduler* sched, SimTime when, void (*fn)(void* data), void* data) {
    if (sched->event_count >= MAX_EVENTS) return;

    ScheduledEvent* e = &sched->events[sched->event_count++];
    e->at = when;
    e->seq = sched->next_event_seq++;
    e->fn = fn;
    e->data = data;
    e->active = true;
}

void scheduler_wake_task(Scheduler* sched, uint64_t task_id) {
    for (size_t i = 0; i < sched->task_count; ++i) {
        Task* t = &sched->tasks[i];
        if (t->id == task_id && t->active) {
            t->state = TASK_STATE_READY;
            fixed_string_clear(&t->waiting_on);
            break;
        }
    }
}

void scheduler_block_task(Scheduler* sched, uint64_t task_id, const char* reason) {
    for (size_t i = 0; i < sched->task_count; ++i) {
        Task* t = &sched->tasks[i];
        if (t->id == task_id && t->active) {
            t->state = TASK_STATE_WAITING;
            fixed_string_set(&t->waiting_on, reason);
            break;
        }
    }
}

void scheduler_sleep_task(Scheduler* sched, uint64_t task_id, SimDuration duration) {
    for (size_t i = 0; i < sched->task_count; ++i) {
        Task* t = &sched->tasks[i];
        if (t->id == task_id && t->active) {
            t->state = TASK_STATE_SLEEPING;
            t->wake_time = sched->now + duration;
            break;
        }
    }
}

void scheduler_do_work(Scheduler* sched, SimDuration duration) {
    if (duration <= 0) return;
    advance_time(sched, sched->now + duration, true);
}
