/* pymergetic.rxf.intrinsic.run.make — the unit.
 *
 * The header is the ABI (make.h); this unit includes it and the
 * doors it calls — lookup, mint, make/write, word_set.
 */
#include "pymergetic/rxf/intrinsic/run/make.h"

#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/intrinsic/run/__init__.h"
#include "pymergetic/rxf/intrinsic/index/next.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_run_make(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t impl_id, size_t stack_bytes,
    pymergetic_rxf_intrinsic_run_made_t *out
) {
    /* the Impl must exist (the run pins it) */
    size_t impl_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, impl_id, &impl_off) != 0) {
        return -1;
    }

    /* the run's id */
    uint64_t run_id = 0u;
    if (pymergetic_rxf_intrinsic_index_mint(band, band_len, &run_id) != 0) {
        return -1;
    }

    /* the object: identity.me, ring.inst.prev/next self-closed
     * (round 1; the Impl's run ring is a later insert), the
     * stack as payload — the continuation word at its start is
     * written by make (0: a fresh call, types/run.h) */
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
    spec.words[w].value = run_id;
    ++w;
    spec.words[w].caps_k = 5u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_PREV;
    spec.words[w].value = run_id; /* self-closed (round 1) */
    ++w;
    spec.words[w].caps_k = 5u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_NEXT;
    spec.words[w].value = run_id;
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
    spec.len.payload = 0; /* the room only: make zeroes, the continuation rides at the start */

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
    size_t run_off = 0u;
    if (pymergetic_rxf_intrinsic_band_write(band, band_len, io_frontier, obj, obj_len, &run_off)
        != 0) {
        return -1;
    }

    /* the pair: the run must resolve immediately (park and resume
     * walk through lookup) — the root's table gains it, the same
     * law as edition.make. */
    {
        pymergetic_rxf_intrinsic_core_layout_t root;
        if (pymergetic_rxf_intrinsic_core_layout_read(band, &root) != 0) {
            return -1;
        }
        uint8_t rc2 = pymergetic_rxf_intrinsic_core_caps_get(&root.header, 2u);
        if ((rc2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT) == 0u
            || (rc2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE) == 0u) {
            return -1;
        }
        uint64_t table_count = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(
                band, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, &table_count
            )
            != 0) {
            return -1;
        }
        uint64_t size = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(
                band, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, &size
            )
            != 0) {
            return -1;
        }
        if (table_count >= size) {
            return -1;
        }
        size_t pair = root.payload_off + 16u * (size_t)table_count;
        if (pair + 16u > root.total_len) {
            return -1;
        }
        pymergetic_rxf_intrinsic_core_word_write(band + pair, 8u, run_id);
        pymergetic_rxf_intrinsic_core_word_write(band + pair + 8u, 8u, (uint64_t)run_off);
        if (pymergetic_rxf_intrinsic_core_word_set(
                band, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, table_count + 1u
            )
            != 0) {
            return -1;
        }
    }

    /* the answers: the payload place (the machine stack), the
     * continuation word's place (types/run.h: offset 0) */
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + run_off, &lay) != 0) {
        return -1;
    }
    out->run_off = run_off;
    out->run_id = run_id;
    out->stack_off = lay.payload_off;
    out->continuation_off = lay.payload_off + 0u; /* continuation at offset 0 */
    return 0;
}
