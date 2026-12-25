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
 *
 * ROUND BX — THE DOOR LAW (band/write.c's LX precedent): the unit
 * text stays inside the floor compiler's subset — parse + emit
 * produce this door's x86_64 binary, and the seed carries the
 * emitted bytes as the door's real Binary (code.md: "the real
 * bytes come from the floor's own compiler"). The body spells
 * its C semantics in the subset's constructs:
 *
 *   - THE CAPS GATE FOLDS INTO THE READS. The C door reads the
 *     register's layout once, then the caps bytes, then refuses
 *     on a clear bit; word_get performs that same walk per call
 *     (its own unit spells layout_read + word_place inside) and
 *     refuses EXACTLY when the bit is clear — so one word_get
 *     per series word, each in its own if-refuse, answers the
 *     same verdicts in the same order (a sequential if-chain,
 *     the subset's cleanest spelling of the || gate). The
 *     answers are byte for byte the door's before the rewrite.
 *   - The answers ride the WORD STORE through the pointer param
 *     (out_ids[i] = v — the param's pointee is a u64 kind, the
 *     subset's round BX), the for folds into while.
 *   - The door calls stay CALL nodes (lookup, word_get, word_set
 *     — real units with headers); the binary holds only the
 *     slot numbers, the bridge resolves them (code.md — the
 *     alias table), and the seed lays the alias pairs on the
 *     Impl so the call-law scan names the edges.
 */
#include "pymergetic/rxf/intrinsic/index/mint_pool.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_index_mint_pool(uint8_t *band, size_t band_len, uint64_t register_id,
                                             uint64_t n, uint64_t *out_ids) {
    /* the register's offset */
    size_t reg_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, register_id, &reg_off) != 0) {
        return -1;
    }

    /* the register's words: hold.inst.head (the series head),
     * hold.inst.count (the length), ring.inst.next (the cursor)
     * — one word_get each, the refusal IS the caps gate (the
     * door's own walk: a clear bit answers no word) */
    uint64_t head = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(band + reg_off, 4u, 0x40u, &head) != 0) {
        return -1; /* not a register: hold.inst.head missing */
    }
    uint64_t count = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(band + reg_off, 4u, 0x80u, &count) != 0) {
        return -1; /* not a register: hold.inst.count missing */
    }
    uint64_t cursor = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(band + reg_off, 5u, 0x02u, &cursor) != 0) {
        return -1; /* not a register: ring.inst.next missing */
    }

    /* the series bounds: the cursor must sit inside [head, head+count],
     * and the draw must fit the series' tail (the overflow law: drawn
     * ids stay drawn — an exhausted series is never silently extended;
     * the caller fills first) */
    if (cursor < head) {
        return -1; /* the cursor sits below the series: the register lies */
    }
    if (cursor > head + count) {
        return -1; /* the cursor sits past the series: the register lies */
    }
    uint64_t room = head + count - cursor;
    if (room < n) {
        return -1; /* the series' tail is short: fill first */
    }

    /* the answers: rising ids from the cursor (the word store
     * through the pointer param — the subset's round BX) */
    uint64_t i = 0u;
    while (i < n) {
        out_ids[i] = cursor + i;
        i = i + 1u;
    }

    /* the cursor walks past the drawn ids (the caller holds the
     * register's gate lock — the cursor is a register edit) */
    if (pymergetic_rxf_intrinsic_core_word_set(band + reg_off, 5u, 0x02u, cursor + n) != 0) {
        return -1;
    }
    return 0;
}
