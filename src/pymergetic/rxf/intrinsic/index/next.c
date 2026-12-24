/* pymergetic.rxf.intrinsic.index.next — the unit.
 *
 * The header is the ABI (next.h); this unit includes it and the
 * package faces it needs: the shared header walk of core and
 * the id probe of lookup (the mint's own verification).
 *
 * ROUND M1 — THE MINT OVERFLOW LAW (id-index.md: "Ids are used
 * again only after the counter has overflowed, but it must be
 * possible"): the counter alone is only right while the world
 * never wrapped. After a wrap the counter's id may be TAKEN by a
 * living object, so the mint verifies before it answers: it
 * probes the index and walks the counter past every id the
 * index knows, then answers the first free one and moves the
 * word past it — exactly the documented law.
 *
 * THE COST: the normal (unwrapped) case answers at once — the
 * candidate sits above every living id, so one probe rides P1's
 * halving search (a miss on a sorted table) and the walk ends;
 * the mint stays near-O(1) amortized. Only after a wrap does the
 * walk skip living ids, one probe each. The probe is lookup
 * itself: a pure reader that takes no locks (header.md's
 * gate-load law — probing under the root lock the caller holds
 * is safe; the door never takes a second lock), and its linear
 * fallback keeps the answer correct even on a LIVE table
 * mid-append, whose pairs the lower writes in insertion order,
 * out of id order, until the save restores the sorted law.
 *
 * ROUND CH — THE CIRCLE'S CURSOR: the mint answers the id; the
 * LAY is the caller's (band.write, fill — the object lands after
 * the mint names its id). The circle words (identity.prev/next,
 * identity.md — *The circle*) are threaded by the mint-and-lay
 * doors, and the root's own identity.prev is their CURSOR: the
 * id of the newest minted object. The mint keeps the cursor
 * honest the only way it can without writing a second object:
 * it records its own LAST answer on the root (one word, the
 * same root edit window the frontier's move rides), so a lay
 * door that lands the object next reads the cursor and threads
 * the circle through it. A root without the identity.prev word
 * (the pre-chain shape) keeps its old law exactly: the mint
 * answers, the cursor read refuses, the caller lays without
 * the words — the honest, never-silent downgrade.
 */
#include "pymergetic/rxf/intrinsic/index/next.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

/* The world.mint word place of the root, or -1 when the root
 * carries no mint word. */
static int mint_place(const uint8_t *band, size_t band_len, size_t *out_off, size_t *out_place) {
    if (band_len == 0u) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(band, &lay) != 0) {
        return -1;
    }
    uint8_t c6 = pymergetic_rxf_intrinsic_core_caps_get(&lay.header, 6u);
    if ((c6 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT) == 0u) {
        return -1; /* the root carries no mint word */
    }
    size_t place;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &lay, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT, &place
        )
        != 0) {
        return -1;
    }
    *out_off = 0u;
    *out_place = place;
    return 0;
}

int pymergetic_rxf_intrinsic_index_next(
    const uint8_t *band, size_t band_len, uint64_t *out_id
) {
    size_t root_off = 0u;
    size_t place = 0u;
    if (mint_place(band, band_len, &root_off, &place) != 0) {
        return -1;
    }
    *out_id = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, root_off + place), 8u
    );
    return 0;
}

int pymergetic_rxf_intrinsic_index_mint(
    uint8_t *band, size_t band_len, uint64_t *out_id
) {
    size_t root_off = 0u;
    size_t place = 0u;
    if (mint_place(band, band_len, &root_off, &place) != 0) {
        return -1;
    }
    uint64_t mint = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, root_off + place), 8u
    );
    /* M1 — the overflow law: an id the index already knows is
     * taken, so the counter walks past it. Only a RESOLVE walks
     * (an object holds the id); a probe the index refuses — a
     * miss, a band without tables (a fresh root, count 0), or a
     * malformed table, which the door answers as before, never
     * refusing the mint the root already licensed — names a
     * free id. Unwrapped, the candidate sits above every living
     * id and the first probe misses at once; only after a wrap
     * does this loop skip, one probe per living id. */
    size_t taken_off = 0u;
    while (pymergetic_rxf_intrinsic_index_lookup(band, band_len, mint, &taken_off) == 0) {
        ++mint;
    }
    *out_id = mint;
    /* the frontier moves under the root's gate lock (the caller
     * holds it — a world word is a root edit, groups.md) */
    pymergetic_rxf_intrinsic_core_word_write(
        pymergetic_rxf_intrinsic_core_ptr_add_mut(band, root_off + place), 8u, mint + 1u
    );

    /* CH — the circle's cursor moves in the same root edit
     * window: the root's identity.prev names the newest minted
     * id (the lay door threads the circle through it). A root
     * without the word keeps its old law — the cursor is the
     * circle's own upgrade, never the mint's refusal. */
    pymergetic_rxf_intrinsic_core_layout_t root_lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(band, &root_lay) == 0) {
        uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&root_lay.header, 2u);
        if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV) != 0u) {
            size_t prev_place;
            if (pymergetic_rxf_intrinsic_core_word_place(
                    &root_lay, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV, &prev_place
                )
                == 0) {
                pymergetic_rxf_intrinsic_core_word_write(
                    pymergetic_rxf_intrinsic_core_ptr_add_mut(band, prev_place), 8u, mint
                );
            }
        }
    }
    return 0;
}

int pymergetic_rxf_intrinsic_index_mint_last(
    const uint8_t *band, size_t band_len, uint64_t *out_id
) {
    if (band_len == 0u) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(band, &lay) != 0) {
        return -1;
    }
    uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&lay.header, 2u);
    if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV) == 0u) {
        return -1; /* a pre-chain root: no cursor */
    }
    size_t place;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &lay, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV, &place
        )
        != 0) {
        return -1;
    }
    *out_id = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, place), 8u
    );
    return 0;
}
