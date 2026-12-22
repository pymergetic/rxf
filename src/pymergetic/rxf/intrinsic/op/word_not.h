/* pymergetic.rxf.intrinsic.op.word_not — the word.not operator
 * door (language.md — the operator doors): !a — the honest
 * logical not: 0 becomes 1, every other word becomes 0.
 *
 * THE CANONICAL SIGNATURE (the op cluster's law): the word
 * doors take operand words as u64s and answer the word. The
 * runner resolves the operand OBJECT through the index pairs and
 * hands its word to the binary this door's Impl carries.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_OP_WORD_NOT_H
#define PYMERGETIC_RXF_INTRINSIC_OP_WORD_NOT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* word.not: 1 when the word is 0, else 0. */
uint64_t pymergetic_rxf_intrinsic_op_word_not(uint64_t a);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::op {
static inline uint64_t word_not(uint64_t a) {
    return pymergetic_rxf_intrinsic_op_word_not(a);
}
} /* namespace pymergetic::rxf::intrinsic::op */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_OP_WORD_NOT_H */
