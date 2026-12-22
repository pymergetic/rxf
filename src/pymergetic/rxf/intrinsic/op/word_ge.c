/* pymergetic.rxf.intrinsic.op.word_ge — the unit.
 *
 * The header is the ABI (word_ge.h); the body is the operator's
 * one expression. THE DOOR LAW: the unit text stays inside the
 * floor compiler's subset (parse + emit produce this door's
 * x86_64 binary; the band carries the emitted bytes, the source
 * never runs them).
 */
#include "pymergetic/rxf/intrinsic/op/word_ge.h"

uint64_t pymergetic_rxf_intrinsic_op_word_ge(uint64_t a, uint64_t b) {
    return a >= b;
}
