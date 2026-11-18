/* An object's identity.
 *
 * One flat 64-bit space, on every platform including the 32-bit ones: an id
 * is not an address, so its width never follows the seat. Ids are never
 * reused, so a stale id is simply dead. The root is 0; everything else is
 * counted by the world's mint (object/root.h). What may be asked of an id
 * (where it lives, what comes next in the circle) is the identity's business,
 * in object/words/identity/identity.h: an id alone knows nothing. */
#ifndef PYMERGETIC_RXF_ID_H
#define PYMERGETIC_RXF_ID_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint64_t pymergetic_rxf_id_t; /* an object's identity, one flat space, never reused */

/* the none id: no object at all (a field's "not set", a search's "not found").
 * It is also the id of the root, which is never anybody's child or sibling,
 * so in a ring or a hold word 0 reads as "none". */
#define PYMERGETIC_RXF_ID_NONE ((pymergetic_rxf_id_t)0)

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_ID_H */
