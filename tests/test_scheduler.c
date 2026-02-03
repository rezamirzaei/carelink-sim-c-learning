#include "carelink/rtos/scheduler.h"
#include <stdio.h>

static int test_order[10];
static int test_order_idx = 0;

static SimDuration high_prio_task(Scheduler* sched, void* user_data) {
    int* phase = (int*)user_data;

    if (*phase == 0) {
        test_order[test_order_idx++] = 2;
        *phase = 1;
        return SIM_US(10);
    } else {
        test_order[test_order_idx++] = 4;
        return 0; /* done */
    }
}

static SimDuration low_prio_task(Scheduler* sched, void* user_data) {
    int* phase = (int*)user_data;

    if (*phase == 0) {
        test_order[test_order_idx++] = 1;
        *phase = 1;
        return SIM_US(5);
    } else {
        test_order[test_order_idx++] = 3;
        return 0; /* done */
    }
}

static int test_scheduler_priority_and_wake(void) {
    Scheduler sched;
    scheduler_init(&sched);

    int high_phase = 0;
    int low_phase = 0;
    test_order_idx = 0;

    /* High priority runs first, but wakes later */
    scheduler_spawn(&sched, high_prio_task, &high_phase, "high", 2);
    scheduler_spawn(&sched, low_prio_task, &low_phase, "low", 1);

    scheduler_run_for(&sched, SIM_US(20));

    /* Expected order: 2 (high first), 1 (low first), 3 (low wake at 5us), 4 (high wake at 10us) */
    int expected[] = {2, 1, 3, 4};

    if (test_order_idx != 4) {
        printf("FAIL: Expected 4 events, got %d\n", test_order_idx);
        return 1;
    }

    for (int i = 0; i < 4; ++i) {
        if (test_order[i] != expected[i]) {
            printf("FAIL: Expected order[%d]=%d, got %d\n", i, expected[i], test_order[i]);
            return 1;
        }
    }

    printf("PASS: Scheduler priority and wake times\n");
    return 0;
}

int main(void) {
    int failures = 0;
    failures += test_scheduler_priority_and_wake();

    if (failures == 0) {
        printf("\nAll scheduler tests passed!\n");
    } else {
        printf("\n%d test(s) failed!\n", failures);
    }

    return failures;
}
