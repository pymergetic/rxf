/* pymergetic.rxf.intrinsic.edition.move — move
 * version.face.current under the ring lock; readers follow.
 *
 * The job (docs/specs/architecture/intrinsics.md — Version &
 * editions): the upgrade path's second step. edition.make wrote
 * the new Impl and hung it in the ring; current still names the
 * old live edition. move points current at the new Impl — the
 * readers that follow current see the new edition from the next
 * call on; pinned instances ignore the move (they keep type.impl).
 * The ring order does not change: current is independent of the
 * geometry (version.md — Ring).
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_EDITION_MOVE_H
#define PYMERGETIC_RXF_INTRINSIC_EDITION_MOVE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Move version.face.current of the Face (by id) to the Impl (by
 * id). The caller holds the Face's lock (a current move is a
 * Face edit). The Impl must carry version.impl.bind naming this
 * Face — the law that the move cannot point at an edition of
 * another Face. Returns 0 on success; -1 when either id does
 * not resolve, the Face carries no current word, or the Impl
 * binds another Face. */
int pymergetic_rxf_intrinsic_edition_move(uint8_t *band, size_t band_len, uint64_t face_id,
                                          uint64_t impl_id);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::edition {
static inline int move(uint8_t *band, size_t band_len, uint64_t face_id, uint64_t impl_id) {
    return pymergetic_rxf_intrinsic_edition_move(band, band_len, face_id, impl_id);
}
} /* namespace pymergetic::rxf::intrinsic::edition */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_EDITION_MOVE_H */
