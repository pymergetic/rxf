/* pymergetic.rxf.intrinsic.band.save — compact, index, freeze —
 * the image a restart can open.
 *
 * The job (docs/specs/architecture/intrinsics.md — Band reader
 * & writer): the last writer step. The pairs follow the objects
 * (id-index.md); save rebuilds the index tables over the band as
 * it stands, writes world.size (the frontier of the living band)
 * and freezes the image: what a restart's `open` reads back.
 * Compaction is alloc's half (Stage 6); save freezes what stands.
 *
 * Round K1 — the multi-table save (id-index.md — How the tables
 * grow): the root's table saturates at its own size and the
 * overflow rides new alloc objects behind it — every table twice
 * the one before, up to 2^20 pairs, the ring closed through
 * index.prev/next. A new table is an object like the others:
 * identity.me (a fresh id from the mint) and the four index
 * words, no tree words, no name — id-index.md's picture — made
 * at the frontier, the writer's only fresh space. The section
 * law (id-index.md: "an alloc object is made in the section of
 * its parent") names the ring's head as the parent — the root —
 * so the tables belong to the root's section; the owner's
 * long-term law puts one table behind each border, the section's
 * own lookup room — a follow-up round wires it (the ring stays
 * one ring today).
 *
 * ROUND M2 — THE FRONTIER WORKROOM: the working set rides the
 * band's own room, never the call stack. The sort's scratch is
 * the ROOT TABLE'S OWN PAYLOAD when the census fits it and no
 * table grows (the pairs land there anyway — the widest free
 * room a saved band owns), else the FRONTIER room: the new
 * tables lay at its head (the writer's placement law — world.
 * size ends where the tables end), the scratch rides behind
 * them. No fixed cap, no stack array: the census the band
 * carries is the census the save sorts; a room too short for
 * the scratch plus the planned tables is refused whole, never
 * half-frozen (save.c's header names the move order and the
 * measured sort cost).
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

/* Freeze the band: rebuild the index tables from a walk (index.
 * build collects and sorts the pairs — the root saturates at its
 * own index.size, the overflow rides the ring's tail tables, new
 * ones laid at the frontier when the room runs out), rewrite
 * world.size to the frontier the freeze ends at (the tables
 * moved it). The caller holds the root's gate lock (a world word
 * is a root edit, groups.md). The pairs must be unique and the
 * mint must sit above every existing id. Returns 0 on success;
 * -1 when the band is malformed or the room is short (the
 * working set rides the band's own room — the root table's
 * payload, the frontier room behind the planned tables; a band
 * too tight for its own census is refused whole). */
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
