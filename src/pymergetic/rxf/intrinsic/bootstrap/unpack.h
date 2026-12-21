/* pymergetic.rxf.intrinsic.bootstrap.unpack — open a packed
 * image: find world.offset, check magic, answer the band.
 *
 * The job (docs/specs/architecture/intrinsics.md — Bootstrap &
 * band build): the seat's first read of an image inside loader
 * bytes. An image is a band plus loader bytes in front
 * ([seat][band]); unpack scans for the band, checks the stamp
 * and answers where the band lives and what its world words say.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_BOOTSTRAP_UNPACK_H
#define PYMERGETIC_RXF_INTRINSIC_BOOTSTRAP_UNPACK_H

#include "pymergetic/rxf/intrinsic/bootstrap/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Open a packed image: scan for the band (the shared scan of the
 * package face), check the stamp, answer the band offset inside
 * the image and the world words of its root. Returns 0 on
 * success; -1 when the image holds no band or the root is
 * malformed. */
int pymergetic_rxf_intrinsic_bootstrap_unpack(
    const uint8_t *image, size_t image_len, pymergetic_rxf_intrinsic_bootstrap_unpacked_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::bootstrap {
static inline int unpack(const uint8_t *image, size_t image_len, unpacked_t &out) {
    return pymergetic_rxf_intrinsic_bootstrap_unpack(image, image_len, &out);
}
} /* namespace pymergetic::rxf::intrinsic::bootstrap */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_BOOTSTRAP_UNPACK_H */
