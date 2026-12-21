/* pymergetic.rxf.intrinsic.band.save — compact, index, freeze —
 * the image a restart can open.
 *
 * The job (docs/specs/architecture/intrinsics.md — Band reader &
 * writer): the last writer step. The pairs follow the objects
 * (id-index.md); save rebuilds the index tables over the band as
 * it stands, writes world.size (the frontier of the living band)
 * and freezes the image: what a restart's `open` reads back.
 * Compaction is alloc's half (Stage 6); save freezes what stands.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_BAND_SAVE_H
#define PYMERGETIC_RXF_INTRINSIC_BAND_SAVE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Freeze the band: rebuild the root's index pairs from a walk
 * (index.build collected them), rewrite world.size to the
 * frontier. The caller holds the root's gate lock (a world word
 * is a root edit, groups.md). The pairs must be in rising id
 * order and fit the root's table (count <= index.size); a band
 * that needs a second table is a later stage — the seed's root
 * holds every pair. Returns 0 on success; -1 when the band is
 * malformed or the pairs do not fit. */
int pymergetic_rxf_intrinsic_band_save(
    uint8_t *band, size_t band_len, size_t frontier
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::band {
static inline int save(uint8_t *band, size_t band_len, size_t frontier) {
    return pymergetic_rxf_intrinsic_band_save(band, band_len, frontier);
}
} /* namespace pymergetic::rxf::intrinsic::band */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_BAND_SAVE_H */
