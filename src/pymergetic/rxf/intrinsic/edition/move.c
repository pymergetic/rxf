/* pymergetic.rxf.intrinsic.edition.move — the unit.
 *
 * The header is the ABI (move.h); this unit includes it and the
 * doors it calls — lookup (the id door), word_get/word_set (the
 * current word and the bind check).
 */
#include "pymergetic/rxf/intrinsic/edition/move.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_edition_move(uint8_t *band, size_t band_len, uint64_t face_id,
                                          uint64_t impl_id) {
    size_t face_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, face_id, &face_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t face;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + face_off, &face) != 0) {
        return -1;
    }
    uint8_t c4 = pymergetic_rxf_intrinsic_core_caps_get(&face.header, 4u);
    if ((c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT) == 0u) {
        return -1; /* the Face carries no current word */
    }

    /* the law: the move cannot point at an edition of another
     * Face — the Impl's bind must name this Face */
    size_t impl_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, impl_id, &impl_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + impl_off, &impl) != 0) {
        return -1;
    }
    uint8_t ic4 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 4u);
    if ((ic4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND) == 0u) {
        return -1; /* the Impl carries no bind */
    }
    uint64_t bind = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            band + impl_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, &bind
        )
        != 0) {
        return -1;
    }
    if (bind != face_id) {
        return -1; /* another Face's edition: refused */
    }

    /* the move: current = the Impl */
    return pymergetic_rxf_intrinsic_core_word_set(
        band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, impl_id
    );
}
