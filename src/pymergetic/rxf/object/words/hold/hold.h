/* The holder: the children this object holds - the PARENT'S view of its ring.
 * (object.words.hold.head, object.words.hold.count)
 *
 * The child's ring words (ring.parent, ring.prev, ring.next) are the same ring
 * seen from the child; head and count are the parent's handle on it. The count
 * is a CACHE: the ring is the truth, whoever links or unhooks keeps it current.
 * The NAME lives with the identity (words/identity/identity.h): it answers
 * "who am I in the tree", not "what do I hold". */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_HOLD_H
#define PYMERGETIC_RXF_OBJECT_WORDS_HOLD_H

#include "../../../id/__init__.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct pymergetic_rxf_holder {
    pymergetic_rxf_id_t head; /* the first child, the ring's start point: 0 none, empty */
    uint64_t count;          /* cached: how many children the ring holds */
} pymergetic_rxf_object_words_hold_t;

/* the holder's accessors - NAMES and SHAPES only, no bodies:
 * pymergetic_rxf_object_words_hold_first is pymergetic.rxf.holder.first. */

pymergetic_rxf_id_t pymergetic_rxf_object_words_hold_first_of(
    pymergetic_rxf_id_t holder); /* the head: 0 when the ring is empty */

uint64_t pymergetic_rxf_object_words_hold_count_of(
    pymergetic_rxf_id_t holder); /* the cached count (the ring is the truth) */

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_HOLD_H */
