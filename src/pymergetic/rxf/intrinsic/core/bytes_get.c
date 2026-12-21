/* pymergetic.rxf.intrinsic.core.bytes_get — the unit.
 *
 * The header is the ABI (bytes_get.h); this unit includes it and
 * the package face (the shared header walk).
 */
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include <stddef.h>
#include <stdint.h>

int64_t pymergetic_rxf_intrinsic_core_bytes_get(
    const uint8_t *obj,
    pymergetic_rxf_intrinsic_core_bytes_which_t which,
    uint8_t *dst,
    size_t dst_len
) {
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(obj, &lay) != 0) {
        return -1;
    }
    size_t off;
    size_t len;
    switch (which) {
    case pymergetic_rxf_intrinsic_core_bytes_payload:
        off = lay.payload_off;
        len = lay.payload_bytes;
        break;
    case pymergetic_rxf_intrinsic_core_bytes_name:
        off = lay.name_off;
        len = lay.name_bytes;
        break;
    default:
        return -1;
    }
    size_t n = len < dst_len ? len : dst_len;
    const uint8_t *src = pymergetic_rxf_intrinsic_core_ptr_add(obj, off);
    for (size_t i = 0; i < n; ++i) {
        dst[i] = pymergetic_rxf_intrinsic_core_byte_get(
            pymergetic_rxf_intrinsic_core_ptr_add(src, i)
        );
    }
    return (int64_t)n;
}
