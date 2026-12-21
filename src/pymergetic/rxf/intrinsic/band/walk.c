/* pymergetic.rxf.intrinsic.band.walk — the unit.
 *
 * The header is the ABI (walk.h); this unit includes it and the
 * package faces it needs: the shared header walk of core.
 */
#include "pymergetic/rxf/intrinsic/band/walk.h"

#include "pymergetic/rxf/intrinsic/band/__init__.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_band_walk(
    const uint8_t *band, size_t band_len, pymergetic_rxf_intrinsic_band_walk_t *cursor,
    pymergetic_rxf_intrinsic_band_step_t *out
) {
    if (cursor->off >= cursor->end) {
        return 0; /* the walk is over */
    }
    if (cursor->end > band_len) {
        return -1; /* the bound lies outside the band */
    }

    /* the object at the cursor: its layout says its size */
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, cursor->off), &lay
        )
        != 0) {
        return -1; /* malformed: the walk stops */
    }
    if (cursor->off + lay.total_len > cursor->end) {
        return -1; /* the object runs past the frontier */
    }

    out->off = cursor->off;
    out->len = lay.total_len;

    /* the id, when the object carries identity.me (caps 2 bit 0) */
    uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&lay.header, 2u);
    if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME) != 0u) {
        size_t place;
        if (pymergetic_rxf_intrinsic_core_word_place(
                &lay, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &place
            )
            != 0) {
            return -1;
        }
        out->id = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, cursor->off + place), 8u
        );
        out->has_id = 1;
    } else {
        out->id = 0u;
        out->has_id = 0;
    }

    cursor->off += lay.total_len; /* gate to gate: the next object */
    return 1;
}
