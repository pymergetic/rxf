/* pymergetic.rxf.intrinsic.bootstrap.setup — the unit.
 *
 * The header is the ABI (setup.h); this unit includes it and the
 * package faces it needs: the shared header walk of core and the
 * save door of band.
 */
#include "pymergetic/rxf/intrinsic/bootstrap/setup.h"

#include "pymergetic/rxf/intrinsic/band/save.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_bootstrap_setup(
    uint8_t *band, size_t band_len, size_t frontier, uint64_t world_offset
) {
    if (frontier > band_len) {
        return -1;
    }
    /* the world words the band cannot know while it is built:
     * world.offset — where the loader put the band's first byte */
    pymergetic_rxf_intrinsic_core_layout_t root;
    if (pymergetic_rxf_intrinsic_core_layout_read(band, &root) != 0) {
        return -1;
    }
    size_t place;
    uint8_t c6 = pymergetic_rxf_intrinsic_core_caps_get(&root.header, 6u);
    if ((c6 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET) != 0u) {
        if (pymergetic_rxf_intrinsic_core_word_place(
                &root, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET, &place
            )
            != 0) {
            return -1;
        }
        pymergetic_rxf_intrinsic_core_word_write(
            pymergetic_rxf_intrinsic_core_ptr_add_mut(band, place), 8u, world_offset
        );
    }

    /* the save law: the pairs from a walk, world.size, freeze */
    return pymergetic_rxf_intrinsic_band_save(band, band_len, frontier);
}
