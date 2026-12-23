/* pymergetic.rxf.intrinsic.index.mint_pool — the unit.
 *
 * The header is the ABI (mint_pool.h); this unit includes it and
 * the doors it calls — lookup (the register's offset), word_get
 * (the series words), word_set (the cursor's walk).
 *
 * THE DRAW (id-index.md — *The placeholder mint*): n ids from the
 * register's series, no world walk. The law is the register's own
 * three words: hold.inst.head names the series' first id,
 * hold.inst.count its length, ring.inst.next the cursor (the next
 * UNDRAWN id — the holder's member-word, the same bit a run
 * carries, read on the holder as the hand that points at the
 * next member). The door hands out [cursor, cursor+n), refuses
 * when the series does not reach that far (the overflow law:
 * drawn ids stay drawn, an exhausted series is never silently
 * extended — the caller fills first), and walks the cursor. The
 * ids drawn here are placeholders: their objects exist (the
 * fill laid them), so the no-gap law holds — the walk stays
 * gate-to-gate.
 */
#include "pymergetic/rxf/intrinsic/index/mint_pool.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_index_mint_pool(
    uint8_t *band, size_t band_len, uint64_t register_id, uint64_t n, uint64_t *out_ids
) {
    /* the register's offset */
    size_t reg_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, register_id, &reg_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t reg;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + reg_off, &reg) != 0) {
        return -1;
    }

    /* the register's words: hold.inst.head (the series head),
     * hold.inst.count (the length), ring.inst.next (the cursor) */
    uint8_t c4 = pymergetic_rxf_intrinsic_core_caps_get(&reg.header, 4u);
    uint8_t c5 = pymergetic_rxf_intrinsic_core_caps_get(&reg.header, 5u);
    if ((c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_HEAD) == 0u
        || (c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_COUNT) == 0u
        || (c5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_NEXT) == 0u) {
        return -1; /* not a register: the series words are missing */
    }
    uint64_t head = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            band + reg_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_HEAD, &head
        )
        != 0) {
        return -1;
    }
    uint64_t count = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            band + reg_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_COUNT, &count
        )
        != 0) {
        return -1;
    }
    uint64_t cursor = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            band + reg_off, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_NEXT, &cursor
        )
        != 0) {
        return -1;
    }

    /* the series bounds: the cursor must sit inside [head, head+count],
     * and the draw must fit the series' tail (the overflow law: drawn
     * ids stay drawn — an exhausted series is never silently extended;
     * the caller fills first) */
    if (cursor < head || cursor > head + count) {
        return -1; /* the cursor sits outside the series: the register lies */
    }
    uint64_t room = head + count - cursor;
    if (room < n) {
        return -1; /* the series' tail is short: fill first */
    }

    /* the answers: rising ids from the cursor */
    for (uint64_t i = 0u; i < n; ++i) {
        out_ids[i] = cursor + i;
    }

    /* the cursor walks past the drawn ids (the caller holds the
     * register's gate lock — the cursor is a register edit) */
    if (pymergetic_rxf_intrinsic_core_word_set(
            band + reg_off, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_NEXT, cursor + n
        )
        != 0) {
        return -1;
    }
    return 0;
}
