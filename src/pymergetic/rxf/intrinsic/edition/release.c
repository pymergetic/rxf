/* pymergetic.rxf.intrinsic.edition.release — the unit.
 *
 * The header is the ABI (release.h); this unit includes it and
 * the doors it calls — lookup, word_get/word_set, the layout
 * walk.
 */
#include "pymergetic/rxf/intrinsic/edition/release.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_edition_release(uint8_t *band, size_t band_len, uint64_t impl_id) {
    /* the Impl by id */
    size_t impl_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, impl_id, &impl_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + impl_off, &impl) != 0) {
        return -1;
    }

    /* the laws: reverse 0 (nothing points at this edition) */
    uint8_t c3 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 3u);
    if ((c3 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT) == 0u) {
        return -1; /* the Impl carries no reverse word */
    }
    uint64_t reverse = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            band + impl_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_REVERSE_COUNT, &reverse
        )
        != 0) {
        return -1;
    }
    if (reverse != 0u) {
        return -1; /* someone points at this edition: refused */
    }

    /* the Face through the bind */
    uint8_t c4 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 4u);
    if ((c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND) == 0u) {
        return -1;
    }
    uint64_t face_id = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            band + impl_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, &face_id
        )
        != 0) {
        return -1;
    }
    size_t face_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, face_id, &face_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t face;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + face_off, &face) != 0) {
        return -1;
    }

    /* the law: not current */
    uint8_t fc4 = pymergetic_rxf_intrinsic_core_caps_get(&face.header, 4u);
    if ((fc4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT) != 0u) {
        uint64_t current = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(
                band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                &current
            )
            != 0) {
            return -1;
        }
        if (current == impl_id) {
            return -1; /* the live edition never unhooks */
        }
    }

    /* the ring words of the Impl */
    if ((c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV) == 0u
        || (c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT) == 0u) {
        return -1;
    }
    uint64_t prev_id = 0u;
    uint64_t next_id = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            band + impl_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, &prev_id
        )
        != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_get(
            band + impl_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, &next_id
        )
        != 0) {
        return -1;
    }

    /* the neighbours close the ring */
    size_t prev_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, prev_id, &prev_off) != 0) {
        return -1;
    }
    size_t next_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, next_id, &next_off) != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_set(
            band + prev_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, next_id
        )
        != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_set(
            band + next_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, prev_id
        )
        != 0) {
        return -1;
    }

    /* the Face's count drops; head moves when it was this Impl */
    if ((fc4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD) != 0u) {
        uint64_t head = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(
                band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, &head
            )
            != 0) {
            return -1;
        }
        if (head == impl_id) {
            if (pymergetic_rxf_intrinsic_core_word_set(
                    band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD,
                    next_id
                )
                != 0) {
                return -1;
            }
        }
    }
    if ((fc4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT) != 0u) {
        uint64_t count = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(
                band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, &count
            )
            != 0) {
            return -1;
        }
        if (count == 0u) {
            return -1; /* the ring is empty: nothing to release */
        }
        if (pymergetic_rxf_intrinsic_core_word_set(
                band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT,
                count - 1u
            )
            != 0) {
            return -1;
        }
    }
    return 0;
}
