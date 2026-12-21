/* pymergetic.rxf.intrinsic.edition.release — unhook an Impl no
 * reader uses: reverse 0 and not current.
 *
 * The job (docs/specs/architecture/intrinsics.md — Version &
 * editions): the upgrade path's last step. release walks the
 * reverse count: an old edition is unhooked when
 * inherit.reverse.count is 0 and current has moved past it. The
 * ring closes over the hole; the Face's count drops; the object
 * itself stays (its release is the allocation's business —
 * alloc.free).
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_EDITION_RELEASE_H
#define PYMERGETIC_RXF_INTRINSIC_EDITION_RELEASE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Unhook the Impl (by id) from its Face's edition ring. The
 * laws: inherit.reverse.count must be 0 (someone points at this
 * edition), and the Face's current must name another Impl (the
 * live edition never unhooks). The neighbours close the ring,
 * the Face's count drops. Returns 0 on success; -1 when the Impl
 * does not resolve, the reverse count is not 0, the Impl is
 * current, or the ring is malformed. */
int pymergetic_rxf_intrinsic_edition_release(uint8_t *band, size_t band_len, uint64_t impl_id);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::edition {
static inline int release(uint8_t *band, size_t band_len, uint64_t impl_id) {
    return pymergetic_rxf_intrinsic_edition_release(band, band_len, impl_id);
}
} /* namespace pymergetic::rxf::intrinsic::edition */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_EDITION_RELEASE_H */
