/* pymergetic.rxf.intrinsic.alloc.of — the weight arithmetic:
 * which section an object of this weight lands in.
 *
 * The job (docs/specs/architecture/intrinsics.md — Allocation &
 * sections; docs/specs/architecture/object/addressing/id-index.
 * md — A border: weight and reserve): the band is sorted by the
 * weight of its borders, heaviest first; a border OPENS its
 * section (the section-opener law). The `of` job answers the
 * section arithmetic: an object lands in the section its weight
 * names — the section of the NEXT HEAVIER border, the border
 * that opens it. The leaf names the job without the stem
 * (section.of).
 *
 * Round S4 — THE CLOSING BORDER: the band's last object is a
 * border of weight 0, reserve 0, standing behind the lightest
 * section's content (the seed's temp section). of(x) names the
 * border that OPENS the section x lands in; the closing border
 * opens NO section — behind it is nothing — so the ladder reads
 * it as the FLOOR: of(0) = 0 (the closing border names itself),
 * and every weight at or below the lightest section border
 * (the seed's temp, 80) lands in temp's section, never behind
 * the closing border. A weight of 0 is the closing border's
 * own answer; a plain object never carries weight 0.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_ALLOC_OF_H
#define PYMERGETIC_RXF_INTRINSIC_ALLOC_OF_H

#include "pymergetic/rxf/intrinsic/alloc/__init__.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The section rank of a weight: the band's borders stand heaviest
 * first; every weight between two border weights lands in the
 * section of the NEXT HEAVIER border — the border that OPENS the
 * section (its weight is the smallest border weight at or above
 * the object's own). The answer names the section by its
 * border's weight: 255 (root section), 240 (bootstrap, round W1
 * — the boot chain's border between root and core), 224 (core),
 * 208 (stdlib), 192 (driver), 184 (os), 176 (original), 144
 * (state), 80 (temp)
 * — the round-S3 anchors sit between core and original, their
 * sections empty today. A weight heavier than root is root's; a
 * weight at or below temp's border (the lightest section) is
 * temp's — the closing border (0, round S4) opens no section, it
 * is the floor everything lands above: of(0) = 0 names it, and
 * no positive weight answers it. */
static inline uint64_t pymergetic_rxf_intrinsic_alloc_of(uint64_t weight) {
    if (weight > PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_ROOT) {
        return PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_ROOT;
    }
    if (weight > PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_BOOTSTRAP) {
        return PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_ROOT;
    }
    if (weight > PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_CORE) {
        return PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_BOOTSTRAP;
    }
    if (weight > PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_STDLIB) {
        return PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_CORE;
    }
    if (weight > PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_DRIVER) {
        return PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_STDLIB;
    }
    if (weight > PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_OS) {
        return PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_DRIVER;
    }
    if (weight > PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_ORIGINAL) {
        return PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_OS;
    }
    if (weight > PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_STATE) {
        return PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_ORIGINAL;
    }
    if (weight > PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_TEMP) {
        return PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_STATE;
    }
    if (weight == 0u) {
        return 0u; /* the closing border names itself: the floor */
    }
    return PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_TEMP;
}

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::alloc {
static inline uint64_t of(uint64_t weight) {
    return pymergetic_rxf_intrinsic_alloc_of(weight);
}
} /* namespace pymergetic::rxf::intrinsic::alloc */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_ALLOC_OF_H */
