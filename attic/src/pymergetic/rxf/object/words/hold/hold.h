/* The hold words: the children an object holds, the parent's view of its ring.
 * (hold.head, hold.count)
 *
 * The child's ring words (ring.parent, ring.prev, ring.next) are the same
 * ring seen from the child; head and count are the parent's handle on it.
 * The count is a cache: the ring is the truth, and whoever links or unhooks
 * keeps it current. The name of a child is its own (identity.name_len), not
 * the hold's. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_HOLD_H
#define PYMERGETIC_RXF_OBJECT_WORDS_HOLD_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the first child of a holder, 0 when it holds nothing (the root is never a child) */
int32_t pymergetic_rxf_object_words_hold_first(
    uint8_t *arena, uint64_t holder, uint64_t *head);

/* how many children a holder holds (the cached count) */
int32_t pymergetic_rxf_object_words_hold_count(
    uint8_t *arena, uint64_t holder, uint64_t *count);

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_HOLD_H */
