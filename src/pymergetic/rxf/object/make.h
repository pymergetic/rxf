/* Make an object: place a spec in the arena and link it into the tree.
 *
 * The object is placed at the frontier (the fill marker of the world), the
 * frontier moves behind it. The words that name its place in the tree are
 * the arena's to give, not the spec's:
 *
 *   identity.me/prev/next   the next id, threaded at the end of the circle
 *   ring.prev/next          the place in the ring of the parent, which is
 *                           the value of ring.parent in the spec
 *   hold.head/count         start at 0
 *   alloc.span              the size of the object, when the spec sets the
 *                           role with the value 0
 *
 * Every object made has an identity and a place in the ring of a parent that
 * holds: an object without an id could not be reached, and nothing may be
 * orphaned (the root is placed by root.h, it has no parent). The parent is
 * checked before anything is written, so a refused spec leaves no trace. The
 * hold words are whole or absent. */
#ifndef PYMERGETIC_RXF_OBJECT_MAKE_H
#define PYMERGETIC_RXF_OBJECT_MAKE_H

#include "spec.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* place a spec in the arena: ok and the id, or the status of what is wrong */
int32_t pymergetic_rxf_object_make(
    uint8_t *arena, const pymergetic_rxf_object_spec_t *spec, uint64_t *id);

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_OBJECT_MAKE_H */
