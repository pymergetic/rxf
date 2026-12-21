/* pymergetic.rxf.intrinsic.alloc.compact — pull the band
 * together up to a border; pinned objects stay.
 *
 * The job (docs/specs/architecture/intrinsics.md — Allocation &
 * sections): re-tighten a section that stretched like an elastic
 * band (size.md). The law of the move (header.md — The lock
 * protocol): new bytes first, rebind last, id order for the
 * locks; pinned objects (use.count > 0) stay where they are.
 *
 * Round 1: the linear compaction of a range [from, to) — the
 * objects move down to the range's start, the gaps close; the
 * index pairs rebind (save's law rebuilt through index.build +
 * the root's table). The answer names the new frontier of the
 * range: everything behind it is free.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_ALLOC_COMPACT_H
#define PYMERGETIC_RXF_INTRINSIC_ALLOC_COMPACT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Compact the range [from, to): every object moves down (the
 * new bytes first, the copy is forward for downward moves), the
 * index pairs of the moved objects rebind, the answer names the
 * new frontier (the free room behind). Objects with use.count
 * set (caps 7 bit 6) stay in place. Returns 0 on success; -1
 * when the range is malformed. out_frontier answers where the
 * compacted objects end. */
int pymergetic_rxf_intrinsic_alloc_compact(
    uint8_t *band, size_t band_len, size_t from, size_t to, size_t *out_frontier
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::alloc {
static inline int compact(uint8_t *band, size_t band_len, size_t from, size_t to,
                          size_t &out_frontier) {
    return pymergetic_rxf_intrinsic_alloc_compact(band, band_len, from, to, &out_frontier);
}
} /* namespace pymergetic::rxf::intrinsic::alloc */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_ALLOC_COMPACT_H */
