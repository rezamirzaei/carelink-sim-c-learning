/*
 * =============================================================================
 * LOG.H - Logging System
 * =============================================================================
 *
 * MINDSET:
 * --------
 * Logging is CRITICAL for debugging embedded systems because:
 * 1. You can't easily attach a debugger to a pacemaker inside someone!
 * 2. Problems may only occur after hours/days of running
 * 3. Logs help understand the sequence of events leading to a bug
 *
 * Our logging system:
 * - Stores log entries in a ring buffer (keeps last N entries)
 * - Each entry has: timestamp, severity level, message
 * - The UI displays logs in real-time
 *
 * LOG LEVELS (from least to most severe):
 * - TRACE: Very detailed debugging (usually disabled in production)
 * - DEBUG: Detailed information for debugging
 * - INFO:  Normal operational messages
 * - WARN:  Something unexpected but not critical
 * - ERROR: Something went wrong!
 */

#ifndef CARELINK_CORE_LOG_H
#define CARELINK_CORE_LOG_H

#include "sim_time.h"  /* For SimTime - when did the event happen? */
#include <stddef.h>    /* For size_t */
#include <stdint.h>    /* For uint8_t */

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Maximum message length. 256 characters is enough for most log messages.
 * Longer messages will be truncated.
 */
#define LOG_MESSAGE_CAPACITY 256

/*
 * How many log entries to keep. 512 is enough to see recent history
 * without using too much memory. Older entries are automatically discarded.
 */
#define LOG_BUFFER_CAPACITY 512

/*
 * Log severity levels.
 * Using an enum gives us type safety - can't accidentally pass 999 as a level.
 * The values 0-4 allow easy comparison: if (level >= LOG_LEVEL_WARN) ...
 */
typedef enum {
    LOG_LEVEL_TRACE = 0,  /* Most verbose, usually disabled */
    LOG_LEVEL_DEBUG,      /* Development debugging */
    LOG_LEVEL_INFO,       /* Normal operation */
    LOG_LEVEL_WARN,       /* Unexpected but handled */
    LOG_LEVEL_ERROR       /* Something failed */
} LogLevel;

/*
 * A single log entry.
 * Contains all information about one logged event.
 */
typedef struct {
    SimTime at;                        /* When this happened (simulation time) */
    LogLevel level;                    /* Severity (INFO, WARN, etc.) */
    char message[LOG_MESSAGE_CAPACITY]; /* The actual log message text */
} LogEntry;

/*
 * The Logger - stores log entries in a ring buffer.
 *
 * Why not just use the RING_BUFFER_DEFINE macro?
 * - We need slightly different behavior (overwrite oldest when full)
 * - We need snapshot functionality for the UI
 */
typedef struct {
    LogEntry entries[LOG_BUFFER_CAPACITY];  /* Storage for log entries */
    size_t head;   /* Where next entry will be written */
    size_t tail;   /* Oldest entry still in buffer */
    size_t size;   /* Current number of entries */
} Logger;

/*
 * Initialize logger to empty state.
 * Call this once when creating a new Logger.
 */
void logger_init(Logger* log);

/*
 * Clear all log entries.
 * Useful when resetting the simulation.
 */
void logger_clear(Logger* log);

/*
 * Add a pre-built log entry.
 * If buffer is full, the oldest entry is automatically discarded.
 */
void logger_log(Logger* log, LogEntry entry);

/*
 * Log a formatted message (like printf).
 *
 * Parameters:
 *   log   - The logger to write to
 *   at    - Timestamp for this entry
 *   level - Severity level
 *   fmt   - Format string (like printf: "value = %d")
 *   ...   - Arguments for format string
 *
 * Example:
 *   logger_logf(&log, now, LOG_LEVEL_INFO, "Battery at %d%%", 85);
 */
void logger_logf(Logger* log, SimTime at, LogLevel level, const char* fmt, ...);

/*
 * Get a snapshot of all log entries for display.
 *
 * Returns entries in chronological order (oldest first).
 *
 * Parameters:
 *   log         - The logger to read from
 *   out         - Array to copy entries into
 *   max_entries - Size of the output array
 *
 * Returns: Number of entries actually copied
 *
 * Why a snapshot? The logger might be modified while we're reading it.
 * Copying to a separate array gives us a consistent view.
 */
size_t logger_snapshot(const Logger* log, LogEntry* out, size_t max_entries);

#ifdef __cplusplus
}
#endif

#endif /* CARELINK_CORE_LOG_H */
