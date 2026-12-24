/* pymergetic.rxf.intrinsic.index.lookup — the unit.
 *
 * The header is the ABI (lookup.h); this unit includes it and the
 * package faces it needs: the shared header walk of core.
 *
 * ROUND P1 — THE INDEX PAYS OFF (id-index.md — "The pairs are
 * sorted ... Only there it searches, by halving"): the pairs of a
 * SAVED table ride SORTED BY ID (build sorts them, save lays them
 * in rising id order — ids mint rising), so the in-table scan
 * TRIES A BINARY SEARCH first: a hit is a hit (the probe read the
 * id itself, no false positives), log(n) reads on the hot path.
 * A miss falls back to the linear walk: a LIVE table mid-write
 * may hold pairs out of id order (the lower's pair_append writes
 * in INSERTION order and the save restores the sorted law), and
 * the old door's semantics — every pair readable, an unsorted
 * table still answers its pairs — keep exactly. The bounds checks
 * keep their exact semantics both ways: every pair touched is
 * checked (pair + PAIR_BYTES > table.total_len), a corrupt band
 * refuses as before. The ring walk (index.next through the
 * doubling tables) keeps its old shape with ONE growth: a tail
 * whose next names ITSELF closes the ring (the live writer's
 * round-19 mark — save.c's ring walk reads it the same way; the
 * mint's M1 probe walks live bands and must close on it too).
 *
 * ROUND P2A — THE PER-SECTION TABLES (id-index.md — *The
 * per-section tables*): beside the whole-band ring, one index
 * table object per SECTION border (root, bootstrap, core,
 * stdlib, driver, os, original, state — temp and closing need
 * none: temp's objects are transient, closing owns nothing),
 * each carrying its section's ids, SORTED, and the caps-8 range
 * words (alloc.index.range.low/high — dafc8a9's reserved names,
 * now carried by real objects) naming the id span it serves. The
 * walk's RANGE JUMP: the root table first (the whole-band table
 * stays — compatibility and id-range queries answer there), then
 * a table whose range does NOT hold the id is SKIPPED — the
 * halving probe's bounds come from the range words (a table that
 * declares its span may be trusted when the id sits outside it).
 * A table WITHOUT range words keeps the old semantics exactly:
 * every pair scanned (the old door's law — the fallback for a
 * live table mid-write).
 *
 * ROUND CH — THE MISS FALLS TO THE CHAIN (the owner's law: the
 * chain is the truth, the index is speed, not truth): a probe
 * the ring never answers was NEVER "the id is absent" — it is
 * "the index does not know". The miss now walks the chain
 * (identity.md's linear walk through index.chain — no tables
 * at all) before it refuses: found there, the answer is the
 * chain's (the disagreement is a quirk the caller may name —
 * verify names it, repair heals it); still absent, the honest
 * refusal keeps its old word. The HIT path never changes: a
 * probe the ring answers is answered by the ring, 1:1, at the
 * speed the index exists for (the normal mode's own law — the
 * fallback rides the MISS alone).
 */
#include "pymergetic/rxf/intrinsic/index/lookup.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/index/__init__.h"
#include "pymergetic/rxf/intrinsic/index/chain.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

/* The pair of an id in ONE table's payload: the halving probe
 * first (a sorted table's fast path — a hit is definitive, the
 * probe read the id itself), the linear walk on a miss (a live
 * table mid-write may hold pairs out of id order — the old door's
 * semantics keep). Both ways bounds-check every pair they touch:
 * a pair past the object refuses (-1, the caller's "not in the
 * band or malformed"). Answers 0 on a hit, -1 on a miss or a
 * corrupt pair. */
