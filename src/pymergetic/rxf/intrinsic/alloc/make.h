/* pymergetic.rxf.intrinsic.alloc.make — place a new object in
 * its section: the hole search, the gate write.
 *
 * The job (docs/specs/architecture/intrinsics.md — Allocation &
 * sections): the living band's placement door — where does a
 * made object land? Between objects that already stand: the
 * hole search walks the section's range for the first gap that
 * fits; the object lands there, the index rebinds. This is the
 * door every growth story ends in (code.md — Growth is an alloc).
 *
 * Round 1: the linear hole search over a range [from, to) — the
 * walk steps object by object (band.walk's law), the gap between
 * the end of one object and the next aligned place is the hole;
 * the first fit wins. When no hole fits, the frontier answer is
 * the place (the caller extends the band).
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_ALLOC_MAKE_H
#define PYMERGETIC_RXF_INTRINSIC_ALLOC_MAKE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Find the place for an object of obj_len bytes (a multiple of 8)
 * in the range [from, to): the first hole that fits, or the
 * range's end when none does (the caller extends). Returns 0 on
 * success; -1 when the range is malformed. out_off answers the
 * place. */
int pymergetic_rxf_intrinsic_alloc_make(
    const uint8_t *band, size_t band_len, size_t from, size_t to, size_t obj_len, size_t *out_off
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::alloc {
static inline int make(const uint8_t *band, size_t band_len, size_t from, size_t to,
                       size_t obj_len, size_t &out_off) {
    return pymergetic_rxf_intrinsic_alloc_make(band, band_len, from, to, obj_len, &out_off);
}
} /* namespace pymergetic::rxf::intrinsic::alloc */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_ALLOC_MAKE_H */
