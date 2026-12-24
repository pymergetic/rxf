/* pymergetic.rxf.intrinsic.band.save — the unit.
 *
 * The header is the ABI (save.h); this unit includes it and the
 * package faces it needs: the shared header walk of core, the
 * walk of the band package, the build collector of index (the
 * pairs ride the band's own room now — the collector is handed
 * a scratch span inside the band, the same door, the same
 * law), the make/write pair that lays a new alloc object, and
 * mint (the fresh id of a table is a root edit, under the gate
 * lock the caller holds).
 *
 * Round K1 — the multi-table save (id-index.md — How the tables
 * grow): the root's table saturates honestly at its own size
 * (512 for the seed's law), and the overflow rides second and
 * further alloc objects: each carries identity.me, the circle
 * words (round CH — identity.prev/next, the id circle of
 * identity.md, threaded with the root) and the four index words
 * (size/count/prev/next), no tree words, no name — the shape of
 * id-index.md's picture. Every table after the root holds twice
 * as many pairs as the one before it, up to 2^20; the ring closes
 * through index.prev/next (absolute offsets, the root's offset 0
 * included). New tables are made at the frontier (the writer's
 * only fresh space; the alloc rounds move them into the section
 * of their parent when the placement door owns the layout), and
 * their own pair — their id to its offset — rides their own
 * table's payload, sorted by id with every other pair (the mint
 * is above every walked id, so the pair sorts last of the set).
 *
 * ROUND M2 — THE FRONTIER WORKROOM: the working set rides the
 * BAND'S OWN ROOM, not the call stack. The old shape held the
 * pairs in a fixed stack array (SAVE_MAX_PAIRS 8192 — the cap
 * the HONEST CUT paragraph named as this round's predecessor);
 * a band past it was refused no matter how much room the band
 * itself had. The constant is retired: the room is whatever
 * the band carries. Two rooms, one law:
 *
 *   - THE ROOT'S OWN TABLE, when the census fits it and no
 *     table grows: the root's payload is the widest free room
 *     a saved band owns (its count-gated tail is dead bytes
 *     under every reader), the pairs land there anyway — the
 *     scratch IS the answer, the fill writes nothing but the
 *     count word. This is the seed's shape (world.size equal
 *     to the band's length, a census of 4258 under the 8192
 *     root, zero frontier room) and every small band's.
 *
 *   - THE FRONTIER ROOM (frontier..band_len), when the ring
 *     grows or the census outruns the root's table: the caller's
 *     free room carries the NEW TABLES at its head (the writer's
 *     own placement law — world.size ends where the tables end,
 *     the seats' pin) and the SCRATCH behind them — two disjoint
 *     spans, no reverse trick, no overwrite: the collect sorts
 *     behind the tables, the fill reads the scratch and writes
 *     the tables' payloads before it, and the frontier's own
 *     move gives the room back (the saved band ends where the
 *     tables end — the scratch bytes behind them are free room
 *     again).
 *
 * THE MOVE ORDER (the honest part — the scratch and the tables
 * cannot both ride the same bytes; the room check answers
 * before any byte moves):
 *
 *   1. COUNT — a pure walk, no writes: the census names the
 *      need before the save owns a byte.
 *   2. THE RING AND THE GROWTH PLAN — read-only: the existing
 *      tables walk, the new ones measure (make's own measure).
 *   3. THE ROOM CHECK — arithmetic: the scratch (the whole
 *      set, the new tables' own pairs included) plus the new
 *      tables' bytes against the room they ride; short: the
 *      save refuses whole.
 *   4. THE COLLECT — the one build collector, handed the
 *      scratch span: it walks, fills and sorts the pairs
 *      THERE, and proves them unique and rising (its own
 *      consistent door).
 *   5. THE LAY — the new tables write at the frontier (the
 *      room's head), the fill copies the sorted pairs into the
 *      tables' payloads from the scratch behind them, the ring
 *      closes, world.size moves to the tables' end. The count
 *      words and the world move LAST: a refusal before the fill
 *      leaves the frozen content untouched (the scratch rode
 *      free room the saved band never names).
 *
 * THE SORT: the collector's own insertion sort — the pairs come
 * from a walk in offset order, and ids are made in rising order,
 * so the array is nearly sorted; the measured cost over the
 * seed's census (4258 pairs, round 21) is 486,666 pair moves —
 * a fraction of the naive n^2/4 (~4.5M), insertion stays the
 * honest cost, no merge, no extra room (the doubling tables
 * carry the growth; a past-2^20 census refuses by the table
 * cap, as before).
 */
