/* pymergetic.rxf.intrinsic.core.find — the name walk: a path of
 * names to the object that carries it.
 *
 * The job (docs/specs/architecture/intrinsics.md — Object doors;
 * docs/specs/architecture/object/addressing/index.md — From a
 * path to the bytes): a dotted path names an object by where it
 * hangs. The tree turns the path into an id (down by
 * tree.bag.head, sideways by tree.item.next, comparing names —
 * docs/specs/architecture/object/addressing/tree.md — Finding a
 * child by name), the id turns into an offset through the alloc
 * pairs (id-index.md).
 *
 * Names carry no dot (a path is names joined by dots) and are at
 * most 255 bytes (identity.md).
 *
 * Naming (docs/specs/architecture/module-layout.md): the C face of
 * pymergetic.rxf.intrinsic.core.find is
 * pymergetic_rxf_intrinsic_core_find; the C++ face is
 * pymergetic::rxf::intrinsic::core::find.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_CORE_FIND_H
#define PYMERGETIC_RXF_INTRINSIC_CORE_FIND_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Resolve a dotted path against the band: start at the root, down
 * by bag.head, sideways by item.next, one level per name. Returns
 * 0 on success; -1 when a name has no match, an object on the way
 * is malformed, or the band is too small for the words it names.
 * out_offset answers the band offset of the found object. */
int pymergetic_rxf_intrinsic_core_find(
    const uint8_t *band, size_t band_len, const uint8_t *path, size_t path_len,
    size_t *out_offset
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::core {
static inline int find(const uint8_t *band, size_t band_len, const uint8_t *path, size_t path_len,
                       size_t &out_offset) {
    return pymergetic_rxf_intrinsic_core_find(band, band_len, path, path_len, &out_offset);
}
} /* namespace pymergetic::rxf::intrinsic::core */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_CORE_FIND_H */
