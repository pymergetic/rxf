/* pymergetic.rxf.intrinsic.bootstrap.pack — the unit.
 *
 * The header is the ABI (pack.h); this unit includes it and the
 * package faces it needs: the snippet primitives of core.
 */
#include "pymergetic/rxf/intrinsic/bootstrap/pack.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_bootstrap_pack(
    uint8_t *image, size_t image_len, size_t seat_len,
    const uint8_t *band, size_t band_len, size_t *out_band_off
) {
    if (seat_len > image_len || band_len > image_len - seat_len) {
        return -1; /* the room is missing */
    }
    /* the band lands behind the seat bytes (intrinsics.md:
     * [seat][band] — the loader space the world words name) */
    uint8_t *at = pymergetic_rxf_intrinsic_core_ptr_add_mut(image, seat_len);
    for (size_t i = 0; i < band_len; ++i) {
        pymergetic_rxf_intrinsic_core_byte_set(at + i, band[i]);
    }
    *out_band_off = seat_len;
    return 0;
}
