/* pymergetic.rxf.intrinsic.bootstrap.unpack — the unit.
 *
 * The header is the ABI (unpack.h); this unit includes it and the
 * package faces it needs: the shared scan of bootstrap and the
 * open door of band.
 */
#include "pymergetic/rxf/intrinsic/bootstrap/unpack.h"

#include "pymergetic/rxf/intrinsic/band/open.h"
#include "pymergetic/rxf/intrinsic/band/__init__.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/bootstrap/__init__.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_bootstrap_unpack(
    const uint8_t *image, size_t image_len, pymergetic_rxf_intrinsic_bootstrap_unpacked_t *out
) {
    /* the scan: the band inside the loader bytes */
    size_t band_off = 0u;
    if (pymergetic_rxf_intrinsic_bootstrap_scan(image, image_len, &band_off) != 0) {
        return -1; /* no band in this image */
    }
    /* open: the stamp and the world words of the root */
    const uint8_t *band = pymergetic_rxf_intrinsic_core_ptr_add(image, band_off);
    pymergetic_rxf_intrinsic_band_opened_t opened;
    if (pymergetic_rxf_intrinsic_band_open(band, image_len - band_off, &opened) != 0) {
        return -1;
    }
    out->band_off = band_off;
    out->opened = opened;
    return 0;
}
