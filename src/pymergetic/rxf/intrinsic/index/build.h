/* pymergetic.rxf.intrinsic.index.build — rebuild an id→offset
 * table after churn.
 *
 * The job (docs/specs/architecture/intrinsics.md — Id & index
 * machinery): the pairs follow the objects (docs/specs/
 * architecture/object/addressing/id-index.md — The pairs are
 * sorted, sorted by id over all alloc objects together). After
 * churn the tables no longer say what stands: build walks the
 * band, collects the id of every object that carries identity.me,
 * sorts the pairs and rewrites the tables — the root first, new
 * alloc objects behind it while the pairs do not fit.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_INDEX_BUILD_H
#define PYMERGETIC_RXF_INTRINSIC_INDEX_BUILD_H

#include "pymergetic/rxf/intrinsic/index/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The rebuild plan: what the walk found, and how the tables will
 * look. The caller hands the answers to band.write (the tables
 * are objects like the others — the builder of stage 3 lays them
 * onto fresh space). */
typedef struct {
    uint64_t count;   /* how many ids the band holds */
    uint64_t first_table_size;  /* the room of the root's table (unchanged) */
    int consistent;   /* 1 when the found ids are strictly rising, 0 otherwise */
} pymergetic_rxf_intrinsic_index_built_t;

/* Walk the band and collect the id/offset pairs: every object
 * that carries identity.me, in rising id order (ids are made in
 * rising order; a walk in offset order is not id order — build
 * sorts). out_pairs answers count pairs (id, offset), the caller
 * provides room for max_pairs. Returns 0 on success; -1 when the
 * band is malformed. */
int pymergetic_rxf_intrinsic_index_build_collect(
    const uint8_t *band, size_t band_len,
    uint64_t *out_pairs, size_t max_pairs, pymergetic_rxf_intrinsic_index_built_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::index {
using built_t = pymergetic_rxf_intrinsic_index_built_t;

static inline int build_collect(const uint8_t *band, size_t band_len, uint64_t *out_pairs,
                                size_t max_pairs, built_t &out) {
    return pymergetic_rxf_intrinsic_index_build_collect(band, band_len, out_pairs, max_pairs, &out);
}
} /* namespace pymergetic::rxf::intrinsic::index */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_INDEX_BUILD_H */
