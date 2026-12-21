/* pymergetic.rxf.intrinsic.core.bytes_set — the unit.
 *
 * The header is the ABI (bytes_set.h); this unit includes it and
 * the package face (the shared header walk).
 */
#include "pymergetic/rxf/intrinsic/core/bytes_set.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include <stddef.h>
#include <stdint.h>

int64_t pymergetic_rxf_intrinsic_core_bytes_set(
    uint8_t *obj,
    pymergetic_rxf_intrinsic_core_bytes_set_which_t which,
    const uint8_t *src,
    size_t src_len
) {
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(obj, &lay) != 0) {
        return -1;
    }
    size_t off;
    size_t room;
    switch (which) {
    case pymergetic_rxf_intrinsic_core_bytes_set_payload:
        off = lay.payload_off;
        room = lay.payload_bytes;
        break;
    case pymergetic_rxf_intrinsic_core_bytes_set_name:
        off = lay.name_off;
        room = lay.name_bytes;
        break;
    default:
        return -1;
    }
    size_t n = src_len < room ? src_len : room;
    uint8_t *dst = pymergetic_rxf_intrinsic_core_ptr_add_mut(obj, off);
    for (size_t i = 0; i < n; ++i) {
        pymergetic_rxf_intrinsic_core_byte_set(
            pymergetic_rxf_intrinsic_core_ptr_add_mut(dst, i),
            pymergetic_rxf_intrinsic_core_byte_get(
                pymergetic_rxf_intrinsic_core_ptr_add(src, i)
            )
        );
    }
    return (int64_t)n;
}
