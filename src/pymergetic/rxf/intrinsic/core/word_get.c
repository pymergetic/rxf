/* pymergetic.rxf.intrinsic.core.word_get — the unit.
 *
 * The header is the ABI (word_get.h); this unit includes it and
 * the package face (the shared header walk).
 */
#include "pymergetic/rxf/intrinsic/core/word_get.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_core_word_get(
    const uint8_t *obj, uint8_t caps_k, uint8_t bit, uint64_t *out_value
) {
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(obj, &lay) != 0) {
        return -1;
    }
    size_t place;
    if (pymergetic_rxf_intrinsic_core_word_place(&lay, caps_k, bit, &place) != 0) {
        return -1;
    }
    *out_value = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(obj, place), 8u
    );
    return 0;
}
