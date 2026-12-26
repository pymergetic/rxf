/* pymergetic.rxf.intrinsic.index.take_seat — the seat's
 * trampoline for the take door (ROUND DS).
 *
 * The header is the ABI: one function forwarding the take door's
 * own C ABI — the trampoline the seed's Binary carries when the
 * door's real body stays outside the subset (the seat's service,
 * take_seat.c's own law). */
#ifndef PYMERGETIC_RXF_INTRINSIC_INDEX_TAKE_SEAT_H
#define PYMERGETIC_RXF_INTRINSIC_INDEX_TAKE_SEAT_H

#include "pymergetic/rxf/intrinsic/index/take.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The seat trampoline: flip the drawn placeholder's pair to the
 * laid object (band, band_len, placeholder_id, dst_off, obj,
 * obj_len) — the one baked bridge word hands the words to the
 * take door, the door owns the flip (the pair names the object). */
int pymergetic_rxf_intrinsic_index_take_seat(
    uint8_t *band, size_t band_len, uint64_t placeholder_id, size_t dst_off,
    const uint8_t *obj, size_t obj_len
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::index {
static inline int take_seat(uint8_t *band, size_t band_len, uint64_t placeholder_id,
                            size_t dst_off, const uint8_t *obj, size_t obj_len) {
    return pymergetic_rxf_intrinsic_index_take_seat(
        band, band_len, placeholder_id, dst_off, obj, obj_len
    );
}
} /* namespace pymergetic::rxf::intrinsic::index */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_INDEX_TAKE_SEAT_H */
