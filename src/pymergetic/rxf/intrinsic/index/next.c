/* pymergetic.rxf.intrinsic.index.next — the unit.
 *
 * The header is the ABI (next.h); this unit includes it and the
 * package faces it needs: the shared header walk of core.
 */
#include "pymergetic/rxf/intrinsic/index/next.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

/* The world.mint word place of the root, or -1 when the root
 * carries no mint word. */
static int mint_place(const uint8_t *band, size_t band_len, size_t *out_off, size_t *out_place) {
    if (band_len == 0u) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(band, &lay) != 0) {
        return -1;
    }
    uint8_t c6 = pymergetic_rxf_intrinsic_core_caps_get(&lay.header, 6u);
    if ((c6 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT) == 0u) {
        return -1; /* the root carries no mint word */
    }
    size_t place;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &lay, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT, &place
        )
        != 0) {
        return -1;
    }
    *out_off = 0u;
    *out_place = place;
    return 0;
}

int pymergetic_rxf_intrinsic_index_next(
    const uint8_t *band, size_t band_len, uint64_t *out_id
) {
    size_t root_off = 0u;
    size_t place = 0u;
    if (mint_place(band, band_len, &root_off, &place) != 0) {
        return -1;
    }
    *out_id = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, root_off + place), 8u
    );
    return 0;
}

int pymergetic_rxf_intrinsic_index_mint(
    uint8_t *band, size_t band_len, uint64_t *out_id
) {
    size_t root_off = 0u;
    size_t place = 0u;
    if (mint_place(band, band_len, &root_off, &place) != 0) {
        return -1;
    }
    uint64_t mint = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, root_off + place), 8u
    );
    *out_id = mint;
    /* the frontier moves under the root's gate lock (the caller
     * holds it — a world word is a root edit, groups.md) */
    pymergetic_rxf_intrinsic_core_word_write(
        pymergetic_rxf_intrinsic_core_ptr_add_mut(band, root_off + place), 8u, mint + 1u
    );
    return 0;
}
