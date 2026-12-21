/* pymergetic.rxf.intrinsic.band.open — the unit.
 *
 * The header is the ABI (open.h); this unit includes it and the
 * package faces it needs: the shared header walk of core.
 */
#include "pymergetic/rxf/intrinsic/band/open.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/band/__init__.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_band_open(
    const uint8_t *band, size_t band_len, pymergetic_rxf_intrinsic_band_opened_t *out
) {
    /* the root is the band's first object (id-index.md: the root is
     * the first alloc object; byte 0 of the band is its gate) */
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(band, &lay) != 0) {
        return -1; /* malformed root */
    }
    if (band_len < lay.total_len) {
        return -1; /* the root does not fit what the caller says */
    }

    /* the magic stamp: the root must carry magic.value (caps 6 bit 7)
     * and it must be the word of a band (magic.md) */
    uint8_t c6 = pymergetic_rxf_intrinsic_core_caps_get(&lay.header, 6u);
    if ((c6 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE) == 0u) {
        return -1; /* no stamp: not a band */
    }
    size_t place;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &lay, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE, &place
        )
        != 0) {
        return -1;
    }
    uint64_t stamp = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, place), 8u
    );
    if (stamp != PYMERGETIC_RXF_INTRINSIC_BAND_MAGIC) {
        return -1; /* different: refused */
    }

    /* the world words (groups.md): offset, size, mint, end, and the
     * border weight of the root — each at its derived place, when
     * the root carries it */
    out->band = band;
    out->band_len = band_len;
    out->root_off = 0u;
    out->world_offset = 0u;
    out->world_size = 0u;
    out->world_mint = 0u;
    out->world_end = 0u;
    out->border_weight = 0u;

    static const uint8_t world_bits[4] = {
        PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET,
        PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE,
        PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT,
        PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_END,
    };
    for (unsigned i = 0; i < 4u; ++i) {
        if ((c6 & world_bits[i]) == 0u) {
            continue; /* the root does not carry this word */
        }
        if (pymergetic_rxf_intrinsic_core_word_place(&lay, 6u, world_bits[i], &place) != 0) {
            return -1;
        }
        uint64_t word = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, place), 8u
        );
        switch (world_bits[i]) {
        case PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET: out->world_offset = word; break;
        case PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE: out->world_size = word; break;
        case PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT: out->world_mint = word; break;
        case PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_END: out->world_end = word; break;
        default: break;
        }
    }
    if ((c6 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT) != 0u) {
        if (pymergetic_rxf_intrinsic_core_word_place(
                &lay, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT, &place
            )
            != 0) {
            return -1;
        }
        out->border_weight = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, place), 8u
        );
    }

    /* the frontier check: the world words describe the band the
     * caller handed in — world.size above the buffer is a lie */
    if (out->world_size != 0u && out->world_size > (uint64_t)band_len) {
        return -1;
    }
    return 0;
}
