/* pymergetic.rxf.intrinsic.band.save_seat — the seat's
 * trampoline for the save door (ROUND DS).
 *
 * The header is the ABI: one function forwarding the save door's
 * own C ABI — the trampoline the seed's Binary carries when the
 * door's real body stays outside the subset (the seat's service,
 * save_seat.c's own law). */
#ifndef PYMERGETIC_RXF_INTRINSIC_BAND_SAVE_SEAT_H
#define PYMERGETIC_RXF_INTRINSIC_BAND_SAVE_SEAT_H

#include "pymergetic/rxf/intrinsic/band/save.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The seat trampoline: patch the save door's frontier word
 * (band, band_len, frontier) and hand the words to the door —
 * the trampoline carries the one baked bridge word, the door
 * owns the freeze (the tables, world.size). */
int pymergetic_rxf_intrinsic_band_save_seat(uint8_t *band, size_t band_len, size_t frontier);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::band {
static inline int save_seat(uint8_t *band, size_t band_len, size_t frontier) {
    return pymergetic_rxf_intrinsic_band_save_seat(band, band_len, frontier);
}
} /* namespace pymergetic::rxf::intrinsic::band */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_BAND_SAVE_SEAT_H */
