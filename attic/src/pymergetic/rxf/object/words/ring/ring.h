/* The ring: an object's place among the children of its parent.
 * (ring.parent, ring.prev, ring.next)
 *
 * The children of a holder form a circle. The first child is the holder's
 * hold.head, its prev is the last child, and the last child's next is the
 * first one again. Pushing a child puts it at the end of the circle: the old
 * last child's next and the first child's prev become the newcomer, and the
 * holder's count grows. Unhooking cuts a child out: its neighbours point at
 * each other, the holder's head moves on when the child was the first one,
 * and the count shrinks.
 *
 * The words hold ids, never places: every id is found by the band walk of
 * the identity. A ring member therefore has an identity of its own. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_RING_H
#define PYMERGETIC_RXF_OBJECT_WORDS_RING_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* put a child at the end of the ring of a holder */
int32_t pymergetic_rxf_object_words_ring_push(
    uint8_t *arena, uint64_t holder, uint64_t child);

/* cut a child out of the ring it is in; its ring words become 0 */
int32_t pymergetic_rxf_object_words_ring_unhook(uint8_t *arena, uint64_t child);

/* the next child in the ring, the first one again when the round is over */
int32_t pymergetic_rxf_object_words_ring_next(
    uint8_t *arena, uint64_t member, uint64_t *next);

/* the child of a holder with this name, ok or missing */
int32_t pymergetic_rxf_object_words_ring_find(
    uint8_t *arena, uint64_t holder, const uint8_t *name, uint64_t name_len,
    uint64_t *member);

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_RING_H */
