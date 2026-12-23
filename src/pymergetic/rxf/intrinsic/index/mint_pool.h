/* pymergetic.rxf.intrinsic.index.mint_pool — draw ids from a CPU
 * register's placeholder series, without touching world.mint.
 *
 * THE PLACEHOLDER MINT (docs/specs/architecture/object/addressing/
 * id-index.md — *The placeholder mint*): a CPU that will mint many
 * objects draws them from a POOL — a register object (temp, weight
 * 80: light, short-lived, built for this) that names a series of
 * placeholder ids. The draw is the register's own cursor walking
 * (two word reads and one word write): no root lock, no world
 * walk — the world.mint frontier moves only when the series is
 * FILLED (pool_fill mints the series through the M1 wrap-safe
 * mint, one root edit under the root's gate).
 *
 * The register's lawful shape (id-index.md): plain words on a
 * temp-section object — identity.me (its own id), hold.inst.head
 * (the series head: the id of the first placeholder), hold.inst
 * .count (the series length), ring.inst.next (the cursor: the
 * next id the pool hands out — the holder's member-word pointing
 * at the next member). The placeholders carry placeholder.owner
 * (caps 8 bit 3) naming the register back — the ownership is
 * bilateral, like the team law.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_INDEX_MINT_POOL_H
#define PYMERGETIC_RXF_INTRINSIC_INDEX_MINT_POOL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Draw n ids from the register's placeholder series: the answers
 * are out_ids[0..n-1], rising from the register's cursor; the
 * cursor walks (ring.inst.next moves past the drawn ids). The
 * door never touches world.mint — the series was filled ahead
 * (pool_fill); the draw is the register's own edit. The caller
 * holds the register's gate lock (the cursor is a register
 * edit — header.md's lock protocol). Returns 0 on success; -1
 * when the register does not resolve, does not carry the
 * register's words, its cursor sits outside the series, or the
 * series holds fewer than n undrawn ids (the caller fills
 * first). */
int pymergetic_rxf_intrinsic_index_mint_pool(
    uint8_t *band, size_t band_len, uint64_t register_id, uint64_t n, uint64_t *out_ids
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::index {
static inline int mint_pool(uint8_t *band, size_t band_len, uint64_t register_id, uint64_t n,
                            uint64_t *out_ids) {
    return pymergetic_rxf_intrinsic_index_mint_pool(band, band_len, register_id, n, out_ids);
}
} /* namespace pymergetic::rxf::intrinsic::index */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_INDEX_MINT_POOL_H */
