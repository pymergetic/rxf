/* pymergetic.rxf.intrinsic.band.write — the unit.
 *
 * The header is the ABI (write.h); this unit includes it and the
 * package faces it needs: the shared header walk of core.
 */
#include "pymergetic/rxf/intrinsic/band/write.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_band_write(
    uint8_t *band, size_t band_len, size_t *io_frontier, const uint8_t *obj, size_t obj_len,
    size_t *out_off
) {
    if ((obj_len & 7u) != 0u) {
        return -1; /* an object is padded to 8 (object/index.md) */
    }
    if (*io_frontier > band_len) {
        return -1;
    }
    if (obj_len > band_len - *io_frontier) {
        return -1; /* the room is missing */
    }
    size_t at = *io_frontier;
    for (size_t i = 0; i < obj_len; ++i) {
        pymergetic_rxf_intrinsic_core_byte_set(band + at + i, obj[i]);
    }
    *out_off = at;
    *io_frontier = at + obj_len;
    return 0;
}
