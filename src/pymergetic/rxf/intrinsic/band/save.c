/* pymergetic.rxf.intrinsic.band.save — the unit.
 *
 * The header is the ABI (save.h); this unit includes it and the
 * package faces it needs: the shared header walk of core, the
 * build collector of index.
 */
#include "pymergetic/rxf/intrinsic/band/save.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/index/build.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_band_save(
    uint8_t *band, size_t band_len, size_t frontier
) {
    if (frontier > band_len) {
        return -1;
    }
    /* collect the pairs from a walk: every object that carries
     * identity.me, in rising id order */
    uint64_t pairs[2 * 512];
    pymergetic_rxf_intrinsic_index_built_t built;
    if (pymergetic_rxf_intrinsic_index_build_collect(band, frontier, pairs, 512, &built) != 0) {
        return -1;
    }
    if (!built.consistent) {
        return -1; /* ids must be unique and rising */
    }

    /* the root's table */
    pymergetic_rxf_intrinsic_core_layout_t root;
    if (pymergetic_rxf_intrinsic_core_layout_read(band, &root) != 0) {
        return -1;
    }
    uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&root.header, 2u);
    if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE) == 0u
        || (c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT) == 0u) {
        return -1; /* the root carries no table */
    }
    size_t place;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &root, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, &place
        )
        != 0) {
        return -1;
    }
    uint64_t size = pymergetic_rxf_intrinsic_core_word_read(band + place, 8u);
    if (built.count > size) {
        return -1; /* the pairs do not fit the root's table */
    }

    /* write the pairs in id order: the payload is the pairs */
    for (uint64_t i = 0; i < built.count; ++i) {
        size_t pair = root.payload_off + 16u * (size_t)i;
        if (pair + 16u > root.total_len) {
            return -1; /* the payload is smaller than the table says */
        }
        pymergetic_rxf_intrinsic_core_word_write(band + pair, 8u, pairs[2 * (size_t)i]);
        pymergetic_rxf_intrinsic_core_word_write(band + pair + 8u, 8u, pairs[2 * (size_t)i + 1u]);
    }

    /* index.count = built.count; the room behind stays */
    if (pymergetic_rxf_intrinsic_core_word_place(
            &root, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, &place
        )
        != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_word_write(band + place, 8u, built.count);

    /* world.size = the frontier: what a restart's open reads */
    uint8_t c6 = pymergetic_rxf_intrinsic_core_caps_get(&root.header, 6u);
    if ((c6 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE) != 0u) {
        if (pymergetic_rxf_intrinsic_core_word_place(
                &root, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, &place
            )
            != 0) {
            return -1;
        }
        pymergetic_rxf_intrinsic_core_word_write(band + place, 8u, (uint64_t)frontier);
    }
    return 0;
}
