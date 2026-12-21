/* pymergetic.rxf.intrinsic.bootstrap — the C face of the seat &
 * band build.
 *
 * The cluster (docs/specs/architecture/intrinsics.md — Bootstrap
 * & band build): seat, setup, pack, unpack. The bootstrap order on
 * a machine with nothing (docs/specs/architecture/code.md):
 *
 *   loader bytes → unpack → setup → init → the band lives
 *
 * This header is the package face: the **scan** the doors share —
 * find the band inside an image with loader bytes in front
 * (docs/specs/architecture/object/caps/groups.md — the world
 * words are the band's own metadata). A helper in a header, no
 * unit of its own.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_BOOTSTRAP_PACKAGE_H
#define PYMERGETIC_RXF_INTRINSIC_BOOTSTRAP_PACKAGE_H

#include "pymergetic/rxf/intrinsic/band/open.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The scan: find the band inside an image with loader bytes in
 * front. An image ships as [seat binary][band]
 * (docs/specs/architecture/intrinsics.md — the loader is a band
 * citizen); the band's first byte is the root's gate, and the
 * root carries the magic stamp (docs/specs/architecture/object/
 * caps/magic.md). The scan walks the 8-aligned candidates (an
 * object starts on an 8-byte boundary, docs/specs/architecture/
 * object/index.md), validates each — the layout reads, the magic
 * word sits at its derived place — and answers the first that
 * holds. Loader bytes that look like a root by chance are
 * refused by the magic check. Returns 0 on success; -1 when the
 * image holds no band. */
static inline int pymergetic_rxf_intrinsic_bootstrap_scan(
    const uint8_t *image, size_t image_len, size_t *out_band_off
) {
    for (size_t at = 0; at + 8u <= image_len; at += 8u) {
        const uint8_t *cand = pymergetic_rxf_intrinsic_core_ptr_add(image, at);
        pymergetic_rxf_intrinsic_core_layout_t lay;
        if (pymergetic_rxf_intrinsic_core_layout_read(cand, &lay) != 0) {
            continue; /* not an object start */
        }
        if (at + lay.total_len > image_len) {
            continue; /* the object runs past the image */
        }
        /* the magic stamp at its derived place (magic.md) */
        uint8_t c6 = pymergetic_rxf_intrinsic_core_caps_get(&lay.header, 6u);
        if ((c6 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE) == 0u) {
            continue; /* no stamp: not a band root */
        }
        size_t place;
        if (pymergetic_rxf_intrinsic_core_word_place(
                &lay, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE, &place
            )
            != 0) {
            continue;
        }
        uint64_t stamp = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(cand, place), 8u
        );
        if (stamp != PYMERGETIC_RXF_INTRINSIC_BAND_MAGIC) {
            continue; /* a different word: refused */
        }
        *out_band_off = at; /* the band starts here */
        return 0;
    }
    return -1;
}

/* The opened image: what unpack answers — where the band starts
 * inside the image, and the world words of its root. */
typedef struct {
    size_t band_off; /* the band's first byte, as an image offset */
    pymergetic_rxf_intrinsic_band_opened_t opened; /* the world words */
} pymergetic_rxf_intrinsic_bootstrap_unpacked_t;

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::bootstrap {
using unpacked_t = pymergetic_rxf_intrinsic_bootstrap_unpacked_t;

static inline int scan(const uint8_t *image, size_t image_len, size_t &out_band_off) {
    return pymergetic_rxf_intrinsic_bootstrap_scan(image, image_len, &out_band_off);
}
} /* namespace pymergetic::rxf::intrinsic::bootstrap */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_BOOTSTRAP_PACKAGE_H */
