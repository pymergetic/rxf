/* pymergetic.rxf.intrinsic.run.release — the unit.
 *
 * The header is the ABI (release.h); this unit includes it and
 * the doors it calls — lookup (the id door).
 */
#include "pymergetic/rxf/intrinsic/run/release.h"

#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_run_release(uint8_t *band, size_t band_len, uint64_t run_id,
                                         size_t *out_off) {
    /* the run by id — the answer is its place */
    size_t run_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, run_id, &run_off) != 0) {
        return -1;
    }
    *out_off = run_off;
    return 0;
}
