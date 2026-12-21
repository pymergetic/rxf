/* pymergetic.rxf.intrinsic.core.word_get — read one word of an
 * object at a known place.
 *
 * The job (docs/specs/architecture/intrinsics.md — Object doors):
 * one word of an object, at the place the bit map gives it. The
 * place is derived from the caps bits alone — walk the bytes,
 * count the set bits before it — never cached, computed every time
 * (docs/specs/architecture/object/caps/size.md — What size
 * guarantees — and what it does not).
 *
 * A word is named by its caps bit: the byte it rides (caps 2..7)
 * and the bit in it. The door walks the layout and answers the
 * word at that place, little endian.
 *
 * The ABI of this leaf is canonical types only: bytes in as a
 * pointer, a caps bit named as two u8 (byte k, bit b), a u64 out.
 *
 * Naming (docs/specs/architecture/module-layout.md): the C face of
 * pymergetic.rxf.intrinsic.core.word_get is
 * pymergetic_rxf_intrinsic_core_word_get; the C++ face is
 * pymergetic::rxf::intrinsic::core::word_get.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_CORE_WORD_GET_H
#define PYMERGETIC_RXF_INTRINSIC_CORE_WORD_GET_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Read the word that the caps bit (caps byte k, bit b) switches
 * on. Returns 0 on success; -1 when the header is malformed or the
 * bit is clear (no word there). */
int pymergetic_rxf_intrinsic_core_word_get(
    const uint8_t *obj, uint8_t caps_k, uint8_t bit, uint64_t *out_value
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::core {
static inline int word_get(const uint8_t *obj, uint8_t caps_k, uint8_t bit, uint64_t &out_value) {
    return pymergetic_rxf_intrinsic_core_word_get(obj, caps_k, bit, &out_value);
}
} /* namespace pymergetic::rxf::intrinsic::core */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_CORE_WORD_GET_H */
