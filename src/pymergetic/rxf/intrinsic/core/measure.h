/* pymergetic.rxf.intrinsic.core.measure — the size arithmetic: how
 * many bytes an object with these caps needs.
 *
 * The job (docs/specs/architecture/intrinsics.md — Object doors):
 * one answer, the whole object: gate, caps, small fields, words,
 * pairs, payload, name, trash — rounded up to a multiple of 8
 * (docs/specs/architecture/object/index.md). The place of every
 * part follows from the caps bits alone; nothing is cached.
 *
 * The ABI of this leaf is canonical types only (docs/specs/
 * architecture/intrinsics.md — Canonical types): bytes in as a
 * pointer, a u64 out. This header is the ABI; the unit measure.c
 * includes it and nothing else of the floor.
 *
 * Naming (docs/specs/architecture/module-layout.md): the C face of
 * pymergetic.rxf.intrinsic.core.measure is
 * pymergetic_rxf_intrinsic_core_measure; the C++ face is
 * pymergetic::rxf::intrinsic::core::measure.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_CORE_MEASURE_H
#define PYMERGETIC_RXF_INTRINSIC_CORE_MEASURE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Measure the whole object at obj: the byte count from the gate to
 * the end, padded to a multiple of 8. Returns 0 on success; -1 on
 * a malformed header (the reader refuses what it does not know). */
int pymergetic_rxf_intrinsic_core_measure(const uint8_t *obj, uint64_t *out_size);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::core {
static inline int measure(const uint8_t *obj, uint64_t &out_size) {
    return pymergetic_rxf_intrinsic_core_measure(obj, &out_size);
}
} /* namespace pymergetic::rxf::intrinsic::core */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_CORE_MEASURE_H */
