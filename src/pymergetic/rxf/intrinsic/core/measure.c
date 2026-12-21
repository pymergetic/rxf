/* pymergetic.rxf.intrinsic.core.measure — the unit.
 *
 * The header is the ABI (measure.h); this unit includes it and the
 * package face (the shared header walk — the header law of
 * Intrinsic and function, docs/specs/architecture/code.md).
 */
#include "pymergetic/rxf/intrinsic/core/measure.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include <stdint.h>

int pymergetic_rxf_intrinsic_core_measure(const uint8_t *obj, uint64_t *out_size) {
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(obj, &lay) != 0) {
        return -1;
    }
    *out_size = (uint64_t)lay.total_len;
    return 0;
}
