/* pymergetic.rxf.intrinsic.flow.value — the unit.
 *
 * The header is the ABI (value.h); this unit includes it and the
 * doors it calls: the mint door of index (the next id), the make
 * and write doors of core (the object), the band writer.
 */
#include "pymergetic/rxf/intrinsic/flow/value.h"

#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/index/next.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_flow_value_make(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t v,
    pymergetic_rxf_intrinsic_flow_value_made_t *out
) {
    /* the value's id */
    uint64_t id = 0u;
    if (pymergetic_rxf_intrinsic_index_mint(band, band_len, &id) != 0) {
        return -1;
    }

    /* the object: identity.me, the u64 as the one-word payload */
    pymergetic_rxf_intrinsic_core_make_t spec;
    {
        pymergetic_rxf_intrinsic_core_make_len_t empty;
        empty.type_face = 0u;
        empty.type_impl = 0u;
        empty.face_is_set = 0u;
        empty.impl_is_set = 0u;
        empty.size_short = 0u;
        empty.size_long = 0u;
        empty.payload_short = 0u;
        empty.payload_long = 0u;
        empty.trash_short = 0u;
        empty.trash_long = 0u;
        empty.name_len_is_set = 0u;
        empty.payload = 0;
        empty.payload_bytes = 0u;
        empty.name = 0;
        empty.name_bytes = 0u;
        empty.trash_bytes = 0u;
        spec.len = empty;
    }
    spec.words[0].caps_k = 2u;
    spec.words[0].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
    spec.words[0].value = id;
    spec.nwords = 1u;
    spec.pairs = 0;
    spec.pairs_bytes = 0u;
    const uint8_t *bytes = (const uint8_t *)&v; /* the u64 as payload bytes */
    spec.len.payload = bytes;
    spec.len.payload_bytes = 8u;
    spec.len.payload_long = 1u; /* an 8-byte payload */

    uint8_t obj[64];
    size_t obj_len = 0u;
    if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
        return -1;
    }
    if (obj_len > sizeof(obj)) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj)) != 0) {
        return -1;
    }
    size_t off = 0u;
    if (pymergetic_rxf_intrinsic_band_write(band, band_len, io_frontier, obj, obj_len, &off)
        != 0) {
        return -1; /* the room is missing */
    }
    out->id = id;
    out->off = off;
    return 0;
}
