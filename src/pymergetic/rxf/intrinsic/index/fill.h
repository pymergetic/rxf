/* pymergetic.rxf.intrinsic.index.fill — lay a fresh
 * placeholder series behind the temp frontier, under the
 * register's words.
 *
 * THE FILL (docs/specs/architecture/object/addressing/id-index.md
 * — *The placeholder mint*): when the register's cursor is
 * exhausted (or the register is fresh), fill(register_id, n)
 * lays a series of n placeholder objects at the temp frontier —
 * a BATCH WRITE under the register's lock, then ONE root edit
 * (the world.mint move rides the M1 wrap-safe mint — drawn ids
 * stay drawn, an id the index knows is walked past). Each
 * placeholder is a real object: identity.me (its id), ring.inst
 * .prev/next (self-closed, the batch's own order), and the NEW
 * placeholder.owner word (caps 8 bit 3) naming the register —
 * the ownership. The register's words rebind to the new series:
 * hold.inst.head (the first placeholder's id), hold.inst.count
 * (n), ring.inst.next (the cursor, reset to the head).
 *
 * The whole fill is one root edit: the ids are taken from
 * world.mint (the mint's own law), the objects are laid at the
 * frontier, the register rebinds — the caller holds the root's
 * gate lock and the register's, in ascending id order
 * (header.md's lock protocol).
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_INDEX_POOL_FILL_H
#define PYMERGETIC_RXF_INTRINSIC_INDEX_POOL_FILL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Fill the register's series with n fresh placeholders: mint the
 * ids (world.mint, wrap-safe), lay the objects at the frontier
 * (the batch write), rebind the register's words (hold.inst.head
 * the first id, hold.inst.count n, ring.inst.next the cursor at
 * the head).
 * The pairs: each new placeholder's pair lands in the root's
 * table like every made object's (the same law edition.make and
 * run.make follow). Returns 0 on success; -1 when the register
 * does not resolve or carry the register's words, the mint
 * refuses, the band lacks room, or the root's table is full. */
int pymergetic_rxf_intrinsic_index_fill(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t register_id, uint64_t n
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::index {
static inline int fill(uint8_t *band, size_t band_len, size_t &frontier, uint64_t register_id,
                            uint64_t n) {
    return pymergetic_rxf_intrinsic_index_fill(band, band_len, &frontier, register_id, n);
}
} /* namespace pymergetic::rxf::intrinsic::index */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_INDEX_POOL_FILL_H */