static int pair_find(
    const uint8_t *band, size_t table_off,
    const pymergetic_rxf_intrinsic_core_layout_t *table, uint64_t count, uint64_t id,
    size_t *out_offset
) {
    /* the halving probe (the sorted-pairs law of id-index.md) */
    size_t lo = 0u;
    size_t hi = (size_t)count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2u;
        size_t pair = table->payload_off + PYMERGETIC_RXF_INTRINSIC_INDEX_PAIR_BYTES * mid;
        if (pair + PYMERGETIC_RXF_INTRINSIC_INDEX_PAIR_BYTES > table->total_len) {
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
        if (pid < id) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    /* the linear sweep: the fallback for a table the halving
     * missed — an unsorted live table still answers its pairs
     * the old way (insertion order, the lower's append) */
    for (uint64_t i = 0u; i < count; ++i) {
        size_t pair = table->payload_off + PYMERGETIC_RXF_INTRINSIC_INDEX_PAIR_BYTES * (size_t)i;
        if (pair + PYMERGETIC_RXF_INTRINSIC_INDEX_PAIR_BYTES > table->total_len) {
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
    return -1; /* the id is not in this table */
}

int pymergetic_rxf_intrinsic_index_lookup(
    const uint8_t *band, size_t band_len, uint64_t id, size_t *out_offset
) {
    /* the root is the first alloc object; the ring runs through
     * index.next until it closes on the root again (id-index.md).
     * ROUND CH — the ring's MISS is never the final word: the
     * exits below fall to the chain (the truth walk) before the
     * door refuses; only the chain's own miss refuses. The
     * malformed refusals keep their old semantics: a corrupt
     * band refuses, the fallback never invents. */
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
            /* ROUND CH — the ULTRA-COMPACT root (Finding 7's mode 3):
             * the band ships without tables; the root carries the
             * world words but no index words at all. The walk falls
             * to the chain (the truth resolver) — the honest reader
             * of the table-less band, the same door the repair
             * uses. A table DEEPER in the ring without the count
             * word is a corrupt table: the hard refusal keeps its
             * old word. */
            if (table_off == first) {
                break;
            }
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
        /* ROUND P2A — THE RANGE JUMP (id-index.md — *The
         * per-section tables*): a table that carries the range
         * words (alloc.index.range.low/high, caps 8 bits 0–1)
         * declares the id span it serves; a probe whose id sits
         * outside the span SKIPS the table — the sortedness law
         * lets the bounds be trusted (a pair the range excludes
         * is not there). A table WITHOUT the range words keeps
         * the old semantics: every pair scanned. The root table
         * (the whole-band ring) carries no range words — it
         * serves every id and is walked first. */
        uint8_t c8 = pymergetic_rxf_intrinsic_core_caps_get(&table.header, 8u);
        if ((c8 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_INDEX_RANGE_LOW) != 0u
            && (c8 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_INDEX_RANGE_HIGH) != 0u) {
            uint64_t low = 0u;
            uint64_t high = 0u;
            int has_low = pymergetic_rxf_intrinsic_core_word_get(
                pymergetic_rxf_intrinsic_core_ptr_add(band, table_off),
                8u,
                PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_INDEX_RANGE_LOW,
                &low
            );
            int has_high = pymergetic_rxf_intrinsic_core_word_get(
                pymergetic_rxf_intrinsic_core_ptr_add(band, table_off),
                8u,
                PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_INDEX_RANGE_HIGH,
                &high
            );
            if (has_low != 0 || has_high != 0) {
                return -1; /* the range words the bits name do not read */
            }
            if (id < low || id > high) {
                /* the range does not hold the id: SKIP the table
                 * (the walk goes to the next in the ring below) */
                goto next_table;
            }
        }

        /* the pairs ride in the payload — SORTED BY ID (id-index.md):
         * the scan is a binary search, the honest cost of the
         * format's own law (round P1 — the index pays off) */
        if (pair_find(band, table_off, &table, count, id, out_offset) == 0) {
            return 0;
        }
    next_table:;
        /* the next table in the ring */
        uint64_t next = 0;
        if (pymergetic_rxf_intrinsic_core_word_get(
                pymergetic_rxf_intrinsic_core_ptr_add(band, table_off),
                2u,
                PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT,
                &next
            )
            != 0) {
            /* the ring ends without a next word: the pre-K1 root's
             * own shape — the chain answers what the lone table
             * never named (round CH's fallback) */
            break;
        }
        if ((size_t)next == first) {
            /* the ring closed: the id is not in any pair. ROUND CH
             * — the miss falls to the chain (the owner's law: the
             * index is speed, not truth; a band without tables, a
             * table that lies, a live root mid-fill — the chain
             * answers, the disagreement is the caller's quirk to
             * name). */
            break;
        }
        if ((size_t)next == table_off) {
            /* ROUND M1 — THE TAIL'S SELF-LOOP closes the ring the
             * same way (lower.c's growth trigger: a live writer
             * closes the ring on the tail itself, the round-19
             * mark; save.c's ring walk reads it as the close, and
             * this walk agrees — a reader that reaches a
             * self-pointing tail has seen every table). The root's
             * own offset is never a tail's (the root lays at 0), so
             * the close-on-root test above stays the saved band's
             * law. The chain takes the miss from here too. */
            break;
        }
        table_off = (size_t)next;
    }
    /* ROUND CH — THE CHAIN FALLBACK (identity.md — *Finding an
     * id*): the ring's miss walks the chain before the refusal.
     * The chain resolves FOR the truth; a hit here is the answer
     * (the index's disagreement is a quirk chain_verify names and
     * the repair heals); the chain's own miss is the honest
     * refusal the door always answered. */
    return pymergetic_rxf_intrinsic_index_chain_lookup(band, band_len, id, out_offset);
}
