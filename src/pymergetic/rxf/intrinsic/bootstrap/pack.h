/* pymergetic.rxf.intrinsic.bootstrap.pack — lay a run of objects
 * onto a band image from the outside: the external build's
 * writer primitive.
 *
 * The job (docs/specs/architecture/intrinsics.md — Bootstrap &
 * band build): an image is a band plus loader bytes in front —
 * [seat binary for the target arch][band]. pack lays the seat
 * binary in front of the band and the world words already name
 * the loader space (groups.md: world.offset is where the band's
 * first byte sits in physical memory — the loader's bytes are
 * below it, the band never moves into them).
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_BOOTSTRAP_PACK_H
#define PYMERGETIC_RXF_INTRINSIC_BOOTSTRAP_PACK_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Lay a band into an image with loader bytes in front: copy the
 * band (band_len bytes, already saved/frozen) to image + seat_len
 * and answer where the band starts (seat_len — the caller wrote
 * the seat bytes there first). The image buffer must hold
 * seat_len + band_len. Returns 0 on success; -1 when the room
 * is missing. out_band_off answers where the band landed. */
int pymergetic_rxf_intrinsic_bootstrap_pack(
    uint8_t *image, size_t image_len, size_t seat_len,
    const uint8_t *band, size_t band_len, size_t *out_band_off
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::bootstrap {
static inline int pack(uint8_t *image, size_t image_len, size_t seat_len, const uint8_t *band,
                       size_t band_len, size_t &out_band_off) {
    return pymergetic_rxf_intrinsic_bootstrap_pack(image, image_len, seat_len, band, band_len,
                                                   &out_band_off);
}
} /* namespace pymergetic::rxf::intrinsic::bootstrap */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_BOOTSTRAP_PACK_H */
