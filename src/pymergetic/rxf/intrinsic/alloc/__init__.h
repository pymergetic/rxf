/* pymergetic.rxf.intrinsic.alloc — the C face of the allocation
 * & sections machinery.
 *
 * The cluster (docs/specs/architecture/intrinsics.md —
 * Allocation & sections): make, free, compact, of. Objects come
 * and go; the band stays whole. Growth is an alloc, not a format
 * rule (code.md): a run that outgrows its place is made anew.
 *
 * The section law (docs/specs/architecture/object/caps/size.md —
 * Growth is an alloc): sections of low weight stand toward the
 * end of the band; temp works like an elastic band — objects are
 * placed where there is room, the section stretches toward the
 * frontier; holes between objects, trash behind released ones,
 * the ordinary churn of a living section. A compacted band
 * re-tightens it.
 *
 * Round 1 of the cluster carries the doors that work without the
 * section arithmetic: make (the hole search on a linear band —
 * the first fit at or after the frontier of a section), free
 * (mark — the gate lock flips, the pair stays until compaction),
 * of (the weight arithmetic), compact (the pull-together of a
 * linear range). The section/border arithmetic lands when the
 * seed band carries the borders.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_ALLOC_PACKAGE_H
#define PYMERGETIC_RXF_INTRINSIC_ALLOC_PACKAGE_H

#include "pymergetic/rxf/intrinsic/core/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the weight arithmetic (docs/specs/architecture/intrinsics.md —
 * Allocation & sections — `of`: which section an object of this
 * weight lands in; seed.md — The band of the seed: 255 root,
 * 240 bootstrap (round W1 — the weight boundary: the boot
 * chain's own border between root and core), 224 core,
 * 208 stdlib, 192 driver, 184 os, 176 original, 144 state,
 * 80 temp — round S3 anchors the three between core and
 * original: they ship empty, the borders reserve the room —
 * and 0: the closing border (round S4), the band's last
 * object, reserve 0, behind the lightest section's content.
 * The weights of the seed, heaviest first; a border OPENS its
 * section; the closing border opens none — it is the floor. */
#define PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_ROOT 255u        /* the root's section: the heaviest, the band's own metadata */
#define PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_BOOTSTRAP 240u  /* the boot chain's minimal closure (round W1's boundary) */
#define PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_CORE 224u       /* the floor's own doors and headers */
#define PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_STDLIB 208u      /* the standard library objects (round S3: ships empty, the border reserves the room) */
#define PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_DRIVER 192u      /* the driver objects (round S3: empty, reserved) */
#define PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_OS 184u         /* the os objects (round S3: empty, reserved) */
#define PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_ORIGINAL 176u    /* the user program's original objects */
#define PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_STATE 144u       /* the long-lived state objects */
#define PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_TEMP 80u         /* the temp section: elastic, stretches toward the frontier */
#define PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_CLOSING 0u       /* the closing border (round S4): the band's last object, reserve 0, the floor behind the lightest content */

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::alloc {
inline constexpr uint64_t weight_root = PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_ROOT;
inline constexpr uint64_t weight_bootstrap = PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_BOOTSTRAP;
inline constexpr uint64_t weight_core = PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_CORE;
inline constexpr uint64_t weight_stdlib = PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_STDLIB;
inline constexpr uint64_t weight_driver = PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_DRIVER;
inline constexpr uint64_t weight_os = PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_OS;
inline constexpr uint64_t weight_original = PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_ORIGINAL;
inline constexpr uint64_t weight_state = PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_STATE;
inline constexpr uint64_t weight_temp = PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_TEMP;
inline constexpr uint64_t weight_closing = PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_CLOSING;
} /* namespace pymergetic::rxf::intrinsic::alloc */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_ALLOC_PACKAGE_H */