#include "pymergetic/rxf/intrinsic/band/save.h"

#include "pymergetic/rxf/intrinsic/band/walk.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/index/build.h"
#include "pymergetic/rxf/intrinsic/index/next.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

/* the table cap of the growth law (id-index.md: up to 2^20 pairs) */
#define SAVE_TABLE_CAP 1048576u

/* how many tables the ring may hold (the doubling law needs 12
 * for two million ids; the room check bounds it sooner) */
#define SAVE_MAX_TABLES 12u

/* One table of the ring as the save fills it: where it stands,
 * the room it names, where its span of the sorted pairs starts,
 * how many pairs it holds. */
typedef struct {
    size_t off;     /* the table's band offset */
    uint64_t size;  /* index.size: the room, pairs */
    size_t start;   /* the first pair of its span in the work pairs */
    uint64_t count; /* how many pairs the save gave it */
} save_table_t;

/* Read a word of an object at its derived place. Returns 0 on
 * success. */
static int save_word_read(
    const uint8_t *band, size_t obj_off,
    const pymergetic_rxf_intrinsic_core_layout_t *lay,
    unsigned caps_k, uint8_t bit, uint64_t *out
) {
    size_t place;
    if (pymergetic_rxf_intrinsic_core_word_place(lay, caps_k, bit, &place) != 0) {
        return -1;
    }
    *out = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, obj_off + place), 8u
    );
    return 0;
}

/* Write a word of an object at its derived place. Returns 0 on
 * success. */
