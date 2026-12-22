/* pymergetic.rxf.intrinsic.op.field_get — the field.get operator
 * door (language.md — the operator doors): the field word at a
 * resolved place, little-endian, width bytes.
 *
 * THE PLACE SIGNATURE (the op cluster's law — the body split):
 * the runner resolves the base object and the field object
 * through the band (the base object's payload word names the
 * INSTANCE — the reference law; the field object's
 * layout.offset and the ref's width place the field), then
 * hands the door the PLACE: a pointer to the field's first byte
 * inside the instance payload and the width in bytes (1, 2, 4,
 * 8 — a scalar's width lives on its type Impl). The door reads
 * the little-endian word — the same arithmetic
 * core.word_read spells, here over a place the caller resolved.
 * No band walk, no id, no libc inside the door.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_OP_FIELD_GET_H
#define PYMERGETIC_RXF_INTRINSIC_OP_FIELD_GET_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* field.get: the little-endian word of width bytes at at.
 * Answers the zero-extended word. */
uint64_t pymergetic_rxf_intrinsic_op_field_get(const uint8_t *at, uint64_t width);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::op {
static inline uint64_t field_get(const uint8_t *at, uint64_t width) {
    return pymergetic_rxf_intrinsic_op_field_get(at, width);
}
} /* namespace pymergetic::rxf::intrinsic::op */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_OP_FIELD_GET_H */
