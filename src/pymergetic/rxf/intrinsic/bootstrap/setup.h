/* pymergetic.rxf.intrinsic.bootstrap.setup — from a fresh band's
 * shipped objects: lay every Impl, make the band usable — the
 * self-build step.
 *
 * The job (docs/specs/architecture/intrinsics.md — Bootstrap &
 * band build): the second door beside init. A fresh band ships
 * its objects; setup makes it usable: COMPILE the floor's
 * sources (every Impl carrying code.source.text names its Source
 * object; the compiler lays the Binary per arch and the pair
 * lands in the Impl's list — the self-host law), write the
 * world words the band cannot know while it is being built
 * (world.offset — where the loader put it), rebuild the index
 * pairs from a walk and freeze.
 *
 * The subset law: the compiler reads one function of uint64_t
 * parameters. A unit outside the subset refuses — the count
 * names how many compiled, the band still becomes usable.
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

/* The self-build half: compile the floor's sources for an arch.
 * Every Impl carrying code.source.text names its Source object;
 * the unit text runs through the compiler, the Binary lands on
 * fresh space, the (arch id, binary id) pair re-writes the
 * Impl's code.binary.count list. compiled (when not NULL)
 * answers how many units compiled — a unit outside the subset
 * refuses (the placeholder binary stays). The world words, the
 * index pairs and the freeze follow (the setup law). Returns 0
 * on success; -1 when the band is malformed. */
int pymergetic_rxf_intrinsic_bootstrap_setup_arch(
    uint8_t *band, size_t band_len, size_t frontier, uint64_t world_offset, uint64_t arch_id,
    uint64_t *compiled
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::bootstrap {
static inline int setup(uint8_t *band, size_t band_len, size_t frontier, uint64_t world_offset) {
    return pymergetic_rxf_intrinsic_bootstrap_setup(band, band_len, frontier, world_offset);
}

static inline int setup_arch(
    uint8_t *band, size_t band_len, size_t frontier, uint64_t world_offset, uint64_t arch_id,
    uint64_t &compiled
) {
    return pymergetic_rxf_intrinsic_bootstrap_setup_arch(
        band, band_len, frontier, world_offset, arch_id, &compiled
    );
}
} /* namespace pymergetic::rxf::intrinsic::bootstrap */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_BOOTSTRAP_SETUP_H */