static int save_word_write(
    uint8_t *band, size_t obj_off,
    const pymergetic_rxf_intrinsic_core_layout_t *lay,
    unsigned caps_k, uint8_t bit, uint64_t value
) {
    size_t place;
    if (pymergetic_rxf_intrinsic_core_word_place(lay, caps_k, bit, &place) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_word_write(
        pymergetic_rxf_intrinsic_core_ptr_add_mut(band, obj_off + place), 8u, value
    );
    return 0;
}

/* The census count: a PURE walk, no writes — the save counts the
 * pairs it will need before it owns a byte of the band (the
 * room check's own law). Returns 0 on success; -1 on a
 * malformed object. */
static int save_count(
    const uint8_t *band, size_t frontier, size_t *out_n
) {
    pymergetic_rxf_intrinsic_band_walk_t cursor = {0u, frontier};
    pymergetic_rxf_intrinsic_band_step_t step;
    size_t n = 0u;
    int rc;
    while ((rc = pymergetic_rxf_intrinsic_band_walk(band, frontier, &cursor, &step)) == 1) {
        if (step.has_id != 0) {
            ++n;
        }
    }
    if (rc < 0) {
        return -1; /* a malformed object: refused */
    }
    *out_n = n;
    return 0;
}

/* Walk the ring of existing tables: the root first, then
 * index.next until the ring closes on the root again (offset 0).
 * The root must carry the size/count words; a next that points
 * outside the walk's span [0, frontier), at the root mid-ring,
 * or at a non-table object refuses. Answers the tables in ring
 * order. Returns 0 on success. */
static int save_ring_walk(
    save_table_t *tables, size_t max_tables, const uint8_t *band, size_t band_len,
    size_t frontier, size_t *out_ntables
) {
    tables[0].off = 0u;
    tables[0].start = 0u;
    tables[0].count = 0u;

    pymergetic_rxf_intrinsic_core_layout_t root;
    if (pymergetic_rxf_intrinsic_core_layout_read(band, &root) != 0) {
        return -1;
    }
    uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&root.header, 2u);
    if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE) == 0u
        || (c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT) == 0u) {
        return -1; /* the root carries no table */
    }
    if (max_tables == 0u) {
        return -1;
    }
    if (save_word_read(
            band, 0u, &root, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE,
            &tables[0].size
        )
        != 0) {
        return -1;
    }
    if (tables[0].size > SAVE_TABLE_CAP) {
        return -1; /* a root past the law's cap: refused */
    }
    if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT) == 0u) {
        *out_ntables = 1u; /* a forward-only root: the ring is the root alone */
        return 0;
    }
    uint64_t next = 0u;
    if (save_word_read(
            band, 0u, &root, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT, &next
        )
        != 0) {
        return -1;
    }
    size_t n = 1u;
    while (next != 0u) { /* 0 is the root's own offset: the ring closes */
        if (n >= max_tables) {
            return -1; /* the ring does not close inside the bound */
        }
        size_t off = (size_t)next;
        if (off >= band_len || off >= frontier) {
            return -1; /* the ring names space the walk never read */
        }
        pymergetic_rxf_intrinsic_core_layout_t table;
        if (pymergetic_rxf_intrinsic_core_layout_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, off), &table
            )
            != 0) {
            return -1;
        }
        uint8_t tc2 = pymergetic_rxf_intrinsic_core_caps_get(&table.header, 2u);
        if ((tc2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE) == 0u
            || (tc2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT) == 0u) {
            return -1; /* not an alloc object */
        }
        tables[n].off = off;
        tables[n].start = 0u;
        tables[n].count = 0u;
        if (save_word_read(
                band, off, &table, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE,
                &tables[n].size
            )
            != 0) {
            return -1;
        }
        if (tables[n].size > SAVE_TABLE_CAP) {
            return -1;
        }
        ++n;
        if ((tc2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT) == 0u) {
            return -1; /* a tail table without a next word cannot close */
        }
        if (save_word_read(
                band, off, &table, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT, &next
            )
            != 0) {
            return -1;
        }
        if (next == (uint64_t)off) {
            /* ROUND 19 — THE TAIL'S SELF-LOOP: the writer's table
             * growth closes the ring on the tail itself (the
             * growth trigger's mark); the walk reads it as the
             * ring's close, the round-18 zero-next shape's equal.
             * The tail's own offset is never the root's (the root
             * lays at 0), so the loop's own zero-test stays true. */
            next = 0u;
        }
    }
    *out_ntables = n;
    return 0;
}

/* One word of the make spec, without a compound literal (the
 * C++ seats compile this unit too — ISO C++ forbids them). */
static void save_spec_word(
    pymergetic_rxf_intrinsic_core_make_t *spec, unsigned *w,
    unsigned caps_k, uint8_t bit, uint64_t value
) {
    spec->words[*w].caps_k = caps_k;
    spec->words[*w].bit = bit;
    spec->words[*w].value = value;
    ++*w;
}

/* The make spec of one table object: identity.me, the circle
 * words (round CH — identity.prev/next, threaded by the caller:
 * the mint's cursor and the root's close), and the four index
 * words, the pair room as payload (make zeroes it — the payload
 * pointer stays NULL, the room-only law). The spec's measure is
 * the caller's too: the words live in the spec, the values in
 * the lay — one shape, two places, never a second spelling. */
static void save_table_spec(
    pymergetic_rxf_intrinsic_core_make_t *spec, uint64_t id, uint64_t room
) {
    for (size_t i = 0u; i < sizeof(*spec); ++i) {
        ((uint8_t *)spec)[i] = 0u;
    }
    spec->len.payload_long = 1;
    spec->len.payload_bytes = (size_t)room * 16u;
    unsigned w = 0u;
    save_spec_word(spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, id);
    save_spec_word(spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV, 0u);
    save_spec_word(spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT, 0u);
    save_spec_word(spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, room);
    save_spec_word(spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, 0u);
    save_spec_word(spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_PREV, 0u);
    save_spec_word(spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT, 0u);
    spec->nwords = w;
}

