/* pymergetic.rxf.intrinsic.op.field_set — the unit.
 *
 * The header is the ABI (field_set.h); the body walks the word
 * into the width bytes little-endian. THE DOOR LAW: the unit
 * text stays inside the floor compiler's subset — parse + emit
 * produce this door's x86_64 binary (the byte store at[i] = v is
 * the compiler's STORE law), the band carries the emitted bytes,
 * the source never runs them.
 */
#include "pymergetic/rxf/intrinsic/op/field_set.h"

uint64_t pymergetic_rxf_intrinsic_op_field_set(uint8_t *at, uint64_t width, uint64_t v) {
    uint64_t i = 0;
    while (i < width) {
        at[i] = v % 256;
        v = v / 256;
        i = i + 1;
    }
    return v;
}
