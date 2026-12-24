/* pymergetic.rxf.intrinsic.index — the C face of the id & index
 * machinery.
 *
 * The cluster (docs/specs/architecture/intrinsics.md — Id & index
 * machinery): next, build, lookup, drop. The id→offset tables are
 * the fast door behind id addressing (docs/specs/architecture/
 * object/addressing/id-index.md); their upkeep is the band's job.
 * This header is the package face: the shapes the leaves share —
 * nothing here compiles into a unit of its own.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_INDEX_PACKAGE_H
#define PYMERGETIC_RXF_INTRINSIC_INDEX_PACKAGE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The id→offset pair as it stands in an alloc object's payload
 * (id-index.md): 16 bytes, the id then the absolute offset. */
#define PYMERGETIC_RXF_INTRINSIC_INDEX_PAIR_BYTES 16u  /* the id word then the offset word: 8 + 8 */

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::index {
inline constexpr size_t pair_bytes = PYMERGETIC_RXF_INTRINSIC_INDEX_PAIR_BYTES;
} /* namespace pymergetic::rxf::intrinsic::index */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_INDEX_PACKAGE_H */
