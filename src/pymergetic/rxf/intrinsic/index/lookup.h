/* pymergetic.rxf.intrinsic.index.lookup — the id of an object to
 * its band offset, the fast door.
 *
 * The job (docs/specs/architecture/intrinsics.md — Id & index
 * machinery): read the pairs of the alloc objects and answer the
 * offset at once. The walk is how the tables are checked and made
 * again (docs/specs/architecture/object/addressing/id-index.md);
 * this door is what everything faster builds on.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_INDEX_LOOKUP_H
#define PYMERGETIC_RXF_INTRINSIC_INDEX_LOOKUP_H

#include "pymergetic/rxf/intrinsic/index/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The offset of an id through the alloc pairs: walk the alloc
 * objects from the root, read their pairs, follow index.next
 * until the ring closes on the root again. Returns 0 on success;
 * -1 when the id is not in the band or a table is malformed. */
int pymergetic_rxf_intrinsic_index_lookup(
    const uint8_t *band, size_t band_len, uint64_t id, size_t *out_offset
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::index {
static inline int lookup(const uint8_t *band, size_t band_len, uint64_t id, size_t &out_offset) {
    return pymergetic_rxf_intrinsic_index_lookup(band, band_len, id, &out_offset);
}
} /* namespace pymergetic::rxf::intrinsic::index */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_INDEX_LOOKUP_H */
