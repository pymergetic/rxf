/* pymergetic.rxf.intrinsic.bootstrap.seat — the loader stub: the
 * few hundred bytes that find the band, read the root, resolve
 * the arch and jump to init.
 *
 * The job (docs/specs/architecture/intrinsics.md — Bootstrap &
 * band build): the seat stub is **one more Face of the floor**
 * — its source is a normal source object, its binaries are
 * normal binary objects per arch, and the compiler emits them
 * with the same cross-emit it uses for every intrinsic. pack
 * lays the stub in front of the band: the image ships as
 * [seat binary for the target arch][band].
 *
 * The stub is special in ONE way only: it runs before the band
 * is opened, so the running system addresses it as loader bytes
 * (in front of world.offset), never as a band object. The band
 * carries its source and binaries as the source of truth
 * (intrinsics.md — the loader is a band citizen).
 *
 * The host seat: this leaf declares the Face; the emitted bytes
 * are the cross-compile's business (a later round). The law of
 * what it does (find the magic, read the root, walk a few names,
 * jump — plain snippet-C) is the source's text.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_BOOTSTRAP_SEAT_H
#define PYMERGETIC_RXF_INTRINSIC_BOOTSTRAP_SEAT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The seat's door: where the band starts inside the image —
 * the stub's own law (find the magic), the answer the loader
 * hands to init. The entry helper (the offset the loader jumps
 * to) is a static inline below — the snippet law, one door per
 * unit (code.md). */
int pymergetic_rxf_intrinsic_bootstrap_seat_scan(
    const uint8_t *image, size_t image_len, size_t *out_band_off
);

/* the stub's entry offset: the first instruction the hardware
 * runs (the loader bytes in front of world.offset). A snippet —
 * the host face and the emitted bytes answer the same constant. */
static inline int pymergetic_rxf_intrinsic_bootstrap_seat_entry(size_t *out_entry) {
    *out_entry = 0u;
    return 0;
}

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::bootstrap {
static inline int seat_entry(size_t &out_entry) {
    return pymergetic_rxf_intrinsic_bootstrap_seat_entry(&out_entry);
}
} /* namespace pymergetic::rxf::intrinsic::bootstrap */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_BOOTSTRAP_SEAT_H */
