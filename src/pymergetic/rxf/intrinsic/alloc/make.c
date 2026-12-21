/* pymergetic.rxf.intrinsic.alloc.make — the unit.
 *
 * The header is the ABI (make.h); this unit includes it and the
 * walk of the band package (the scan under everything — the hole
 * search rides it: every object's end names where a hole may
 * start).
 */
#include "pymergetic/rxf/intrinsic/alloc/make.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_alloc_make(
    const uint8_t *band, size_t band_len, size_t from, size_t to, size_t obj_len, size_t *out_off
) {
    if (from > to || to > band_len || (obj_len & 7u) != 0u) {
        return -1;
    }
    /* the hole search rides the scan itself (not band.walk: a
     * walk STOPS on a malformed place — its law — but a SEARCH
     * steps over holes: a hole is not an error, it is the thing
     * the search looks for). At each aligned candidate: a
     * well-formed object steps prev_end past its end; a hole
     * that fits answers; a malformed candidate (the hole's
     * middle) advances to the next aligned place. */
    size_t prev_end = pymergetic_rxf_intrinsic_core_align_up(from);
    while (prev_end < to) {
        pymergetic_rxf_intrinsic_core_layout_t lay;
        if (pymergetic_rxf_intrinsic_core_layout_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, prev_end), &lay
            )
            == 0) {
            if (prev_end + lay.total_len > to) {
                return -1; /* an object runs past the range */
            }
            prev_end += lay.total_len; /* the object stands: no hole here */
            continue;
        }
        /* a hole starts at prev_end: find its end — the next
         * aligned place where an object begins */
        size_t hole_end = prev_end + 8u;
        while (hole_end < to) {
            pymergetic_rxf_intrinsic_core_layout_t probe;
            if (pymergetic_rxf_intrinsic_core_layout_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, hole_end), &probe
                )
                == 0) {
                break; /* the object after the hole */
            }
            hole_end += 8u;
        }
        if (hole_end > to) {
            hole_end = to;
        }
        if (hole_end - prev_end >= obj_len) {
            *out_off = prev_end; /* the hole fits */
            return 0;
        }
        prev_end = hole_end; /* too small: the search goes on */
    }
    /* no hole fits: the range's end (the caller extends there) */
    *out_off = to;
    return 0;
}
