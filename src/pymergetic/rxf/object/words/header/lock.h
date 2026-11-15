/* The lock: the word an action takes over its write set. (object.sync.lock)
 *
 * Locks are taken as the action reaches the objects it writes; one who would break the
 * order is only TRIED, and when that fails the action releases what it holds and starts
 * again - nothing waits in a cycle, so there is no deadlock (docs/38 11). */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_HEADER_LOCK_H
#define PYMERGETIC_RXF_OBJECT_WORDS_HEADER_LOCK_H

#include "../../../id/__init__.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct pymergetic_rxf_lock {
    uint64_t word; /* the lock word itself (the state is the carrier's to define) */
} pymergetic_rxf_object_words_header_lock_t;

/* the lock word's accessors - NAMES and SHAPES only, no bodies:
 * pymergetic_rxf_object_words_header_lock_take is pymergetic.rxf.object.words.header.lock.take. Taken as the action reaches the
 * objects it writes; one who would break the order is only TRIED, and on failure the
 * action releases and starts again - no deadlock (docs/specs/architecture/object/index.md). */

int pymergetic_rxf_object_words_header_lock_take(
    pymergetic_rxf_id_t object); /* 1: taken, 0: busy (the caller releases and retries) */

void pymergetic_rxf_object_words_header_lock_release(
    pymergetic_rxf_id_t object);

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_HEADER_LOCK_H */
