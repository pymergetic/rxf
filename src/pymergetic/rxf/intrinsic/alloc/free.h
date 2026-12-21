/* pymergetic.rxf.intrinsic.alloc.free — release an object: mark,
 * reusable once nothing points at it.
 *
 * The job (docs/specs/architecture/intrinsics.md — Allocation &
 * sections): the free of a living band. Round 1 answers the
 * mark: the object's offset (the caller flips the gate lock and
 * lets compaction reclaim the bytes — the trash behind a
 * released object is the ordinary churn, size.md). The reuse
 * law: a hole serves the next alloc.make that fits it.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_ALLOC_FREE_H
#define PYMERGETIC_RXF_INTRINSIC_ALLOC_FREE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Release the object (by id): answer its offset (the caller
 * marks it — the gate lock, the trash — through the word doors).
 * Returns 0 on success; -1 when the id does not resolve. */
int pymergetic_rxf_intrinsic_alloc_free(uint8_t *band, size_t band_len, uint64_t id,
                                        size_t *out_off);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::alloc {
static inline int free_(uint8_t *band, size_t band_len, uint64_t id, size_t &out_off) {
    return pymergetic_rxf_intrinsic_alloc_free(band, band_len, id, &out_off);
}
} /* namespace pymergetic::rxf::intrinsic::alloc */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_ALLOC_FREE_H */
