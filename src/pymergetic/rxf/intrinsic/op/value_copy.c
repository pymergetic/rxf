/* pymergetic.rxf.intrinsic.op.value_copy — the unit.
 *
 * The header is the ABI (value_copy.h); the body is the
 * operator's one expression. THE DOOR LAW: the unit text stays
 * inside the floor compiler's subset (parse + emit produce this
 * door's x86_64 binary; the band carries the emitted bytes, the
 * source never runs them).
 */
#include "pymergetic/rxf/intrinsic/op/value_copy.h"

uint64_t pymergetic_rxf_intrinsic_op_value_copy(uint64_t v) {
    return v;
}
