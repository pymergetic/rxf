/* pymergetic.rxf.intrinsic.index.drop — drop a table that no
 * longer pays.
 *
 * The job (docs/specs/architecture/intrinsics.md — Id & index
 * machinery): the upkeep end of the id→offset tables. A table
 * whose pairs no reader walks (a compacted band rebuilt the
 * index into fewer tables) costs payload without paying lookups
 * — drop unhooks it from the alloc ring and answers its offset;
 * the bytes are the allocation's business (alloc.free).
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_INDEX_DROP_H
#define PYMERGETIC_RXF_INTRINSIC_INDEX_DROP_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Drop the alloc table at table_off: close the alloc ring around
 * it (the neighbours' index.prev/next), answer its offset (the
 * caller frees the bytes). The root itself never drops — the
 * first table stays (id-index.md: the root is the first alloc
 * object). Returns 0 on success; -1 when the table is the root
 * or malformed. out_len answers the dropped object's length (the
 * room it held). */
int pymergetic_rxf_intrinsic_index_drop(
    uint8_t *band, size_t band_len, size_t table_off, size_t *out_len
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::index {
static inline int drop(uint8_t *band, size_t band_len, size_t table_off, size_t &out_len) {
    return pymergetic_rxf_intrinsic_index_drop(band, band_len, table_off, &out_len);
}
} /* namespace pymergetic::rxf::intrinsic::index */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_INDEX_DROP_H */
