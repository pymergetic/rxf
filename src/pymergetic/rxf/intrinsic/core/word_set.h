/* pymergetic.rxf.intrinsic.core.word_set — write one word of an
 * object at a known place.
 *
 * The job (docs/specs/architecture/intrinsics.md — Object doors):
 * the write side of word_get, the same place arithmetic, the same
 * law. The place is derived from the caps bits alone (never
 * cached); the writer that changes the object holds the gate lock
 * (docs/specs/architecture/object/header.md — The lock protocol).
 *
 * Naming (docs/specs/architecture/module-layout.md): the C face of
 * pymergetic.rxf.intrinsic.core.word_set is
 * pymergetic_rxf_intrinsic_core_word_set; the C++ face is
 * pymergetic::rxf::intrinsic::core::word_set.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_CORE_WORD_SET_H
#define PYMERGETIC_RXF_INTRINSIC_CORE_WORD_SET_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Write the word that the caps bit (caps byte k, bit b) switches
 * on. Returns 0 on success; -1 when the header is malformed or the
 * bit is clear. The caller holds the gate lock. */
int pymergetic_rxf_intrinsic_core_word_set(
    uint8_t *obj, uint8_t caps_k, uint8_t bit, uint64_t value
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::core {
static inline int word_set(uint8_t *obj, uint8_t caps_k, uint8_t bit, uint64_t value) {
    return pymergetic_rxf_intrinsic_core_word_set(obj, caps_k, bit, value);
}
} /* namespace pymergetic::rxf::intrinsic::core */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_CORE_WORD_SET_H */
