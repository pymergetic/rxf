/* pymergetic.rxf.intrinsic.index.next — mint the next id: the
 * world word (`band.world.mint`) names the frontier.
 *
 * The job (docs/specs/architecture/intrinsics.md — Id & index
 * machinery): the next fresh id. Minting takes it: the caller
 * writes the id into the new object and the world word moves
 * under the root's gate lock (docs/specs/architecture/object/
 * caps/groups.md — the world words are the band's own metadata).
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_INDEX_NEXT_H
#define PYMERGETIC_RXF_INTRINSIC_INDEX_NEXT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The next fresh id of the band. Returns 0 on success; -1 when
 * the root is malformed or carries no world.mint word. */
int pymergetic_rxf_intrinsic_index_next(
    const uint8_t *band, size_t band_len, uint64_t *out_id
);

/* Mint: take the next id and move the frontier. The caller holds
 * the root's gate lock (the world words are a root edit). The
 * id is verified against the index (M1, id-index.md): after a
 * counter wrap the candidate may be taken by a living object, so
 * the door probes lookup and walks the counter past every id the
 * index resolves before it answers — unwrapped the first probe
 * misses at once (near-O(1) amortized), only a wrapped counter
 * skips. Returns 0 on success; -1 on a malformed root. */
int pymergetic_rxf_intrinsic_index_mint(
    uint8_t *band, size_t band_len, uint64_t *out_id
);

/* The circle's cursor: the id the mint answered LAST (the newest
 * minted object's identity.me), or 0 when the mint has answered
 * none yet since the words were threaded. The mint-and-lay doors
 * (index.fill, band.save's table mint) read this word to thread
 * a fresh object into the id circle (identity.md — *The
 * circle*): the new object's prev is the cursor's id, and the
 * words close through the root. Returns 0 on success; -1 when
 * the root carries no identity.prev word (a pre-chain root —
 * the caller threads nothing and documents the shape). */
int pymergetic_rxf_intrinsic_index_mint_last(
    const uint8_t *band, size_t band_len, uint64_t *out_id
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::index {
static inline int next(const uint8_t *band, size_t band_len, uint64_t &out_id) {
    return pymergetic_rxf_intrinsic_index_next(band, band_len, &out_id);
}
static inline int mint(uint8_t *band, size_t band_len, uint64_t &out_id) {
    return pymergetic_rxf_intrinsic_index_mint(band, band_len, &out_id);
}
static inline int mint_last(const uint8_t *band, size_t band_len, uint64_t &out_id) {
    return pymergetic_rxf_intrinsic_index_mint_last(band, band_len, &out_id);
}
} /* namespace pymergetic::rxf::intrinsic::index */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_INDEX_NEXT_H */
