/* The allocator's words: the weight, the span, the spatial band.
 * (object.words.alloc.weight, object.words.alloc.span, object.words.alloc.prev, object.words.alloc.next)
 *
 * THE MEMORY LAYER'S OWN WORDS, at an object that the band asks them of. The memory
 * is a band and the packer gravitates: what is stable and long-lived belongs at the
 * front, what is young and short-lived at the back - so an object says its WEIGHT
 * only when it has one, its SPAN only when growth slack rides at it, and its
 * neighbour's word OFFSET only across a gap. Every ABSENCE is a law, so no object
 * pays for a word the band does not ask of it (words/caps.h):
 *
 *   weight absent .. low: the packer resolves the class over the container
 *   span absent   .. the occupied words are the object's own: the caps and the
 *                    payload word say them, no slack rides at the object
 *   prev absent   .. packed dense: the predecessor ends where this object begins
 *   next absent   .. packed dense: the successor begins where this object ends
 *
 * The words speak WORD OFFSETS - the memory layer's only language, never ids: the
 * identity resolves THROUGH the allocator, never inside it. The words are the
 * packer's; the id chain (object.words.identity.*) is the logical thread above the band.
 * FREED SMASHES: a released object's words are wreckage, and a stale anchor is
 * never walked, loudly. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_ALLOC_H
#define PYMERGETIC_RXF_OBJECT_WORDS_ALLOC_H

#include "../../../id/__init__.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct pymergetic_rxf_alloc {
    uint64_t weight; /* the packer's weight: the higher, the further forward it belongs */
    uint64_t span;   /* the words this object occupies, growth slack included */
    uint64_t prev;   /* the predecessor's word offset - an anchor over a gap */
    uint64_t next;   /* the successor's word offset - an anchor over a gap */
} pymergetic_rxf_object_words_alloc_t;

/* the allocator words' accessors - NAMES and SHAPES only, no bodies:
 * pymergetic_rxf_object_words_alloc_weight_of is pymergetic.rxf.object.header.alloc.weight_of.
 * Every accessor answers the word's absence by its law: the weight as low, the span
 * as the object's own words, the neighbour as packed dense. */

uint64_t pymergetic_rxf_object_words_alloc_weight_of(
    pymergetic_rxf_id_t object); /* the weight word; absent: low - the packer resolves
                                    the class over the container */

uint64_t pymergetic_rxf_object_words_alloc_span_of(
    pymergetic_rxf_id_t object); /* the occupied words, slack included; absent: the
                                    object's own words, the caps and the payload word
                                    say them */

uint64_t pymergetic_rxf_object_words_alloc_prev_of(
    pymergetic_rxf_id_t object); /* the predecessor's word offset; absent: packed
                                    dense - the predecessor ends where this object
                                    begins */

uint64_t pymergetic_rxf_object_words_alloc_next_of(
    pymergetic_rxf_id_t object); /* the successor's word offset; absent: packed
                                    dense - the successor begins where this object
                                    ends */

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_ALLOC_H */
