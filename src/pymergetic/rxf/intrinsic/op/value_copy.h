/* pymergetic.rxf.intrinsic.op.value_copy — the value.copy
 * operator door (language.md — the operator doors): the shallow
 * copy of a value object's word.
 *
 * THE CANONICAL SIGNATURE (the op cluster's law): a value
 * object's payload IS its one word (flow.md — a variable IS an
 * object); the shallow copy answers the word itself — the
 * runner writes it into the target object. The door's body is
 * the identity over the resolved word: no band walk, no id, no
 * libc.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_OP_VALUE_COPY_H
#define PYMERGETIC_RXF_INTRINSIC_OP_VALUE_COPY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* value.copy: the word itself — the shallow copy. */
uint64_t pymergetic_rxf_intrinsic_op_value_copy(uint64_t v);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::op {
static inline uint64_t value_copy(uint64_t v) {
    return pymergetic_rxf_intrinsic_op_value_copy(v);
}
} /* namespace pymergetic::rxf::intrinsic::op */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_OP_VALUE_COPY_H */
