/* pymergetic.rxf.intrinsic.index.drop — the unit.
 *
 * The header is the ABI (drop.h); this unit includes it and the
 * doors it calls — the layout walk, the word doors (the ring
 * words), lookup (the offset check).
 */
#include "pymergetic/rxf/intrinsic/index/drop.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/types/object.h"

#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_index_drop(
    uint8_t *band, size_t band_len, size_t table_off, size_t *out_len
) {
    if (table_off >= band_len || table_off == 0u) {
        return -1; /* the root is the first table: it never drops */
    }
    pymergetic_rxf_intrinsic_core_layout_t table;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + table_off, &table) != 0) {
        return -1;
    }
    uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&table.header, 2u);
    if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_PREV) == 0u
        || (c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT) == 0u) {
        return -1; /* not an alloc object of the ring */
    }
    size_t place;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &table, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_PREV, &place
        )
        != 0) {
        return -1;
    }
    uint64_t prev_off =
        pymergetic_rxf_intrinsic_core_word_read(band + table_off + place, 8u);
    if (pymergetic_rxf_intrinsic_core_word_place(
            &table, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT, &place
        )
        != 0) {
        return -1;
    }
    uint64_t next_off =
        pymergetic_rxf_intrinsic_core_word_read(band + table_off + place, 8u);

    /* the ring closes over the dropped table */
    pymergetic_rxf_intrinsic_core_layout_t prev_lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + prev_off, &prev_lay) != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_set(
            band + prev_off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT, next_off
        )
        != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t next_lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + next_off, &next_lay) != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_set(
            band + next_off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_PREV, prev_off
        )
        != 0) {
        return -1;
    }
    *out_len = table.total_len;
    return 0;
}
