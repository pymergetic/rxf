/* pymergetic.rxf.intrinsic.op.word_gt — the word.gt operator
 * door (language.md — the operator doors): a > b.
 *
 * THE CANONICAL SIGNATURE (the op cluster's law): every word
 * door takes its operand words as u64s and answers the word.
 * The runner resolves the operand OBJECTS through the index
 * pairs and hands their words to the binary this door's Impl
 * carries — the door's body is one expression, no band walk,
 * no libc.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_OP_WORD_GT_H
#define PYMERGETIC_RXF_INTRINSIC_OP_WORD_GT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* word.gt: 1 when a is above b, else 0. */
uint64_t pymergetic_rxf_intrinsic_op_word_gt(uint64_t a, uint64_t b);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::op {
static inline uint64_t word_gt(uint64_t a, uint64_t b) {
    return pymergetic_rxf_intrinsic_op_word_gt(a, b);
}
} /* namespace pymergetic::rxf::intrinsic::op */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_OP_WORD_GT_H */
