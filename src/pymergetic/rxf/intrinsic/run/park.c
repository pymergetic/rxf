/* pymergetic.rxf.intrinsic.run.park — the unit.
 *
 * The header is the ABI (park.h); this unit includes it and the
 * doors it calls — lookup, word_set (the continuation), the call
 * door's unpin (the law: a park is a pin drop).
 */
#include "pymergetic/rxf/intrinsic/run/park.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/call.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_run_park(
    uint8_t *band, size_t band_len, uint64_t run_id, uint64_t binary_id, size_t continuation_off,
    uint64_t *out_count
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
    /* the continuation must sit inside the payload (an offset,
     * never an address — the law of code.md) */
    if (continuation_off >= run.payload_bytes) {
        return -1;
    }
    /* write the continuation word (payload offset 0, types/run.h):
     * the word sits in the payload, the snippet primitive writes it */
    pymergetic_rxf_intrinsic_core_word_write(
        band + run_off + run.payload_off, 8u, (uint64_t)continuation_off
    );

    /* drop the pin on the Binary (use.md: -1 on the way back) */
    return pymergetic_rxf_intrinsic_core_call_unpin(band, band_len, binary_id, out_count);
}