int pymergetic_rxf_intrinsic_band_save(
    uint8_t *band, size_t band_len, size_t frontier
) {
    if (frontier > band_len) {
        return -1;
    }

    /* the root's layout: its table room names the no-growth
     * scratch (the payload's place and width come from the
     * walk) */
    pymergetic_rxf_intrinsic_core_layout_t root;
    if (pymergetic_rxf_intrinsic_core_layout_read(band, &root) != 0) {
        return -1;
    }
    uint8_t rc2 = pymergetic_rxf_intrinsic_core_caps_get(&root.header, 2u);
    if ((rc2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE) == 0u
        || (rc2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT) == 0u) {
        return -1; /* the root carries no table */
    }
    uint64_t root_size = 0u;
    if (save_word_read(
            band, 0u, &root, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, &root_size
        )
        != 0) {
        return -1;
    }
    if (root_size > SAVE_TABLE_CAP) {
        return -1;
    }
    /* the root payload's OWN pair room (the size word's claim may
     * lie wider than the payload — a hand-built band's shape the
     * old door accepted; the save bounds its scratch by the
     * payload's bytes, the room that is really there, and the
     * fill bounds-checks every pair it writes as before) */
    if (root.payload_off >= root.total_len) {
        return -1;
    }
    size_t root_payload_pairs = (root.total_len - root.payload_off) / 16u;

    /* step 1 — the census count: a pure walk, no writes */
    size_t npairs = 0u;
    if (save_count(band, frontier, &npairs) != 0) {
        return -1;
    }

    /* step 2 — the tables of the ring as they stand (read-only),
     * then the growth plan: while the pairs do not fit, the next
     * table is twice the last (id-index.md — the doubling law,
     * no shrink: the room is for the ids that come), capped at
     * 2^20. Each new table's own pair joins the working set, so
     * the plan counts it. The plan never writes: it measures the
     * objects (make's own measure) and refuses when the room is
     * short. */
    save_table_t tables[SAVE_MAX_TABLES];
    size_t ntables = 0u;
    if (save_ring_walk(tables, SAVE_MAX_TABLES, band, band_len, frontier, &ntables) != 0) {
        return -1;
    }
    size_t room_front = band_len - frontier; /* the caller's free room */
    size_t room = 0u;
    for (size_t t = 0u; t < ntables; ++t) {
        room += (size_t)tables[t].size;
    }
    size_t planned = ntables;
    size_t planned_bytes = 0u;
    size_t planned_pairs = npairs;
    while (room < planned_pairs) {
        if (planned >= SAVE_MAX_TABLES) {
            return -1; /* the growth law outruns the ring bound */
        }
        uint64_t next_size = tables[planned - 1u].size * 2u;
        if (next_size > SAVE_TABLE_CAP) {
            next_size = SAVE_TABLE_CAP;
        }
        pymergetic_rxf_intrinsic_core_make_t spec;
        save_table_spec(&spec, 0u, next_size);
        size_t obj_len = 0u;
        if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
            return -1;
        }
        if (planned_bytes + obj_len > room_front) {
            return -1; /* the room is short for the tables */
        }
        planned_bytes += obj_len;
        tables[planned].off = 0u; /* laid below */
        tables[planned].size = next_size;
        tables[planned].start = 0u;
        tables[planned].count = 0u;
        ++planned;
        room += (size_t)next_size;
        ++planned_pairs; /* the new table's own pair joins the set */
    }

    /* step 3 — THE ROOM CHECK (M2's own law): the scratch is the
     * whole working set, the new tables' own pairs included.
     * Two rooms: the ROOT'S OWN TABLE when the census fits it
     * and nothing grows (the scratch IS the answer — the fill
     * writes the payload only through the collector's sort, the
     * count word at the end; zero extra room), else the
     * FRONTIER ROOM — the scratch at its HEAD, the new tables
     * at its TAIL, disjoint spans. Short room refuses whole:
     * the frozen content is never half-saved. */
    int scratch_in_root = (planned == ntables && planned_pairs <= root_payload_pairs);
    uint64_t *pairs = 0;         /* the scratch span (the collector's room) */
    size_t pairs_room = 0u;      /* how many pairs it holds */
    size_t tables_at = frontier; /* where the new tables lay (the saved frontier) */
    if (scratch_in_root != 0) {
        /* the root's payload is the scratch: the pairs land there
         * anyway, the collector sorts them in place — the fill of
         * the root writes only the count word (the tail past the
         * count keeps its bytes, as every save before). */
        pairs = (uint64_t *)(void *)pymergetic_rxf_intrinsic_core_ptr_add_mut(
            band, root.payload_off
        );
        pairs_room = root_payload_pairs;
    } else {
        /* the frontier room carries the new tables at its head
         * (the writer's placement law — world.size ends where
         * the tables end) and the scratch BEHIND them: tables +
         * scratch must fit the whole room or the save refuses
         * (the brief's own formula: the tables' bytes plus
         * npairs*16 of scratch against band_len - frontier). */
        if (planned_bytes + planned_pairs * 16u > room_front) {
            return -1; /* the room is short: refused whole */
        }
        pairs = (uint64_t *)(void *)pymergetic_rxf_intrinsic_core_ptr_add_mut(
            band, frontier + planned_bytes
        );
        pairs_room = planned_pairs;
    }

    /* step 4 — the collect: the ONE build collector, handed the
     * scratch span inside the band. It walks, fills the pairs
     * THERE, sorts them (its own insertion sort) and proves them
     * unique and rising (its consistent door). The belt behind
     * the room check: a census that outran the plan refuses. */
    pymergetic_rxf_intrinsic_index_built_t built;
    if (pymergetic_rxf_intrinsic_index_build_collect(
            band, frontier, pairs, pairs_room, &built
        )
        != 0) {
        return -1;
    }
    if (!built.consistent) {
        return -1; /* ids must be unique and rising */
    }
    npairs = (size_t)built.count;

    /* step 5 — the lay: the planned tables at the frontier (the
     * room's head). The mint's id sits above every walked id (the
     * mint's own law — a band whose mint lies refuses, never
     * writes a pair out of order). ROUND CH — the circle threads
     * the tables too (identity.md — *The circle*: "prev and next
     * close a circle through the objects, in the order they were
     * made"): the mint's cursor (the root's identity.prev — the
     * mint moved it with its answer) names the newest minted
     * object, the table's prev takes it, and the root's own
     * identity.prev/next (when the root carries the words) close
     * the circle over the batch — the root's prev names the NEWEST
     * (the cursor the mint left), the root's next keeps naming
     * the OLDEST member. A root without the identity words (the
     * pre-circle shape) lays the tables the old way: the words
     * stay 0, the honest, never-silent downgrade. The lay writes
     * the objects at tables_at and forward; the scratch behind
     * them stays untouched (disjoint spans — the move order's
     * own point). */
    {
        /* the circle's cursor BEFORE the first table's mint: the
         * mint below moves it per answer, so the spec's prev for
         * table t is the cursor as it stands after t-1 mints —
         * held here, threaded below */
        uint64_t circle_cursor = 0u;
        int root_carries_circle = 0;
        size_t root_prev_place = 0u;
        size_t root_next_place = 0u;
        pymergetic_rxf_intrinsic_core_layout_t root_circle;
        if (pymergetic_rxf_intrinsic_core_layout_read(band, &root_circle) == 0) {
            uint8_t cc2 = pymergetic_rxf_intrinsic_core_caps_get(&root_circle.header, 2u);
            if ((cc2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV) != 0u
                && (cc2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT) != 0u
                && pymergetic_rxf_intrinsic_core_word_place(
                       &root_circle, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV,
                       &root_prev_place
                   )
                       == 0
                && pymergetic_rxf_intrinsic_core_word_place(
                       &root_circle, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT,
                       &root_next_place
                   )
                       == 0) {
                root_carries_circle = 1;
                circle_cursor = pymergetic_rxf_intrinsic_core_word_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, root_prev_place), 8u
                );
            }
        }
        for (size_t t = ntables; t < planned; ++t) {
            uint64_t id = 0u;
            if (pymergetic_rxf_intrinsic_index_mint(band, band_len, &id) != 0) {
                return -1;
            }
            if (npairs != 0u && id <= pairs[2u * (npairs - 1u)]) {
                return -1; /* the mint is below an existing id: the band lies */
            }
            pymergetic_rxf_intrinsic_core_make_t spec;
            save_table_spec(&spec, id, tables[t].size);
            /* the circle words: the table's prev is the cursor
             * (the newest minted before it — the root when the
             * band minted nothing yet), its next closes on the
             * root (identity.md: "the newest object's next is
             * the root") */
            if (root_carries_circle != 0) {
                for (unsigned iw = 0u; iw < spec.nwords; ++iw) {
                    if (spec.words[iw].caps_k == 2u
                        && spec.words[iw].bit
                               == PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV) {
                        spec.words[iw].value = circle_cursor;
                    }
                    if (spec.words[iw].caps_k == 2u
                        && spec.words[iw].bit
                               == PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT) {
                        spec.words[iw].value = 0u; /* the root closes the circle */
                    }
                }
                circle_cursor = id; /* the mint's own cursor walk, held here */
            }
            size_t obj_len = 0u;
            if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
                return -1;
            }
            uint8_t *dst = pymergetic_rxf_intrinsic_core_ptr_add_mut(band, tables_at);
            if (tables_at + obj_len > band_len) {
                return -1; /* the belt: the plan's room check owns the law */
            }
            if (pymergetic_rxf_intrinsic_core_make_write(&spec, dst, obj_len) != 0) {
                return -1;
            }
            tables[t].off = tables_at;
            pairs[2u * npairs] = id;
            pairs[2u * npairs + 1u] = (uint64_t)tables_at;
            ++npairs;
            tables_at += obj_len;
        }
        /* the root's own words close the circle over the batch:
         * the cursor the mint left names the NEWEST member (the
         * last table's id); the root's next — the OLDEST member —
         * opens the circle at the FIRST minted member when the
         * band's only member was the root itself (the cursor sat
         * at 0). When the band already held members, the root's
         * next keeps its word: the oldest member never changed. */
        if (root_carries_circle != 0 && planned > ntables) {
            pymergetic_rxf_intrinsic_core_word_write(
                pymergetic_rxf_intrinsic_core_ptr_add_mut(band, root_prev_place), 8u,
                circle_cursor
            );
            uint64_t root_next = pymergetic_rxf_intrinsic_core_word_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, root_next_place), 8u
            );
            if (root_next == 0u) {
                /* the root was the band's only member: the first
                 * table of the batch is the OLDEST member now */
                pymergetic_rxf_intrinsic_core_word_write(
                    pymergetic_rxf_intrinsic_core_ptr_add_mut(band, root_next_place), 8u,
                    pairs[2u * (npairs - (planned - ntables))]
                );
            }
        }
    }
    ntables = planned;

    /* hand the sorted pairs out: the root saturates honestly at
     * its own size, the tail tables take the rest in order */
    size_t at = 0u;
    for (size_t t = 0u; t < ntables; ++t) {
        tables[t].start = at;
        uint64_t take = npairs - at;
        if (take > tables[t].size) {
            take = tables[t].size;
        }
        tables[t].count = take;
        at += (size_t)take;
    }
    if (at != npairs) {
        return -1; /* the plan above must have made the room */
    }
    /* a tail table that gets no pair keeps count 0: the ring
     * stays (index.drop unhooks it — a later round's wiring) */

    /* write the tables: the pairs into the payloads, the count
     * words at their places. THE ROOT'S PAYLOAD IS THE SCRATCH
     * in the no-growth case — its span already stands sorted in
     * place (the collector's own home), so its fill writes only
     * the count word; every other table's payload is fresh room
     * the fill copies into from the scratch. */
    for (size_t t = 0u; t < ntables; ++t) {
        if (tables[t].off == 0u && scratch_in_root != 0) {
            /* the root's answer is the scratch itself: the pairs
             * stand where they land, only the count moves */
        } else {
            pymergetic_rxf_intrinsic_core_layout_t table;
            if (pymergetic_rxf_intrinsic_core_layout_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, tables[t].off), &table
                )
                != 0) {
                return -1;
            }
            for (uint64_t i = 0u; i < tables[t].count; ++i) {
                size_t pair = table.payload_off + 16u * (size_t)i;
                if (pair + 16u > table.total_len) {
                    return -1; /* the payload is smaller than the table says */
                }
                const uint64_t *src = pairs + 2u * (tables[t].start + (size_t)i);
                pymergetic_rxf_intrinsic_core_word_write(
                    pymergetic_rxf_intrinsic_core_ptr_add_mut(
                        band, tables[t].off + pair
                    ),
                    8u, src[0]
                );
                pymergetic_rxf_intrinsic_core_word_write(
                    pymergetic_rxf_intrinsic_core_ptr_add_mut(
                        band, tables[t].off + pair + 8u
                    ),
                    8u, src[1]
                );
            }
        }
        pymergetic_rxf_intrinsic_core_layout_t table_count;
        if (pymergetic_rxf_intrinsic_core_layout_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, tables[t].off), &table_count
            )
            != 0) {
            return -1;
        }
        if (save_word_write(
                band, tables[t].off, &table_count, 2u,
                PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, tables[t].count
            )
            != 0) {
            return -1;
        }
    }

    /* the ring: prev/next close the tables into a circle of
     * absolute offsets, the root first, the last back to the
     * root (id-index.md — "with the root alone, both point to
     * the root itself"). A table without the word (a
     * forward-only shape, as band_writer's root) keeps it. */
    for (size_t t = 0u; t < ntables; ++t) {
        pymergetic_rxf_intrinsic_core_layout_t table;
        if (pymergetic_rxf_intrinsic_core_layout_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, tables[t].off), &table
            )
            != 0) {
            return -1;
        }
        size_t prev_off = (t == 0u) ? tables[ntables - 1u].off : tables[t - 1u].off;
        size_t next_off = (t + 1u == ntables) ? 0u : tables[t + 1u].off;
        uint8_t tc2 = pymergetic_rxf_intrinsic_core_caps_get(&table.header, 2u);
        if ((tc2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_PREV) != 0u) {
            if (save_word_write(
                    band, tables[t].off, &table, 2u,
                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_PREV, (uint64_t)prev_off
                )
                != 0) {
                return -1;
            }
        }
        if ((tc2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT) != 0u) {
            if (save_word_write(
                    band, tables[t].off, &table, 2u,
                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT, (uint64_t)next_off
                )
                != 0) {
                return -1;
            }
        }
    }

    /* world.size = the saved frontier: what a restart's open
     * reads (new tables moved it; the scratch room behind the
     * tables is given back — the saved band ends where the
     * tables end, the scratch bytes are free room again) */
    pymergetic_rxf_intrinsic_core_layout_t root_again;
    if (pymergetic_rxf_intrinsic_core_layout_read(band, &root_again) != 0) {
        return -1;
    }
    uint8_t c6 = pymergetic_rxf_intrinsic_core_caps_get(&root_again.header, 6u);
    if ((c6 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE) != 0u) {
        if (save_word_write(
                band, 0u, &root_again, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE,
                (uint64_t)tables_at
            )
            != 0) {
            return -1;
        }
    }
    return 0;
}
