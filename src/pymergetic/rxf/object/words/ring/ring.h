/* The ring: this object's place in its parent's children.
 * (object.words.ring.parent, object.words.ring.prev, object.words.ring.next)
 *
 * THE RULES: the head child's prev is the last child; next from the last returns to the
 * head. Growth: last.next = new, new.prev = last, new.next = head, head.prev = new,
 * parent's count += 1. Unhook: prev.next = next, next.prev = prev, count -= 1; when the
 * child was the head, the parent's head becomes its next (0 when the ring ends).
 *
 * THE WORDS HOLD IDS - logical names, never places; every place resolves
 * through the identity scan. The arena is the first argument, the way every
 * door takes its subject first. */
#ifndef PYMERGETIC_RXF_OBJECT_WORDS_RING_H
#define PYMERGETIC_RXF_OBJECT_WORDS_RING_H

#include "../../../id/__init__.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The ring words, at the child. */
typedef struct pymergetic_rxf_ring {
    pymergetic_rxf_id_t parent; /* the containing object */
    pymergetic_rxf_id_t prev;   /* the previous sibling (the last child, at the head) */
    pymergetic_rxf_id_t next;   /* the next sibling (back at the head, at the last) */
} pymergetic_rxf_object_words_ring_t;

/* The operations on the ring - NAMES and SHAPES only, no bodies. A name reads as its
 * path: pymergetic_rxf_object_words_ring_push is pymergetic.rxf.object.words.ring.push. */

void pymergetic_rxf_object_words_ring_push(
    uint8_t *arena, pymergetic_rxf_id_t holder, pymergetic_rxf_id_t child);

void pymergetic_rxf_object_words_ring_unhook(
    uint8_t *arena, pymergetic_rxf_id_t child); /* the child's own words answer the ring it is in */

pymergetic_rxf_id_t pymergetic_rxf_object_words_ring_find(
    uint8_t *arena, pymergetic_rxf_id_t holder, pymergetic_rxf_id_t member); /* a member by id, walking the ring once */

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_WORDS_RING_H */
