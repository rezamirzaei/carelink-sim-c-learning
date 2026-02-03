/*
 * =============================================================================
 * RING_BUFFER.H - Circular Buffer (Ring Buffer) Data Structure
 * =============================================================================
 *
 * MINDSET:
 * --------
 * A ring buffer is a fixed-size queue that "wraps around" when it reaches the end.
 * It's perfect for:
 * - Log messages (keep last N entries, discard oldest)
 * - Packet queues (producer adds, consumer removes)
 * - Any FIFO (First-In-First-Out) data flow
 *
 * Visual representation of a ring buffer with capacity 8:
 *
 *   Indices:    0   1   2   3   4   5   6   7
 *              ┌───┬───┬───┬───┬───┬───┬───┬───┐
 *   Data:      │ A │ B │ C │   │   │   │   │   │
 *              └───┴───┴───┴───┴───┴───┴───┴───┘
 *                ↑           ↑
 *               tail        head
 *               (read)      (write)
 *
 * - 'head' points to where the NEXT item will be written
 * - 'tail' points to where the NEXT item will be read
 * - Items are read in the order they were written (FIFO)
 *
 * When head reaches the end, it "wraps around" to index 0:
 *
 *   Indices:    0   1   2   3   4   5   6   7
 *              ┌───┬───┬───┬───┬───┬───┬───┬───┐
 *   Data:      │ H │   │   │   │ E │ F │ G │   │
 *              └───┴───┴───┴───┴───┴───┴───┴───┘
 *                  ↑           ↑
 *                 head        tail
 *
 * WHY USE A MACRO?
 * ----------------
 * In C, we don't have templates like C++. To create ring buffers for
 * different data types (Packet, LogEntry, int, etc.), we use a macro
 * that generates the struct and functions for each type.
 *
 * This is like a "code template" - the preprocessor copies the code
 * and substitutes the type and name wherever it's used.
 */

#ifndef CARELINK_CORE_RING_BUFFER_H
#define CARELINK_CORE_RING_BUFFER_H

#include <stddef.h>   /* For size_t */
#include <stdbool.h>  /* For bool, true, false */

#ifdef __cplusplus
extern "C" {
#endif

/*
 * RING_BUFFER_DEFINE macro
 *
 * Parameters:
 *   name     - Name for this ring buffer type (e.g., PacketQueue)
 *   type     - Type of elements to store (e.g., Packet)
 *   capacity - Maximum number of elements
 *
 * This macro generates:
 *   1. A typedef struct named 'name'
 *   2. Functions: name_init, name_empty, name_full, name_push, name_pop
 *
 * Example usage:
 *   RING_BUFFER_DEFINE(IntQueue, int, 16)
 *
 *   // This creates:
 *   // typedef struct { int data[16]; ... } IntQueue;
 *   // void IntQueue_init(IntQueue* rb);
 *   // bool IntQueue_push(IntQueue* rb, int value);
 *   // etc.
 */
#define RING_BUFFER_DEFINE(name, type, capacity) \
\
/* The ring buffer structure */ \
typedef struct { \
    type data[capacity];  /* Array holding the actual data */ \
    size_t head;          /* Index where next push() writes */ \
    size_t tail;          /* Index where next pop() reads */ \
    size_t size;          /* Current number of items (0 to capacity) */ \
} name; \
\
/* Initialize ring buffer to empty state */ \
static inline void name##_init(name* rb) { \
    rb->head = 0;  /* Start writing at index 0 */ \
    rb->tail = 0;  /* Start reading at index 0 */ \
    rb->size = 0;  /* No items yet */ \
} \
\
/* Check if buffer is empty (nothing to read) */ \
static inline bool name##_empty(const name* rb) { \
    return rb->size == 0; \
} \
\
/* Check if buffer is full (can't write more) */ \
static inline bool name##_full(const name* rb) { \
    return rb->size == capacity; \
} \
\
/* Add an item to the buffer (returns false if full) */ \
static inline bool name##_push(name* rb, type value) { \
    /* If buffer is full, we can't add more */ \
    if (rb->size == capacity) return false; \
    \
    /* Store the value at the current head position */ \
    rb->data[rb->head] = value; \
    \
    /* Move head forward, wrapping around if needed */ \
    /* The % operator gives remainder: 7 % 8 = 7, 8 % 8 = 0 */ \
    rb->head = (rb->head + 1) % capacity; \
    \
    /* Increment item count */ \
    rb->size++; \
    \
    return true;  /* Success! */ \
} \
\
/* Remove an item from the buffer (returns false if empty) */ \
static inline bool name##_pop(name* rb, type* out) { \
    /* If buffer is empty, nothing to read */ \
    if (rb->size == 0) return false; \
    \
    /* Copy the value at tail to the output */ \
    *out = rb->data[rb->tail]; \
    \
    /* Move tail forward, wrapping around if needed */ \
    rb->tail = (rb->tail + 1) % capacity; \
    \
    /* Decrement item count */ \
    rb->size--; \
    \
    return true;  /* Success! */ \
}

/*
 * Note: The backslash (\) at the end of each line continues the macro.
 * The ## operator concatenates tokens: name##_init becomes IntQueue_init
 */

#ifdef __cplusplus
}
#endif

#endif /* CARELINK_CORE_RING_BUFFER_H */
