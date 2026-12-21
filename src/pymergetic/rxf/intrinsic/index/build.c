/* pymergetic.rxf.intrinsic.index.build — the unit.
 *
 * The header is the ABI (build.h); this unit includes it and the
 * package faces it needs: the shared header walk of core and the
 * walk of the band package.
 */
#include "pymergetic/rxf/intrinsic/index/build.h"

#include "pymergetic/rxf/intrinsic/band/__init__.h"
#include "pymergetic/rxf/intrinsic/band/walk.h"
#include <stddef.h>
#include <stdint.h>

/* Sort the pairs by id: a plain insertion sort — the pairs come
 * from a walk in offset order, and ids are made in rising order,
 * so the array is nearly sorted; insertion is the honest cost. */
static void sort_pairs(uint64_t *pairs, size_t n) {
    for (size_t i = 1u; i < n; ++i) {
        uint64_t id = pairs[2 * i];
        uint64_t off = pairs[2 * i + 1u];
        size_t j = i;
        while (j > 0u && pairs[2 * (j - 1u)] > id) {
            pairs[2 * j] = pairs[2 * (j - 1u)];
            pairs[2 * j + 1u] = pairs[2 * (j - 1u) + 1u];
            --j;
        }
        pairs[2 * j] = id;
        pairs[2 * j + 1u] = off;
    }
}

int pymergetic_rxf_intrinsic_index_build_collect(
    const uint8_t *band, size_t band_len,
    uint64_t *out_pairs, size_t max_pairs, pymergetic_rxf_intrinsic_index_built_t *out
) {
    out->count = 0u;
    out->consistent = 1;

    /* walk the band, take every object that carries identity.me */
    pymergetic_rxf_intrinsic_band_walk_t cursor = {0u, band_len};
    pymergetic_rxf_intrinsic_band_step_t step;
    size_t n = 0u;
    int rc;
    while ((rc = pymergetic_rxf_intrinsic_band_walk(band, band_len, &cursor, &step)) == 1) {
        if (step.has_id == 0) {
            continue;
        }
        if (n < max_pairs) {
            out_pairs[2 * n] = step.id;
            out_pairs[2 * n + 1u] = (uint64_t)step.off;
        } else {
            return -1; /* the caller's room is too small */
        }
        ++n;
    }
    if (rc < 0) {
        return -1; /* a malformed object: refused */
    }

    /* the pairs in id order (id-index.md — The pairs are sorted) */
    sort_pairs(out_pairs, n);
    for (size_t i = 1u; i < n; ++i) {
        if (out_pairs[2 * (i - 1u)] >= out_pairs[2 * i]) {
            out->consistent = 0; /* ids must be unique and rising */
            break;
        }
    }
    out->count = (uint64_t)n;
    return 0;
}
