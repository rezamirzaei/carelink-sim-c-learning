/*
 * =============================================================================
 * LOG.C - Logging System Implementation
 * =============================================================================
 *
 * This file implements the functions declared in log.h.
 * See log.h for the overall design and mindset.
 */

#include "log.h"      /* Our header file with declarations */
#include <stdio.h>    /* For vsnprintf - formatted string writing */
#include <stdarg.h>   /* For va_list, va_start, va_end - variable arguments */
#include <string.h>   /* For memset if needed */

/*
 * Initialize a logger to empty state.
 * All indices start at 0, size is 0.
 */
void logger_init(Logger* log) {
    log->head = 0;  /* Next write position */
    log->tail = 0;  /* Oldest entry position */
    log->size = 0;  /* No entries yet */
}

/*
 * Clear all entries - same as init.
 * We don't need to zero the entry data; just resetting indices is enough.
 */
void logger_clear(Logger* log) {
    log->head = 0;
    log->tail = 0;
    log->size = 0;
}

/*
 * Add a log entry to the buffer.
 *
 * Special behavior: if buffer is full, we OVERWRITE the oldest entry.
 * This is intentional - we always want to see the most recent logs,
 * even if it means losing ancient history.
 */
void logger_log(Logger* log, LogEntry entry) {
    /* Check if buffer is full */
    if (log->size == LOG_BUFFER_CAPACITY) {
        /* Buffer full - discard oldest entry by moving tail forward */
        log->tail = (log->tail + 1) % LOG_BUFFER_CAPACITY;
        log->size--;  /* We're about to add one, so this keeps size constant */
    }

    /* Write the new entry at head position */
    log->entries[log->head] = entry;

    /* Move head forward (with wrap-around) */
    log->head = (log->head + 1) % LOG_BUFFER_CAPACITY;

    /* Increment count */
    log->size++;
}

/*
 * Log a formatted message using printf-style formatting.
 *
 * How variable arguments work in C:
 * 1. The "..." in the function signature means "accept any additional arguments"
 * 2. va_list is a type that holds info about those arguments
 * 3. va_start(args, fmt) initializes args to point after 'fmt'
 * 4. vsnprintf uses args to get each argument as needed by format string
 * 5. va_end(args) cleans up
 *
 * Example call: logger_logf(log, now, INFO, "x=%d y=%d", 10, 20);
 * - fmt points to "x=%d y=%d"
 * - The ... captures 10 and 20
 * - vsnprintf reads them to produce "x=10 y=20"
 */
void logger_logf(Logger* log, SimTime at, LogLevel level, const char* fmt, ...) {
    LogEntry entry;        /* The entry we're building */
    entry.at = at;         /* Set timestamp */
    entry.level = level;   /* Set severity */

    /* Set up variable argument processing */
    va_list args;
    va_start(args, fmt);  /* Initialize args to point to first vararg after 'fmt' */

    /*
     * vsnprintf = "variable argument safe n printf to string"
     * - entry.message: destination buffer
     * - LOG_MESSAGE_CAPACITY: max bytes to write (prevents overflow!)
     * - fmt: format string
     * - args: the variable arguments
     *
     * The 'n' in vsnprintf is crucial - it prevents buffer overflow
     * by never writing more than n bytes.
     */
    vsnprintf(entry.message, LOG_MESSAGE_CAPACITY, fmt, args);

    va_end(args);  /* Clean up variable arguments */

    /* Now add the completed entry to the log */
    logger_log(log, entry);
}

/*
 * Copy log entries to an output array in chronological order.
 *
 * Why copy? The logger uses a ring buffer where entries wrap around.
 * Copying to a linear array makes it easy for the UI to display.
 *
 * Returns how many entries were actually copied (might be less than
 * max_entries if the log has fewer entries).
 */
size_t logger_snapshot(const Logger* log, LogEntry* out, size_t max_entries) {
    size_t count = 0;      /* How many we've copied so far */
    size_t idx = log->tail; /* Start at oldest entry */

    /* Copy entries from tail to head (oldest to newest) */
    for (size_t i = 0; i < log->size && count < max_entries; ++i) {
        out[count] = log->entries[idx];  /* Copy entry */
        count++;
        idx = (idx + 1) % LOG_BUFFER_CAPACITY;  /* Move to next, with wrap */
    }

    return count;  /* Return how many we copied */
}
