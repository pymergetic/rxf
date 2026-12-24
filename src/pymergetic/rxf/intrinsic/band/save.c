/* pymergetic.rxf.intrinsic.band.save — the unit.
 *
 * The header is the ABI (save.h); this unit includes it and the
 * package faces it needs: the shared header walk of core, the
 * build collector of index, the make/write pair that lays a new
 * alloc object, and mint (the fresh id of a table is a root
 * edit, under the gate lock the caller holds).
 *
 * Round K1 — the multi-table save (id-index.md — How the tables
 * grow): the root's table saturates honestly at its own size
 * (512 for the seed's law), and the overflow rides second and
 * further alloc objects: each carries identity.me and the four
 * index words (size/count/prev/next), no tree words, no name —
 * the shape of id-index.md's picture. Every table after the
 * root holds twice as many pairs as the one before it, up to
 * 2^20; the ring closes through index.prev/next (absolute
 * offsets, the root's offset 0 included). New tables are made
 * at the frontier (the writer's only fresh space; the alloc
 * rounds move them into the section of their parent when the
 * placement door owns the layout), and their own pair — their
 * id to their offset — rides their own table's payload, sorted
 * by id with every other pair (the mint is above every walked
 * id, so the pair sorts last of the set).
 */
#include "pymergetic/rxf/intrinsic/band/save.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/index/build.h"
#include "pymergetic/rxf/intrinsic/index/next.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

/* The save's working room: the pairs must sort as one set, so
 * the call holds them while it does. STACK, never static — the
 * reentrant law (two saves in two threads share nothing). The
 * bound is the WORKING ROOM'S OWN LAW, not the band's: the seed
 * carries the selfhost family (round 21, 4258 ids), so the room
 * holds the family's census with headroom; a band past the
 * bound is refused and names itself (save.h), never half-saved.
 * THE HONEST CUT: the cap is the last fixed room — the lawful
 * successor is the FRONTIER WORK (the scratch pairs ride the
 * band's own room between frontier and band_len, the caller
 * names the room, the bound retires with the constant); until
 * that round the cap grows by the tables' own doubling law. */
#define SAVE_MAX_PAIRS 8192u

/* the table cap of the growth law (id-index.md: up to 2^20 pairs) */
#define SAVE_TABLE_CAP 1048576u

/* how many tables the ring may hold (the doubling law needs 12
 * for two million ids; the working room bounds it sooner) */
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

/* The save's working room: the pairs must sort as one set, so
 * the call holds them while it does. STACK, never static — the
 * seats run their tests in parallel threads and a save from two
 * threads at once would share a static (the same law pack.c's
 * streaming window keeps: no cross-call state). The room spans
 * three tiers of the growth law (a 512 root, then 1024, then
 * 2048 — 3584 pairs), which covers every band of this round
 * with room to spare; a band past the bound is refused and
 * names itself (save.h), never half-saved. The law itself
 * (id-index.md) doubles on to 2^20 pairs; a later round streams
 * the sort and lifts the bound. */
typedef struct {
    uint64_t pairs[2 * SAVE_MAX_PAIRS]; /* id/offset, rising id order */
    save_table_t tables[SAVE_MAX_TABLES]; /* the ring, root first */
} save_work_t;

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

/* Walk the ring of existing tables: the root first, then
 * index.next until the ring closes on the root again (offset 0).
 * The root must carry the size/count words; a next that points
 * outside the walk's span [0, frontier), at the root mid-ring,
 * or at a non-table object refuses. Answers the tables in ring
 * order. Returns 0 on success. */
