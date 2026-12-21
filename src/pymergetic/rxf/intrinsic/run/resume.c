/* pymergetic.rxf.intrinsic.run.resume — the unit.
 *
 * The header is the ABI (resume.h); this unit includes it and the
 * doors it calls — lookup, word_read (the continuation), the
 * call door's pin.
 */
#include "pymergetic/rxf/intrinsic/run/resume.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/call.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_run_resume(
    uint8_t *band, size_t band_len, uint64_t run_id, uint64_t binary_id,
    size_t *out_continuation, uint64_t *out_count
) {
    /* the run by id */
    size_t run_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, run_id, &run_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t run;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + run_off, &run) != 0) {
        return -1;
    }
    /* the continuation word (payload offset 0, types/run.h):
     * empty means a fresh call, an offset names the resume point */
    if (run.payload_bytes < 8u) {
        return -1; /* no room for the continuation word */
    }
    uint64_t continuation = pymergetic_rxf_intrinsic_core_word_read(
        band + run_off + run.payload_off, 8u
    );
    *out_continuation = (size_t)continuation;

    /* pin the Binary (the companion of park's drop) */
    return pymergetic_rxf_intrinsic_core_call_pin(band, band_len, binary_id, out_count);
}
