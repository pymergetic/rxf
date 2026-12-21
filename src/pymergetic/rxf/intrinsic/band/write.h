/* pymergetic.rxf.intrinsic.band.write — lay a run of objects
 * onto fresh space, the writer's primitive.
 *
 * The job (docs/specs/architecture/intrinsics.md — Band reader &
 * writer): the writer's primitive. A run of already-made objects
 * (core.make wrote the bytes) lands on fresh space: the writer
 * appends them at the frontier and answers the offsets. Fresh
 * space means no hole search (alloc.make, Stage 6, is placement
 * between living objects); this door is what builds a band from
 * outside — the seat's minimum and the tools' writer.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_BAND_WRITE_H
#define PYMERGETIC_RXF_INTRINSIC_BAND_WRITE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Append one made object (obj, obj_len bytes — a whole object,
 * already padded to 8) at the frontier of the band. The band
 * buffer must have the room; the caller's frontier moves.
 * Returns 0 on success; -1 when the room is missing or the
 * object is not 8-aligned in length. out_off answers where the
 * object landed. */
int pymergetic_rxf_intrinsic_band_write(
    uint8_t *band, size_t band_len, size_t *io_frontier, const uint8_t *obj, size_t obj_len,
    size_t *out_off
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::band {
static inline int write(uint8_t *band, size_t band_len, size_t &frontier, const uint8_t *obj,
                         size_t obj_len, size_t &out_off) {
    return pymergetic_rxf_intrinsic_band_write(band, band_len, &frontier, obj, obj_len, &out_off);
}
} /* namespace pymergetic::rxf::intrinsic::band */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_BAND_WRITE_H */
