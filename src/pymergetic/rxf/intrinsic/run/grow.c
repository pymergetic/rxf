/* pymergetic.rxf.intrinsic.run.grow — the unit.
 *
 * The header is the ABI (grow.h); this unit includes it and the
 * doors it calls — lookup, make (the new run), bytes_get/bytes_
 * set (the copy), the layout walk. Growth is an alloc: the new
 * run is made, the bytes copy, the place changes — no slack law.
 */
#include "pymergetic/rxf/intrinsic/run/grow.h"

#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/bytes_set.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/intrinsic/run/__init__.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_run_grow(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t run_id, size_t stack_bytes,
    pymergetic_rxf_intrinsic_run_made_t *out
) {
    /* the old run by id */
    size_t old_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, run_id, &old_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t old_run;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + old_off, &old_run) != 0) {
        return -1;
    }
    if (stack_bytes < old_run.payload_bytes) {
        return -1; /* growth grows: the new room must hold the old stack */
    }

    /* the copy of the live frames (at most the old payload) */
    uint8_t frames[512];
    size_t n = old_run.payload_bytes;
    if (n > sizeof(frames)) {
        return -1; /* round 1 grows small runs; a streaming copy is a later round */
    }
    int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
        band + old_off, pymergetic_rxf_intrinsic_core_bytes_payload, frames, sizeof(frames)
    );
    if (got < 0 || (size_t)got != n) {
        return -1;
    }

    /* the grow writes the same object with more payload: the id
     * stays (the index keeps its pair — only the place moves),
     * the ring words carry over. Growth is an alloc, no slack. */
    uint64_t prev = 0u;
    uint64_t next = 0u;
    uint8_t c5 = pymergetic_rxf_intrinsic_core_caps_get(&old_run.header, 5u);
    if ((c5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_PREV) != 0u) {
        if (pymergetic_rxf_intrinsic_core_word_get(
                band + old_off, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_PREV, &prev
            )
            != 0) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_core_word_get(
                band + old_off, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_NEXT, &next
            )
            != 0) {
            return -1;
        }
    }

    /* write the grown object: the same id, the same ring, the
     * bigger stack with the copied frames */
    pymergetic_rxf_intrinsic_core_make_t spec;
    {
        pymergetic_rxf_intrinsic_core_make_len_t empty;
        empty.type_face = 0u;
        empty.type_impl = 0u;
        empty.face_is_set = 0u;
        empty.impl_is_set = 0u;
        empty.size_short = 0u;
        empty.size_long = 0u;
        empty.payload_short = 0u;
        empty.payload_long = 0u;
        empty.trash_short = 0u;
        empty.trash_long = 0u;
        empty.name_len_is_set = 0u;
        empty.payload = 0;
        empty.payload_bytes = 0u;
        empty.name = 0;
        empty.name_bytes = 0u;
        empty.trash_bytes = 0u;
        spec.len = empty;
    }
    unsigned w = 0u;
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
    spec.words[w].value = run_id; /* the id stays: the index keeps its pair */
    ++w;
    spec.words[w].caps_k = 5u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_PREV;
    spec.words[w].value = prev;
    ++w;
    spec.words[w].caps_k = 5u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_NEXT;
    spec.words[w].value = next;
    ++w;
    spec.nwords = w;
    spec.pairs = 0;
    spec.pairs_bytes = 0u;
    if (stack_bytes < 256u) {
        spec.len.payload_short = 1u;
    } else {
        spec.len.payload_long = 1u;
    }
    spec.len.payload_bytes = stack_bytes;

    uint8_t obj[1024];
    size_t obj_len = 0u;
    if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
        return -1;
    }
    if (obj_len > sizeof(obj)) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj)) != 0) {
        return -1;
    }

    /* lay the grown object on fresh space */
    size_t new_off = 0u;
    if (pymergetic_rxf_intrinsic_band_write(band, band_len, io_frontier, obj, obj_len, &new_off)
        != 0) {
        return -1;
    }
    /* copy the frames */
    pymergetic_rxf_intrinsic_core_layout_t new_lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + new_off, &new_lay) != 0) {
        return -1;
    }
    int64_t put = pymergetic_rxf_intrinsic_core_bytes_set(
        band + new_off, pymergetic_rxf_intrinsic_core_bytes_set_payload, frames, n
    );
    if (put < 0 || (size_t)put != n) {
        return -1;
    }

    out->run_off = new_off;
    out->run_id = run_id;
    out->stack_off = new_lay.payload_off;
    out->continuation_off = new_lay.payload_off;
    return 0;
}
