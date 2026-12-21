/* pymergetic.rxf.intrinsic.core.len_get — the unit.
 *
 * The header is the ABI (len_get.h); this unit includes it and
 * the package face (the shared header walk).
 */
#include "pymergetic/rxf/intrinsic/core/len_get.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include <stdint.h>

int pymergetic_rxf_intrinsic_core_len_get(
    const uint8_t *obj,
    pymergetic_rxf_intrinsic_core_len_which_t which,
    uint64_t *out_value
) {
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(obj, &lay) != 0) {
        return -1;
    }
    switch (which) {
    case pymergetic_rxf_intrinsic_core_len_size:
        if (lay.size_short == 0u && lay.size_long == 0u) {
            return -1; /* off */
        }
        if (lay.size_short != 0u) {
            *out_value = pymergetic_rxf_intrinsic_core_byte_get(
                pymergetic_rxf_intrinsic_core_ptr_add(obj, lay.size_off)
            );
        } else {
            *out_value = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(obj, lay.size_off), 8u
            );
        }
        return 0;
    case pymergetic_rxf_intrinsic_core_len_payload:
        if (lay.payload_short == 0u && lay.payload_long == 0u) {
            return -1; /* off */
        }
        if (lay.payload_short != 0u) {
            *out_value = pymergetic_rxf_intrinsic_core_byte_get(
                pymergetic_rxf_intrinsic_core_ptr_add(obj, lay.payload_len_off)
            );
        } else {
            *out_value = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(obj, lay.payload_len_off), 8u
            );
        }
        return 0;
    case pymergetic_rxf_intrinsic_core_len_trash:
        if (lay.trash_short == 0u && lay.trash_long == 0u) {
            return -1; /* off */
        }
        if (lay.trash_short != 0u) {
            *out_value = pymergetic_rxf_intrinsic_core_byte_get(
                pymergetic_rxf_intrinsic_core_ptr_add(obj, lay.trash_len_off)
            );
        } else {
            *out_value = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(obj, lay.trash_len_off), 8u
            );
        }
        return 0;
    case pymergetic_rxf_intrinsic_core_len_name:
        if (lay.name_len == 0u) {
            return -1; /* off */
        }
        *out_value = pymergetic_rxf_intrinsic_core_byte_get(
            pymergetic_rxf_intrinsic_core_ptr_add(obj, lay.name_len_off)
        );
        return 0;
    }
    return -1;
}
