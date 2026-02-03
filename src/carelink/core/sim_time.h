/*
 * =============================================================================
 * SIM_TIME.H - Simulation Time System
 * =============================================================================
 *
 * MINDSET:
 * --------
 * In a real embedded system, time is measured in hardware timer ticks.
 * Here we simulate time using microseconds (1 second = 1,000,000 microseconds).
 *
 * Why microseconds?
 * - Fine enough granularity for radio timing (packets take ~1ms)
 * - Coarse enough that numbers don't overflow quickly
 * - Easy to convert: 1ms = 1000us, 1s = 1,000,000us
 *
 * We use int64_t (64-bit signed integer) because:
 * - Can represent ~292,000 years of microseconds (plenty!)
 * - Signed allows easy subtraction (duration = end - start)
 * - 64-bit avoids overflow issues that plague 32-bit timers
 */

#ifndef CARELINK_CORE_SIM_TIME_H  /* Include guard: prevents double-inclusion */
#define CARELINK_CORE_SIM_TIME_H

#include <stdint.h>  /* For int64_t - standard fixed-width integer type */

#ifdef __cplusplus   /* Allow this C header to be used from C++ code */
extern "C" {
#endif

/*
 * SimTime: An absolute point in time (microseconds since simulation start)
 * Example: SimTime t = 5000000 means "5 seconds after simulation began"
 */
typedef int64_t SimTime;

/*
 * SimDuration: A length of time (difference between two SimTimes)
 * Example: SimDuration d = 1000 means "1 millisecond"
 *
 * Note: Same underlying type as SimTime, but semantically different.
 * SimTime = "when", SimDuration = "how long"
 */
typedef int64_t SimDuration;

/*
 * Convenience macros for creating durations.
 * These make code more readable:
 *   sleep(SIM_MS(100))  is clearer than  sleep(100000)
 *
 * SIM_MS(x) - convert milliseconds to microseconds
 * SIM_US(x) - microseconds (no conversion needed, just for clarity)
 * SIM_S(x)  - convert seconds to microseconds
 */
#define SIM_MS(x) ((SimDuration)((x) * 1000LL))      /* 1ms = 1000us */
#define SIM_US(x) ((SimDuration)(x))                  /* Already in us */
#define SIM_S(x)  ((SimDuration)((x) * 1000000LL))   /* 1s = 1,000,000us */

/*
 * LL suffix means "long long" literal - ensures the math uses 64-bit
 * arithmetic even if x is a small number like 1.
 */

#ifdef __cplusplus
}
#endif

#endif /* CARELINK_CORE_SIM_TIME_H */
