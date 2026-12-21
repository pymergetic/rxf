/* pymergetic.rxf.intrinsic.index.lookup — the unit.
 *
 * The header is the ABI (lookup.h); this unit includes it and the
 * package faces it needs: the shared header walk of core.
 */
#include "pymergetic/rxf/intrinsic/index/lookup.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/index/__init__.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_index_lookup(
    const uint8_t *band, size_t band_len, uint64_t id, size_t *out_offset
) {
    /* the root is the first alloc object; the ring runs through
     * index.next until it closes on the root again (id-index.md) */
    size_t table_off = 0u;
    size_t first = table_off;
    for (;;) {
        if (table_off >= band_len) {
            return -1;
        }
        pymergetic_rxf_intrinsic_core_layout_t table;
        if (pymergetic_rxf_intrinsic_core_layout_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, table_off), &table
            )
            != 0) {
            return -1;
        }
        if (table_off + table.total_len > band_len) {
            return -1;
        }
        uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&table.header, 2u);
        if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT) == 0u) {
            return -1; /* not an alloc object */
        }
        uint64_t count = 0;
        if (pymergetic_rxf_intrinsic_core_word_get(
                pymergetic_rxf_intrinsic_core_ptr_add(band, table_off),
                2u,
                PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT,
                &count
            )
            != 0) {
            return -1;
        }
        /* the pairs ride in the payload: id (8) then offset (8) */
        for (uint64_t i = 0; i < count; ++i) {
            size_t pair = table.payload_off + PYMERGETIC_RXF_INTRINSIC_INDEX_PAIR_BYTES * (size_t)i;
            if (pair + PYMERGETIC_RXF_INTRINSIC_INDEX_PAIR_BYTES > table.total_len) {
                return -1; /* a pair past the object */
            }
            uint64_t pid = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, table_off + pair), 8u
            );
            if (pid == id) {
                *out_offset = (size_t)pymergetic_rxf_intrinsic_core_word_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, table_off + pair + 8u), 8u
                );
                return 0;
            }
        }
        /* the next table in the ring */
        uint64_t next = 0;
        if (pymergetic_rxf_intrinsic_core_word_get(
                pymergetic_rxf_intrinsic_core_ptr_add(band, table_off),
                2u,
                PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT,
                &next
            )
            != 0) {
            return -1;
        }
        if ((size_t)next == first) {
            return -1; /* the ring closed: the id is not in the band */
        }
        table_off = (size_t)next;
    }
}
