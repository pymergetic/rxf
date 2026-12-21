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

/* Pack an image the target's own seat opens (round 9 —
 * intrinsics.md: "The image builds its own loader" + "The right
 * stub for the target"): parse the seat unit's source text and
 * cross-emit it for arch_id through the floor's own compiler —
 * the same emit every intrinsic takes — then lay the image as
 * [seat of the target][band]: the emitted bytes at the image
 * start, padded to the word boundary (the band behind them
 * starts 8-aligned, the scan's law — object/index.md: an object
 * starts on an 8-byte boundary), the band behind them through
 * pack (the writer's primitive, unchanged).
 *
 * The seat source rides the band as a source object
 * (intrinsics.md — The loader is a band citizen: "the band
 * carries its source and binaries as the source of truth");
 * pack never reads the filesystem — the caller hands the text
 * the band ships. A builder on x86_64 writes an aarch64 image:
 * arch_id names the TARGET, not the builder.
 *
 * Returns 0 on success; -1 when the text does not parse, the arch
 * is not one the emitter knows, or the room is missing.
 * out_band_off answers where the band landed (behind the padded
 * seat — the offset the seat's own scan must name). */
int pymergetic_rxf_intrinsic_bootstrap_pack_seated(
    uint8_t *image, size_t image_len, const uint8_t *band, size_t band_len,
    const uint8_t *seat_text, size_t seat_text_len, uint64_t arch_id, size_t *out_band_off
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::bootstrap {
static inline int pack(uint8_t *image, size_t image_len, size_t seat_len, const uint8_t *band,
                       size_t band_len, size_t &out_band_off) {
    return pymergetic_rxf_intrinsic_bootstrap_pack(image, image_len, seat_len, band, band_len,
                                                   &out_band_off);
}

static inline int pack_seated(uint8_t *image, size_t image_len, const uint8_t *band,
                              size_t band_len, const uint8_t *seat_text, size_t seat_text_len,
                              uint64_t arch_id, size_t &out_band_off) {
    return pymergetic_rxf_intrinsic_bootstrap_pack_seated(
        image, image_len, band, band_len, seat_text, seat_text_len, arch_id, &out_band_off
    );
}
} /* namespace pymergetic::rxf::intrinsic::bootstrap */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_BOOTSTRAP_PACK_H */
