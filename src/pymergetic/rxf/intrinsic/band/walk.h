/* pymergetic.rxf.intrinsic.band.walk — step object by object:
 * gate, size, next — the scan under everything.
 *
 * The job (docs/specs/architecture/intrinsics.md — Band reader):
 * the reader of last resort. No index required, one object at a
 * time, the frontier as its bound. Everything faster builds on it
 * (docs/specs/architecture/object/addressing/index.md — Reading
 * the band from start to end: offsets and sizes, the walk steps
 * over each object by its size).
 *
 * Naming (docs/specs/architecture/module-layout.md): the C face of
 * pymergetic.rxf.intrinsic.band.walk is
 * pymergetic_rxf_intrinsic_band_walk; the C++ face is
 * pymergetic::rxf::intrinsic::band::walk.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_BAND_WALK_H
#define PYMERGETIC_RXF_INTRINSIC_BAND_WALK_H

#include "pymergetic/rxf/intrinsic/band/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The walk cursor: where the walk stands. An object starts on an
 * 8-byte boundary and its size is a multiple of 8 (docs/specs/
 * architecture/object/index.md), so the walk steps in 8s. Start
 * at 0; each step answers the object at off and moves on. */
typedef struct {
    size_t off; /* the next object to read; the walk ends when it reaches end */
    size_t end; /* the bound: the frontier, band_len of open */
} pymergetic_rxf_intrinsic_band_walk_t;

/* Step to the next object: read the one at cursor->off, answer its
 * offset, its size and its id (identity.me, when it carries the
 * word). Returns 1 while an object was read, 0 at the end of the
 * band, -1 on a malformed object (the walk stops). */
int pymergetic_rxf_intrinsic_band_walk(
    const uint8_t *band, size_t band_len, pymergetic_rxf_intrinsic_band_walk_t *cursor,
    pymergetic_rxf_intrinsic_band_step_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::band {
using walk_t = pymergetic_rxf_intrinsic_band_walk_t;

static inline int walk(const uint8_t *band, size_t band_len, walk_t &cursor, step_t &out) {
    return pymergetic_rxf_intrinsic_band_walk(band, band_len, &cursor, &out);
}
} /* namespace pymergetic::rxf::intrinsic::band */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_BAND_WALK_H */
