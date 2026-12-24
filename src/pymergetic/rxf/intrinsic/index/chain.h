/* pymergetic.rxf.intrinsic.index.chain — the chain resolver:
 * the truth walk under the index.
 *
 * THE TRUTH CHAIN (the owner's law, settled 2026-12-24): the
 * prev/next chains are the band's ground truth, the index is
 * speed, not truth — its authority is derived, and a door that
 * finds the two in disagreement resolves FOR THE CHAIN. This
 * door is the chain's reader: it answers id→offset with NO
 * tables at all, the walk identity.md itself spells (*Finding
 * an id*): "it reads me, and if that is not the id it wants, it
 * steps over the object by its size and reads the next one" —
 * the walk that needs nothing but the band.
 *
 * THE MODES this door serves (id-index.md — *The truth chain*):
 *
 *   - ULTRA-COMPACT: a band may ship without tables; this door
 *     answers every id the walk reaches.
 *   - REPAIR: a corrupt index (a pair that lies) is healed from
 *     OUTSIDE: chain_lookup names the truth, build + save rebuild
 *     the index from the census. chain_verify crosses the two and
 *     names the first disagreement — the repair's own probe.
 *
 * The circle words (identity.prev/next, identity.md — *The
 * circle*) are the truth DATA this round wires on the writers'
 * side (the mint-and-lay doors thread them); this door reads
 * identity.me alone — the walk is the resolver, the circle is
 * the ordering the walk's answers can be checked against.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_INDEX_CHAIN_H
#define PYMERGETIC_RXF_INTRINSIC_INDEX_CHAIN_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The offset of an id through the chain alone — NO alloc pair is
 * read. The walk (identity.md — *Finding an id*): read me, step
 * over the object by its size, repeat to the band's end. Returns
 * 0 on success; -1 when the id is not in the band or an object
 * is malformed. */
int pymergetic_rxf_intrinsic_index_chain_lookup(
    const uint8_t *band, size_t band_len, uint64_t id, size_t *out_offset
);

/* The disagreement the repair heals: walk the chain and cross
 * every id against the index. Answers 0 when the two agree, 1
 * when they disagree — *out_id and *out_chain_off name the first
 * offender (the chain's answer for it: the offset the truth
 * says), and -1 on a malformed band. The index is trusted 1:1
 * in the normal mode (lookup never calls this); this door is the
 * OUTSIDE probe — the tool a repair runs before it rebuilds
 * through index.build + band.save. */
int pymergetic_rxf_intrinsic_index_chain_verify(
    const uint8_t *band, size_t band_len, uint64_t *out_id, size_t *out_chain_off
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::index {
static inline int chain_lookup(const uint8_t *band, size_t band_len, uint64_t id,
                               size_t &out_offset) {
    return pymergetic_rxf_intrinsic_index_chain_lookup(band, band_len, id, &out_offset);
}
static inline int chain_verify(const uint8_t *band, size_t band_len, uint64_t &out_id,
                               size_t &out_chain_off) {
    return pymergetic_rxf_intrinsic_index_chain_verify(band, band_len, &out_id, &out_chain_off);
}
} /* namespace pymergetic::rxf::intrinsic::index */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_INDEX_CHAIN_H */
