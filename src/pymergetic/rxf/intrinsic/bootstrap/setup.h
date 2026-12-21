/* pymergetic.rxf.intrinsic.bootstrap.setup — from a fresh band's
 * shipped objects: lay every Impl, make the band usable — the
 * self-build step.
 *
 * The job (docs/specs/architecture/intrinsics.md — Bootstrap &
 * band build): the second door beside init. A fresh band ships
 * its objects; setup makes it usable: rebuild the index pairs
 * (band.save's half), set the world words the band cannot know
 * while it is being built (world.offset — where the loader put
 * it; world.size — the frontier) and freeze. The compile step
 * (the floor's sources to binaries) is Stage 5's compiler; setup
 * of Stage 4 prepares the band it runs on.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_BOOTSTRAP_SETUP_H
#define PYMERGETIC_RXF_INTRINSIC_BOOTSTRAP_SETUP_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Make a fresh band usable: write the world words (offset — the
 * physical address the loader hands; size — the frontier), then
 * rebuild the index pairs from a walk and freeze (the save
 * law). The caller holds the root's gate lock (world words are
 * root edits). Returns 0 on success; -1 when the band is
 * malformed or the pairs do not fit the root's table. */
int pymergetic_rxf_intrinsic_bootstrap_setup(
    uint8_t *band, size_t band_len, size_t frontier, uint64_t world_offset
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::bootstrap {
static inline int setup(uint8_t *band, size_t band_len, size_t frontier, uint64_t world_offset) {
    return pymergetic_rxf_intrinsic_bootstrap_setup(band, band_len, frontier, world_offset);
}
} /* namespace pymergetic::rxf::intrinsic::bootstrap */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_BOOTSTRAP_SETUP_H */
