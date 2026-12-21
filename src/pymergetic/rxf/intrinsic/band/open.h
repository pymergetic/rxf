/* pymergetic.rxf.intrinsic.band.open — check the magic, the
 * frontier, the sections; answer the root.
 *
 * The job (docs/specs/architecture/intrinsics.md — Band reader):
 * the seat's minimum — find the band, read the root, resolve
 * names, pick the arch, call init. open reads the root object at
 * the band's start, checks the magic stamp (docs/specs/
 * architecture/object/caps/magic.md) and answers the world words
 * (docs/specs/architecture/object/caps/groups.md — the world words
 * are the band's own metadata).
 *
 * Naming (docs/specs/architecture/module-layout.md): the C face of
 * pymergetic.rxf.intrinsic.band.open is
 * pymergetic_rxf_intrinsic_band_open; the C++ face is
 * pymergetic::rxf::intrinsic::band::open.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_BAND_OPEN_H
#define PYMERGETIC_RXF_INTRINSIC_BAND_OPEN_H

#include "pymergetic/rxf/intrinsic/band/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Open a band: read the root at band (its gate is byte 0), check
 * the magic stamp, answer the world words. Returns 0 on success;
 * -1 when the root is malformed or the stamp is not the word of a
 * band (magic.md: different is refused). */
int pymergetic_rxf_intrinsic_band_open(
    const uint8_t *band, size_t band_len, pymergetic_rxf_intrinsic_band_opened_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::band {
static inline int open(const uint8_t *band, size_t band_len, opened_t &out) {
    return pymergetic_rxf_intrinsic_band_open(band, band_len, &out);
}
} /* namespace pymergetic::rxf::intrinsic::band */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_BAND_OPEN_H */
