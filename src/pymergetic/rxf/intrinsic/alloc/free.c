/* pymergetic.rxf.intrinsic.alloc.free — the unit.
 *
 * The header is the ABI (free.h); this unit includes it and the
 * lookup door (the id door — the free answers the place).
 */
#include "pymergetic/rxf/intrinsic/alloc/free.h"

#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_alloc_free(uint8_t *band, size_t band_len, uint64_t id,
                                        size_t *out_off) {
    size_t off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, id, &off) != 0) {
        return -1;
    }
    *out_off = off;
    return 0;
}
