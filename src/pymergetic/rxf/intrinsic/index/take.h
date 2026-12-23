/* pymergetic.rxf.intrinsic.index.take — the consume path:
 * a real object takes a placeholder's id (the relocation).
 *
 * THE MOVE LAW (docs/specs/architecture/object/header.md — The
 * lock protocol): when a real object takes a placeholder's id,
 * the move writes the real object's bytes at the destination
 * WITH the placeholder's id (no placeholder.owner word — it is
 * real now), then flips the index pair to the new offset; the
 * placeholder's old bytes become trash (alloc.free's
 * mark-then-compact law — the bytes are the allocation's
 * business). Locks in ascending id order: placeholder +
 * destination.
 *
 * The caller hands the real object's made bytes (core.make wrote
 * them); this door performs the swap: the bytes land at the
 * destination offset (the caller's placement — alloc.make's
 * answer, or the frontier), the id the pair names stays the
 * placeholder's, the pair flips. The placeholder's owner word
 * rides the trash mark: the door zeroes the old bytes' gate
 * anchor (a walk past freed bytes steps over trash, never reads
 * a half-object).
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_INDEX_POOL_TAKE_H
#define PYMERGETIC_RXF_INTRINSIC_INDEX_POOL_TAKE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Consume the placeholder: the real object (obj, obj_len bytes —
 * already made, carrying NO placeholder.owner word) takes the
 * placeholder's id and lands at dst_off. The move law: the bytes
 * land first, the pair flips last; the placeholder's old bytes
 * become trash (the gate anchor zeroes — the walk steps over
 * them). The caller holds the locks in ascending id order
 * (placeholder + destination). Returns 0 on success; -1 when
 * the id does not resolve, the object at it is not a
 * placeholder, or the destination lies outside the band. */
int pymergetic_rxf_intrinsic_index_take(
    uint8_t *band, size_t band_len, uint64_t placeholder_id, size_t dst_off, const uint8_t *obj,
    size_t obj_len
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::index {
static inline int take(uint8_t *band, size_t band_len, uint64_t placeholder_id,
                            size_t dst_off, const uint8_t *obj, size_t obj_len) {
    return pymergetic_rxf_intrinsic_index_take(
        band, band_len, placeholder_id, dst_off, obj, obj_len
    );
}
} /* namespace pymergetic::rxf::intrinsic::index */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_INDEX_POOL_TAKE_H */
