/* pymergetic.rxf.intrinsic.op.field_set — the field.set operator
 * door (language.md — the operator doors): the word into the
 * field's place, little-endian, width bytes.
 *
 * THE PLACE SIGNATURE (the op cluster's law — the body split):
 * the runner resolves the base object, the field object and the
 * value object through the band (the same walk field_get's
 * header spells), then hands the door the PLACE and the word:
 * the field's first byte inside the instance payload, the
 * width, the value. The door writes the little-endian bytes and
 * answers the value it wrote — the answer the runner lands in
 * the call's result object.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_OP_FIELD_SET_H
#define PYMERGETIC_RXF_INTRINSIC_OP_FIELD_SET_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* field.set: the word into the width bytes at at, little-endian.
 * Answers v — the word it wrote. */
uint64_t pymergetic_rxf_intrinsic_op_field_set(uint8_t *at, uint64_t width, uint64_t v);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::op {
static inline uint64_t field_set(uint8_t *at, uint64_t width, uint64_t v) {
    return pymergetic_rxf_intrinsic_op_field_set(at, width, v);
}
} /* namespace pymergetic::rxf::intrinsic::op */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_OP_FIELD_SET_H */
