/* pymergetic.rxf.intrinsic.alloc.compact — the unit.
 *
 * The header is the ABI (compact.h); this unit includes it and
 * the package faces it needs: the shared header walk of core
 * (the layout probe), the snippet primitives (the byte copy).
 *
 * The move law (header.md — The lock protocol): new bytes first,
 * rebind last. Downward moves copy forward (the destination
 * never overlaps the source ahead of it); pinned objects stay.
 * The rebind is the caller's: band.save rebuilds the pairs from
 * the fresh walk.
 */
#include "pymergetic/rxf/intrinsic/alloc/compact.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_alloc_compact(
    uint8_t *band, size_t band_len, size_t from, size_t to, size_t *out_frontier
) {
    if (from > to || to > band_len) {
        return -1;
    }
    /* the pull-together: walk the range object by object (the
     * probe-scan: a malformed candidate inside a hole is not an
     * error — compaction is what fills it). Every object moves
     * down to the write cursor; pinned objects (code.use.count
     * with a nonzero word) stay in place — the writer steps
     * over them and the holes before them stay (the protocol's
     * law: compact and grow leave every object with count > 0
     * where it is). */
    size_t write_at = pymergetic_rxf_intrinsic_core_align_up(from);
    size_t probe = write_at;
    while (probe < to) {
        pymergetic_rxf_intrinsic_core_layout_t lay;
        if (pymergetic_rxf_intrinsic_core_layout_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, probe), &lay
            )
            != 0) {
            probe += 8u; /* the hole: nothing to move */
            continue;
        }
        if (probe + lay.total_len > to) {
            return -1; /* an object runs past the range */
        }
        /* the pinned check (use.md: the count beats the lock) */
        uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&lay.header, 7u);
        int pinned = 0;
        if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT) != 0u) {
            size_t place;
            if (pymergetic_rxf_intrinsic_core_word_place(
                    &lay, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &place
                )
                == 0) {
                uint64_t count = pymergetic_rxf_intrinsic_core_word_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, probe + place), 8u
                );
                pinned = count != 0u;
            }
        }
        if (pinned) {
            /* it stays: the writer steps over it (the holes before
             * it stay — it may not move) */
            if (probe != write_at) {
                /* leave the hole; the next movable object lands after it */
            }
            write_at = probe + lay.total_len;
            probe += lay.total_len;
            continue;
        }
        if (probe != write_at) {
            /* the move: new bytes first (header.md) — a downward
             * copy never overlaps ahead */
            for (size_t i = 0; i < lay.total_len; ++i) {
                pymergetic_rxf_intrinsic_core_byte_set(
                    band + write_at + i,
                    pymergetic_rxf_intrinsic_core_byte_get(band + probe + i)
                );
            }
        }
        write_at += lay.total_len;
        probe += lay.total_len;
    }
    *out_frontier = write_at;
    /* the rebind: the index pairs follow the objects — the caller
     * runs band.save (the pairs from a fresh walk). */
    return 0;
}
