/* An object's identity.
 *
 * One flat 64-bit space, on every platform including the 32-bit ones: an id is not an address,
 * so its width never follows the seat. Ids are never reused, so a stale id is simply dead.
 */
#ifndef PYMERGETIC_RXF_ID_H
#define PYMERGETIC_RXF_ID_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint64_t pymergetic_rxf_id_t; /* an object's identity, one flat space, never reused */

/* the none id: no object at all (a field's "not set", a search's "not found") */
#define PYMERGETIC_RXF_ID_NONE ((pymergetic_rxf_id_t)0)

/* The id's one operation - NAMES and SHAPES only, no body. An id IS the reference:
 * whoever holds it, has it; nothing turns an id into an id. What one may ASK of an id
 * is its object's type word. */
pymergetic_rxf_id_t pymergetic_rxf_id_type_of(
    pymergetic_rxf_id_t object); /* the object's type word, answered as an id */

#ifdef __cplusplus
}
#endif
#endif /* PYMERGETIC_RXF_ID_H */
