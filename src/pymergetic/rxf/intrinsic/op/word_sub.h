/* pymergetic.rxf.intrinsic.op.word_sub — the word.sub operator
 * door (language.md — the operator doors): a - b.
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
#ifndef PYMERGETIC_RXF_INTRINSIC_OP_WORD_SUB_H
#define PYMERGETIC_RXF_INTRINSIC_OP_WORD_SUB_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* word.sub: a - b. The runner hands the two operand words; the
 * answer is the difference. A borrow off the u64 floor wraps —
 * the word is the word, no trap, no flag (the op law: the doors
 * do word arithmetic, the runner does the id arithmetic). */
uint64_t pymergetic_rxf_intrinsic_op_word_sub(uint64_t a, uint64_t b);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::op {
static inline uint64_t word_sub(uint64_t a, uint64_t b) {
    return pymergetic_rxf_intrinsic_op_word_sub(a, b);
}
} /* namespace pymergetic::rxf::intrinsic::op */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_OP_WORD_SUB_H */
