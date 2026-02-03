/*
 * =============================================================================
 * FIXED_STRING.H - Fixed-Size String Type
 * =============================================================================
 *
 * MINDSET:
 * --------
 * In embedded systems, we AVOID dynamic memory allocation (malloc/free) because:
 * 1. It can fail unpredictably (out of memory)
 * 2. It fragments memory over time
 * 3. It's slow compared to stack allocation
 * 4. Memory leaks are dangerous in medical devices
 *
 * Solution: Use fixed-size arrays that are allocated on the stack or in structs.
 * This FixedString holds up to 32 characters - enough for task names, labels, etc.
 *
 * Trade-off: We waste some memory if strings are short, but we gain:
 * - Predictable memory usage
 * - No memory leaks possible
 * - Fast allocation (just struct assignment)
 */

#ifndef CARELINK_CORE_FIXED_STRING_H  /* Include guard */
#define CARELINK_CORE_FIXED_STRING_H

#include <stddef.h>  /* For size_t - unsigned type for sizes */
#include <string.h>  /* For strlen, memcpy - string manipulation */

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Maximum characters a FixedString can hold (including null terminator).
 * 32 is enough for names like "radio_rx_task" or "sensor_monitor"
 */
#define FIXED_STRING_CAPACITY 32

/*
 * FixedString structure:
 * - buf: The actual character storage (always null-terminated for safety)
 * - len: Current string length (cached for fast access, don't need strlen())
 */
typedef struct {
    char buf[FIXED_STRING_CAPACITY];  /* Character array storage */
    size_t len;                        /* Current length (not including '\0') */
} FixedString;

/*
 * Initialize a FixedString to empty.
 *
 * Why a function instead of = {0}?
 * - Explicit initialization is clearer
 * - Sets both buf[0] and len properly
 * - Can be called to "reset" an existing string
 */
static inline void fixed_string_init(FixedString* fs) {
    fs->len = 0;           /* No characters yet */
    fs->buf[0] = '\0';     /* Null terminator at start = empty string */
}

/*
 * Set a FixedString from a C string (const char*).
 *
 * This COPIES the string data - important because the source string
 * might be temporary or get modified later.
 *
 * If the source is too long, we TRUNCATE it to fit.
 * Better to have a truncated name than crash or corrupt memory!
 */
static inline void fixed_string_set(FixedString* fs, const char* str) {
    size_t slen = strlen(str);  /* Get source string length */

    /* If source is too long, truncate to fit (leaving room for '\0') */
    if (slen >= FIXED_STRING_CAPACITY) {
        slen = FIXED_STRING_CAPACITY - 1;  /* -1 for null terminator */
    }

    memcpy(fs->buf, str, slen);  /* Copy the characters */
    fs->buf[slen] = '\0';         /* Add null terminator */
    fs->len = slen;               /* Remember the length */
}

/*
 * Get a read-only C string pointer from a FixedString.
 *
 * This is safe because buf is always null-terminated.
 * The 'const' tells the compiler the string shouldn't be modified.
 */
static inline const char* fixed_string_cstr(const FixedString* fs) {
    return fs->buf;  /* Just return pointer to internal buffer */
}

/*
 * Clear a FixedString (make it empty).
 * Same as init, but named differently for clarity in code.
 */
static inline void fixed_string_clear(FixedString* fs) {
    fs->len = 0;
    fs->buf[0] = '\0';
}

/*
 * Why are these functions "static inline"?
 *
 * - static: The function is only visible in files that include this header.
 *           This prevents "multiple definition" linker errors.
 *
 * - inline: Hint to compiler to insert the function body directly at the
 *           call site, avoiding function call overhead. Good for tiny functions.
 */

#ifdef __cplusplus
}
#endif

#endif /* CARELINK_CORE_FIXED_STRING_H */