static int save_ring_walk(
    save_work_t *work, const uint8_t *band, size_t band_len, size_t frontier,
    size_t *out_ntables
) {
    work->tables[0].off = 0u;
    work->tables[0].start = 0u;
    work->tables[0].count = 0u;

    pymergetic_rxf_intrinsic_core_layout_t root;
    if (pymergetic_rxf_intrinsic_core_layout_read(band, &root) != 0) {
        return -1;
    }
    uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&root.header, 2u);
    if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE) == 0u
        || (c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT) == 0u) {
        return -1; /* the root carries no table */
    }
    if (save_word_read(
            band, 0u, &root, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE,
            &work->tables[0].size
        )
        != 0) {
        return -1;
    }
    if (work->tables[0].size > SAVE_TABLE_CAP) {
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
        if (n >= SAVE_MAX_TABLES) {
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
        work->tables[n].off = off;
        work->tables[n].start = 0u;
        work->tables[n].count = 0u;
        if (save_word_read(
                band, off, &table, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE,
                &work->tables[n].size
            )
            != 0) {
            return -1;
        }
        if (work->tables[n].size > SAVE_TABLE_CAP) {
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

/* The make spec of one table object: identity.me and the four
 * index words, the pair room as payload (make zeroes it — the
 * payload pointer stays NULL, the room-only law). */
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
    save_spec_word(spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, room);
    save_spec_word(spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, 0u);
    save_spec_word(spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_PREV, 0u);
    save_spec_word(spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT, 0u);
    spec->nwords = w;
}

int pymergetic_rxf_intrinsic_band_save(
    uint8_t *band, size_t band_len, size_t frontier
) {
    /* the working room, STACK-local (parallel saves never share
     * state — the seats run their tests in threads) */
    save_work_t work;
    uint64_t *save_pairs = work.pairs;
    save_table_t *save_tables = work.tables;

    if (frontier > band_len) {
        return -1;
    }
    /* collect the pairs from a walk: every object that carries
     * identity.me, in rising id order (build collects and sorts) */
    pymergetic_rxf_intrinsic_index_built_t built;
    if (pymergetic_rxf_intrinsic_index_build_collect(
            band, frontier, save_pairs, SAVE_MAX_PAIRS, &built
        )
        != 0) {
        return -1;
    }
    if (!built.consistent) {
        return -1; /* ids must be unique and rising */
    }
    size_t npairs = (size_t)built.count;

    /* the tables of the ring as they stand: the root first, the
     * existing tail tables behind it (their own pairs are among
     * the collected pairs — they are objects like the others) */
    size_t ntables = 0u;
    if (save_ring_walk(&work, band, band_len, frontier, &ntables) != 0) {
        return -1;
    }

    /* plan the growth before laying anything (a refused save
     * moves no byte): while the pairs do not fit, the next table
     * is twice the last (id-index.md — the doubling law, no
     * shrink: the room is for the ids that come), capped at
     * 2^20. Each new table's own pair joins the working set, so
     * the plan counts it. The working room bounds the PAIRS the
     * save holds (never the tables' room: a 2048-pair root with
     * one leaf rides a 4096-pair second table — the room it
     * names — while the save holds three pairs). */
    size_t room = 0u;
    for (size_t t = 0u; t < ntables; ++t) {
        room += (size_t)save_tables[t].size;
    }
    size_t planned = ntables;
    size_t planned_bytes = 0u;
    size_t planned_pairs = npairs;
    while (room < planned_pairs) {
        if (planned >= SAVE_MAX_TABLES) {
            return -1; /* the growth law outruns the ring bound */
        }
        uint64_t next_size = save_tables[planned - 1u].size * 2u;
        if (next_size > SAVE_TABLE_CAP) {
            next_size = SAVE_TABLE_CAP;
        }
        if (next_size > SAVE_MAX_PAIRS) {
            return -1; /* a table this round's working room cannot sort */
        }
        pymergetic_rxf_intrinsic_core_make_t spec;
        save_table_spec(&spec, 0u, next_size);
        size_t obj_len = 0u;
        if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
            return -1;
        }
        if (planned_bytes + obj_len > band_len - frontier) {
            return -1; /* the room is short for the tables */
        }
        planned_bytes += obj_len;
        save_tables[planned].off = 0u; /* laid below */
        save_tables[planned].size = next_size;
        save_tables[planned].start = 0u;
        save_tables[planned].count = 0u;
        ++planned;
        room += (size_t)next_size;
        if (planned_pairs >= SAVE_MAX_PAIRS) {
            return -1; /* the own pair would pass the working room */
        }
        ++planned_pairs; /* the new table's own pair joins the set */
    }

    /* lay the planned tables at the frontier: mint the id, make
     * the object in place (make zeroes the pair room), band.write
     * law — the frontier moves under it. The minted id must sit
     * above every walked id (the mint's own law — a band whose
     * mint lies refuses, never writes a pair out of order). */
    for (size_t t = ntables; t < planned; ++t) {
        uint64_t id = 0u;
        if (pymergetic_rxf_intrinsic_index_mint(band, band_len, &id) != 0) {
            return -1;
        }
        if (npairs != 0u && id <= save_pairs[2u * (npairs - 1u)]) {
            return -1; /* the mint is below an existing id: the band lies */
        }
        pymergetic_rxf_intrinsic_core_make_t spec;
        save_table_spec(&spec, id, save_tables[t].size);
        size_t obj_len = 0u;
        if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
            return -1;
        }
        uint8_t *dst = pymergetic_rxf_intrinsic_core_ptr_add_mut(band, frontier);
        if (pymergetic_rxf_intrinsic_core_make_write(&spec, dst, obj_len) != 0) {
            return -1;
        }
        save_tables[t].off = frontier;
        if (npairs >= SAVE_MAX_PAIRS) {
            return -1;
        }
        save_pairs[2u * npairs] = id;
        save_pairs[2u * npairs + 1u] = (uint64_t)frontier;
        ++npairs;
        frontier += obj_len;
    }
    ntables = planned;

    /* hand the sorted pairs out: the root saturates honestly at
     * its own size, the tail tables take the rest in order */
    size_t at = 0u;
    for (size_t t = 0u; t < ntables; ++t) {
        save_tables[t].start = at;
        uint64_t take = npairs - at;
        if (take > save_tables[t].size) {
            take = save_tables[t].size;
        }
        save_tables[t].count = take;
        at += (size_t)take;
    }
    if (at != npairs) {
        return -1; /* the plan above must have made the room */
    }
    /* a tail table that gets no pair keeps count 0: the ring
     * stays (index.drop unhooks it — a later round's wiring) */

    /* write the tables: the pairs into the payloads, the count
     * words at their places */
    for (size_t t = 0u; t < ntables; ++t) {
        pymergetic_rxf_intrinsic_core_layout_t table;
        if (pymergetic_rxf_intrinsic_core_layout_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, save_tables[t].off), &table
            )
            != 0) {
            return -1;
        }
        for (uint64_t i = 0u; i < save_tables[t].count; ++i) {
            size_t pair = table.payload_off + 16u * (size_t)i;
            if (pair + 16u > table.total_len) {
                return -1; /* the payload is smaller than the table says */
            }
            const uint64_t *src = save_pairs + 2u * (save_tables[t].start + (size_t)i);
            pymergetic_rxf_intrinsic_core_word_write(
                pymergetic_rxf_intrinsic_core_ptr_add_mut(
                    band, save_tables[t].off + pair
                ),
                8u, src[0]
            );
            pymergetic_rxf_intrinsic_core_word_write(
                pymergetic_rxf_intrinsic_core_ptr_add_mut(
                    band, save_tables[t].off + pair + 8u
                ),
                8u, src[1]
            );
        }
        if (save_word_write(
                band, save_tables[t].off, &table, 2u,
                PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, save_tables[t].count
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
                pymergetic_rxf_intrinsic_core_ptr_add(band, save_tables[t].off), &table
            )
            != 0) {
            return -1;
        }
        size_t prev_off = (t == 0u) ? save_tables[ntables - 1u].off : save_tables[t - 1u].off;
        size_t next_off = (t + 1u == ntables) ? 0u : save_tables[t + 1u].off;
        uint8_t tc2 = pymergetic_rxf_intrinsic_core_caps_get(&table.header, 2u);
        if ((tc2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_PREV) != 0u) {
            if (save_word_write(
                    band, save_tables[t].off, &table, 2u,
                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_PREV, (uint64_t)prev_off
                )
                != 0) {
                return -1;
            }
        }
        if ((tc2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT) != 0u) {
            if (save_word_write(
                    band, save_tables[t].off, &table, 2u,
                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT, (uint64_t)next_off
                )
                != 0) {
                return -1;
            }
        }
    }

    /* world.size = the frontier: what a restart's open reads
     * (new tables moved it) */
    pymergetic_rxf_intrinsic_core_layout_t root;
    if (pymergetic_rxf_intrinsic_core_layout_read(band, &root) != 0) {
        return -1;
    }
    uint8_t c6 = pymergetic_rxf_intrinsic_core_caps_get(&root.header, 6u);
    if ((c6 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE) != 0u) {
        if (save_word_write(
                band, 0u, &root, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE,
                (uint64_t)frontier
            )
            != 0) {
            return -1;
        }
    }
    return 0;
}
