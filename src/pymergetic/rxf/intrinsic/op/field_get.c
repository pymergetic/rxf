/* pymergetic.rxf.intrinsic.op.field_get — the unit.
 *
 * The header is the ABI (field_get.h); the body walks the width
 * bytes little-endian into a word. THE DOOR LAW: the unit text
 * stays inside the floor compiler's subset — parse + emit
 * produce this door's x86_64 binary (the byte loads at[i] are
 * the compiler's INDEX law), the band carries the emitted
 * bytes, the source never runs them.
 */
#include "pymergetic/rxf/intrinsic/op/field_get.h"

uint64_t pymergetic_rxf_intrinsic_op_field_get(const uint8_t *at, uint64_t width) {
    uint64_t v = 0;
    uint64_t i = width;
    while (i > 0) {
        i = i - 1;
        v = v * 256 + at[i];
    }
    return v;
}
