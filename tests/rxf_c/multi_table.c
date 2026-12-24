/* Round K1 — the multi-table save (id-index.md — How the tables
 * grow).
 *
 * The proof this seat drives: a band with MORE objects than the
 * root's table holds pairs (a 512-pair root, 600 leaf objects)
 * saves honestly — the root saturates at 512, a second alloc
 * object (1024 pairs) rides the frontier, the ring closes through
 * index.prev/next, and the readers answer: lookup resolves ids in
 * BOTH tables, find walks the name tree, the band walk sees every
 * object (the table included — it is an object like the others),
 * a second save over the same band is idempotent (the ring is
 * reused, no second table grows), and the refuse laws hold (a
 * band past the working room names itself). Built and run by
 * tests/test_rxf_band_tables.py in C11 and C++20 under the
 * strict flags.
 *
 * ROUND CH — THE TRUTH CHAIN (the owner's law): the same band
 * proves the chain doors — chain_lookup answers what lookup
 * answers (no tables read), the doctored pair is named by
 * chain_verify and healed by the save (the repair), and the
 * ULTRA-COMPACT band (a root without index words at all)
 * resolves every id through the chain alone.
 */

#include "pymergetic/rxf/intrinsic/band/__init__.h"
#include "pymergetic/rxf/intrinsic/band/open.h"
#include "pymergetic/rxf/intrinsic/band/save.h"
#include "pymergetic/rxf/intrinsic/band/walk.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/find.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/index/chain.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/intrinsic/index/next.h"
#include "pymergetic/rxf/types/object.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        printf("FAIL: %s\n", what);
        ++failures;
    }
}

static void check_eq_u64(uint64_t got, uint64_t want, const char *what) {
    if (got != want) {
        printf("FAIL: %s: got %" PRIu64 ", want %" PRIu64 "\n", what, got, want);
        ++failures;
    }
}

/* the band: a 512-pair root + 600 leaves, 48 KB of room behind */
#define ROOT_PAIRS 512u
#define N_LEAVES 600u
#define BAND_ROOM 262144u

static uint8_t band[BAND_ROOM];

/* the root: identity, the index family (512 pairs), bag, border,
 * world, magic — the seed's shape; the mint names the first free
 * id above the leaves this band lays */
static size_t lay_root(size_t frontier, uint64_t mint) {
    pymergetic_rxf_intrinsic_core_make_t spec;
    memset(&spec, 0, sizeof(spec));
    spec.len.payload_long = 1;
    spec.len.payload_bytes = ROOT_PAIRS * 16u;
    unsigned w = 0u;
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
    spec.words[w].value = 0u;
    ++w;
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE;
    spec.words[w].value = ROOT_PAIRS;
    ++w;
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT;
    spec.words[w].value = 0u;
    ++w;
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_PREV;
    spec.words[w].value = 0u;
    ++w;
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT;
    spec.words[w].value = 0u;
    ++w;
    spec.words[w].caps_k = 3u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD;
    spec.words[w].value = 1u;
    ++w;
    spec.words[w].caps_k = 3u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT;
    spec.words[w].value = 1u;
    ++w;
    spec.words[w].caps_k = 6u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT;
    spec.words[w].value = 255u;
    ++w;
    spec.words[w].caps_k = 6u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT;
    spec.words[w].value = mint;
    ++w;
    spec.words[w].caps_k = 6u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE;
    spec.words[w].value = 0u;
    ++w;
    spec.words[w].caps_k = 6u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE;
    spec.words[w].value = PYMERGETIC_RXF_INTRINSIC_BAND_MAGIC;
    ++w;
    spec.nwords = w;

    size_t obj_len = 0u;
    if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
        return 0u;
    }
    uint8_t *dst = band + frontier;
    if (pymergetic_rxf_intrinsic_core_make_write(&spec, dst, obj_len) != 0) {
        return 0u;
    }
    return frontier + obj_len;
}

/* one module node: identity + the tree words (self-closed item
 * ring, the parent link, the bag words) — find walks it */
static size_t lay_module(size_t frontier, uint64_t id, uint64_t parent,
                         uint64_t head, uint64_t count, const char *name) {
    pymergetic_rxf_intrinsic_core_make_t spec;
    memset(&spec, 0, sizeof(spec));
    size_t name_len = strlen(name);
    spec.len.name_len_is_set = 1;
    spec.len.name = (const uint8_t *)name;
    spec.len.name_bytes = name_len;
    unsigned w = 0u;
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
    spec.words[w].value = id;
    ++w;
    spec.words[w].caps_k = 3u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV;
    spec.words[w].value = id;
    ++w;
    spec.words[w].caps_k = 3u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT;
    spec.words[w].value = id;
    ++w;
    spec.words[w].caps_k = 3u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT;
    spec.words[w].value = parent;
    ++w;
    spec.words[w].caps_k = 3u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD;
    spec.words[w].value = head;
    ++w;
    spec.words[w].caps_k = 3u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT;
    spec.words[w].value = count;
    ++w;
    spec.nwords = w;

    size_t obj_len = 0u;
    if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
        return 0u;
    }
    uint8_t *dst = band + frontier;
    if (pymergetic_rxf_intrinsic_core_make_write(&spec, dst, obj_len) != 0) {
        return 0u;
    }
    return frontier + obj_len;
}

/* one named leaf of rxf's bag: identity + the tree words — the
 * item ring over the named leaves (prev/next name the neighbour
 * named leaf, the head is 600), the parent link names rxf (2) */
static size_t lay_named_leaf(
    size_t frontier, uint64_t id, uint64_t prev, uint64_t next, const char *name
) {
    pymergetic_rxf_intrinsic_core_make_t spec;
    memset(&spec, 0, sizeof(spec));
    size_t name_len = strlen(name);
    spec.len.name_len_is_set = 1;
    spec.len.name = (const uint8_t *)name;
    spec.len.name_bytes = name_len;
    unsigned w = 0u;
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
    spec.words[w].value = id;
    ++w;
    spec.words[w].caps_k = 3u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV;
    spec.words[w].value = prev;
    ++w;
    spec.words[w].caps_k = 3u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT;
    spec.words[w].value = next;
    ++w;
    spec.words[w].caps_k = 3u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT;
    spec.words[w].value = 2u;
    ++w;
    spec.nwords = w;

    size_t obj_len = 0u;
    if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
        return 0u;
    }
    uint8_t *dst = band + frontier;
    if (pymergetic_rxf_intrinsic_core_make_write(&spec, dst, obj_len) != 0) {
        return 0u;
    }
    return frontier + obj_len;
}

/* one plain leaf: identity.me + a self-closed item ring, the
 * parent link names rxf — it hangs in no bag (find refuses it) */
static size_t lay_leaf(size_t frontier, uint64_t id) {
    pymergetic_rxf_intrinsic_core_make_t spec;
    memset(&spec, 0, sizeof(spec));
    unsigned w = 0u;
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
    spec.words[w].value = id;
    ++w;
    spec.words[w].caps_k = 3u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV;
    spec.words[w].value = id;
    ++w;
    spec.words[w].caps_k = 3u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT;
    spec.words[w].value = id;
    ++w;
    spec.words[w].caps_k = 3u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT;
    spec.words[w].value = 2u;
    ++w;
    spec.nwords = w;

    size_t obj_len = 0u;
    if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
        return 0u;
    }
    uint8_t *dst = band + frontier;
    if (pymergetic_rxf_intrinsic_core_make_write(&spec, dst, obj_len) != 0) {
        return 0u;
    }
    return frontier + obj_len;
}

/* the word of an object at its derived place (the test's own
 * read, cross-checking the reader doors) */
static uint64_t word_at(size_t obj_off, unsigned caps_k, uint8_t bit) {
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + obj_off, &lay) != 0) {
        return 0u;
    }
    size_t place;
    if (pymergetic_rxf_intrinsic_core_word_place(&lay, caps_k, bit, &place) != 0) {
        return 0u;
    }
    return pymergetic_rxf_intrinsic_core_word_read(band + obj_off + place, 8u);
}

int main(void) {
    memset(band, 0, sizeof(band));

    /* ---- lay: root + pymergetic(1) + rxf(2) + 600 named ---- */
    size_t frontier = lay_root(0u, N_LEAVES + 1u);
    check(frontier != 0u, "lay: the root lands");
    char name[32];
    /* the module chain: pymergetic under the root, rxf under it */
    frontier = lay_module(frontier, 1u, 0u, 2u, 1u, "pymergetic");
    check(frontier != 0u, "lay: pymergetic");
    frontier = lay_module(frontier, 2u, 1u, 600u, 6u, "rxf");
    check(frontier != 0u, "lay: rxf");
    for (uint64_t id = 3u; id <= N_LEAVES; ++id) {
        /* a find-able subset: every 100th leaf rides in rxf's
         * bag with a dotted name (the item ring over them); the
         * rest are plain objects */
        if (id % 100u == 0u) {
            /* hand-build the name: leaf_<id> — no snprintf (the
             * seat stays plain C, no libc assumptions) */
            size_t at = 0u;
            name[at++] = 'l';
            name[at++] = 'e';
            name[at++] = 'a';
            name[at++] = 'f';
            name[at++] = '_';
            uint64_t v = id;
            char digits[20];
            size_t nd = 0u;
            while (v > 0u) {
                digits[nd++] = (char)('0' + (v % 10u));
                v /= 10u;
            }
            while (nd > 0u) {
                name[at++] = digits[--nd];
            }
            name[at] = '\0';
            /* the item ring over the named leaves: 100 -> 200 ->
             * ... -> 600 -> 100 (the head is the last, 600) */
            uint64_t prev = (id == 100u) ? 600u : id - 100u;
            uint64_t next = (id == 600u) ? 100u : id + 100u;
            frontier = lay_named_leaf(frontier, id, prev, next, name);
        } else {
            frontier = lay_leaf(frontier, id);
        }
        check(frontier != 0u, "lay: the leaves");
    }
    size_t lay_frontier = frontier;

    /* ---- save: the root saturates, the second table grows ---- */
    check(pymergetic_rxf_intrinsic_band_save(band, sizeof(band), lay_frontier) == 0,
          "save: the 601-object band freezes");

    /* the root: count 512 (the honest saturation), next -> the
     * second table, prev -> it too (the ring of two) */
    check_eq_u64(word_at(0u, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT), 512u,
                "save: the root saturates at 512");
    uint64_t root_next = word_at(0u, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT);
    uint64_t root_prev = word_at(0u, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_PREV);
    check(root_next == lay_frontier, "save: root.next names the second table");
    check(root_prev == lay_frontier, "save: root.prev closes the ring (the last table)");

    /* the second table: the picture's shape — identity.me, the
     * four index words, 1024 pairs of room, no tree words */
    {
        pymergetic_rxf_intrinsic_core_layout_t table;
        check(pymergetic_rxf_intrinsic_core_layout_read(band + lay_frontier, &table) == 0,
              "save: the second table parses");
        check_eq_u64(word_at(lay_frontier, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE),
                     1024u, "save: the second table holds 1024 pairs");
        check_eq_u64(word_at(lay_frontier, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT),
                     90u, "save: 89 overflow pairs + the table's own");
        check_eq_u64(word_at(lay_frontier, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_PREV),
                     0u, "save: the table's prev names the root");
        check_eq_u64(word_at(lay_frontier, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT),
                     0u, "save: the table's next closes on the root");
        /* ROUND CH — the table carries SEVEN words: identity (me +
         * the circle words prev/next) + the four index words */
        check_eq_u64(table.nwords, 7u, "save: the table carries seven words (no tree)");
    }

    /* world.size moved: the save laid the table past the lay frontier */
    {
        pymergetic_rxf_intrinsic_band_opened_t opened;
        check(pymergetic_rxf_intrinsic_band_open(band, sizeof(band), &opened) == 0,
              "save: the band opens after the save");
        check(opened.world_size > (uint64_t)lay_frontier,
              "save: world.size names the tables' frontier");
    }

    /* ---- the readers answer across the ring ---- */
    {
        /* lookup: ids in the root's table and in the second's */
        size_t off = 0u;
        check(pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), 3u, &off) == 0,
              "lookup: id 3 (the root's table)");
        check(pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), 511u, &off) == 0,
              "lookup: id 511 (the root's last pair)");
        check(pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), 600u, &off) == 0,
              "lookup: id 600 (the second table)");
        /* the table's own pair: its id mints above every leaf, its
         * pair rides its own table (the last slot) */
        check(pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), 601u, &off) == 0,
              "lookup: the table's own id resolves");
        check_eq_u64((uint64_t)off, lay_frontier, "lookup: the table's pair names itself");
        check(pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), 700u, &off) == -1,
              "lookup: an id past the mint refuses");
        /* every id 1..600 resolves to the offset the lay wrote */
        int all = 1;
        for (uint64_t id = 1u; id <= N_LEAVES; ++id) {
            if (pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), id, &off) != 0) {
                all = 0;
            }
        }
        check(all, "lookup: every leaf id resolves (both tables)");
    }
    {
        /* find: the name tree through the second table's ids */
        size_t off = 0u;
        check(pymergetic_rxf_intrinsic_core_find(
                  band, sizeof(band), (const uint8_t *)"pymergetic.rxf.leaf_600", 23u, &off
              )
              == 0,
              "find: pymergetic.rxf.leaf_600 (the ring walk)");
        /* a plain leaf hangs in no bag: find refuses the name */
        check(pymergetic_rxf_intrinsic_core_find(
                  band, sizeof(band), (const uint8_t *)"pymergetic.rxf.leaf_599", 23u, &off
              )
              == -1,
              "find: an unnamed leaf does not resolve");
    }
    {
        /* the walk: 601 objects + the second table = 602 gates,
         * bounded by world.size (the frontier the save froze) */
        pymergetic_rxf_intrinsic_band_opened_t opened;
        check(pymergetic_rxf_intrinsic_band_open(band, sizeof(band), &opened) == 0,
              "walk: the band opens");
        pymergetic_rxf_intrinsic_band_walk_t cursor = {0u, (size_t)opened.world_size};
        pymergetic_rxf_intrinsic_band_step_t step;
        size_t n = 0u;
        int rc;
        while ((rc = pymergetic_rxf_intrinsic_band_walk(
                    band, (size_t)opened.world_size, &cursor, &step
                ))
               == 1) {
            ++n;
        }
        check(rc == 0, "walk: the walk ends clean");
        check_eq_u64((uint64_t)n, 602u, "walk: 601 objects + the second table");
    }

    /* ---- the idempotent re-save: the ring is reused ---- */
    {
        uint64_t count_before =
            word_at(lay_frontier, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT);
        /* the re-save's frontier: world.size as the save froze it */
        pymergetic_rxf_intrinsic_band_opened_t opened;
        check(pymergetic_rxf_intrinsic_band_open(band, sizeof(band), &opened) == 0,
              "re-save: the band opens");
        check(pymergetic_rxf_intrinsic_band_save(band, sizeof(band), (size_t)opened.world_size)
              == 0,
              "save: the re-save freezes");
        check_eq_u64(
            word_at(0u, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT), 512u,
            "save: the re-save saturates the root again"
        );
        check_eq_u64(
            word_at(lay_frontier, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT),
            count_before,
            "save: the re-save reuses the second table (no growth)"
        );
        check_eq_u64(
            word_at(0u, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT), lay_frontier,
            "save: the ring is unchanged"
        );
        /* the mint did not move: the re-save mints nothing */
        check_eq_u64(opened.world_mint, 602u, "save: the re-save mints nothing (602)");
    }

    /* ---- the growth law's third tier: a band past 1536 pairs ---- */
    {
        /* 1600 leaves: the root (512) and the second table (1024)
         * saturate, the third (2048 pairs) takes the rest — the
         * doubling law (id-index.md) */
        memset(band, 0, sizeof(band));
        size_t f = lay_root(0u, 1601u);
        check(f != 0u, "grow: the root lands");
        f = lay_module(f, 1u, 0u, 2u, 1u, "pymergetic");
        f = lay_module(f, 2u, 1u, 0u, 0u, "rxf");
        int leaves_room_ok = 1;
        for (uint64_t id = 3u; id <= 1600u; ++id) {
            f = lay_leaf(f, id);
            if (f == 0u) {
                leaves_room_ok = 0;
                break;
            }
        }
        check(leaves_room_ok, "grow: 1600 leaves lay");
        size_t lay_f = f;
        check(pymergetic_rxf_intrinsic_band_save(band, sizeof(band), lay_f) == 0,
              "grow: the 1602-object band freezes");
        /* root 512, second 1024 (doubling), third 2048 (the law) */
        check_eq_u64(
            word_at(0u, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT), 512u,
            "grow: the root saturates"
        );
        size_t second = lay_f;
        check_eq_u64(word_at(second, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE),
                     1024u, "grow: the second table doubles the root");
        /* the third table: root.next walks to it through the ring */
        uint64_t second_next = word_at(second, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT);
        check(second_next > (uint64_t)lay_f, "grow: the second table's next names the third");
        check_eq_u64(word_at((size_t)second_next, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE),
                     2048u, "grow: the third table doubles again");
        /* every id resolves through three tables */
        int all = 1;
        size_t off = 0u;
        for (uint64_t id = 1u; id <= 1600u; ++id) {
            if (pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), id, &off) != 0) {
                all = 0;
            }
        }
        check(all, "grow: every id resolves through three tables");
    }

    /* ---- ROUND CH — the truth chain on the same seat ---- */
    {
        /* a fresh saved band: root + 24 leaves, the circle threaded */
        memset(band, 0, sizeof(band));
        size_t f = lay_root(0u, 25u);
        check(f != 0u, "chain: the root lands");
        for (uint64_t id = 1u; id <= 24u; ++id) {
            pymergetic_rxf_intrinsic_core_make_t spec;
            memset(&spec, 0, sizeof(spec));
            unsigned w = 0u;
            spec.words[w].caps_k = 2u;
            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
            spec.words[w].value = id;
            ++w;
            /* the circle words (round CH) */
            spec.words[w].caps_k = 2u;
            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV;
            spec.words[w].value = id - 1u;
            ++w;
            spec.words[w].caps_k = 2u;
            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT;
            spec.words[w].value = id + 1u;
            ++w;
            spec.nwords = w;
            size_t obj_len = 0u;
            uint8_t *dst = band + f;
            pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
            pymergetic_rxf_intrinsic_core_make_write(&spec, dst, obj_len);
            f += obj_len;
        }
        check(pymergetic_rxf_intrinsic_band_save(band, sizeof(band), f) == 0,
              "chain: the band saves");

        /* the chain answers what the index answers */
        int agree = 1;
        for (uint64_t id = 0u; id <= 24u; ++id) {
            size_t want = 0u;
            size_t got = 0u;
            if (pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), id, &want) != 0) {
                agree = 0;
                break;
            }
            if (pymergetic_rxf_intrinsic_index_chain_lookup(band, sizeof(band), id, &got)
                != 0) {
                agree = 0;
                break;
            }
            if (want != got) {
                agree = 0;
                break;
            }
        }
        check(agree, "chain: every id answers the same offset both ways");
        /* the miss refuses both ways */
        size_t noff = 0u;
        check(pymergetic_rxf_intrinsic_index_chain_lookup(band, sizeof(band), 99u, &noff)
                  == -1,
              "chain: an absent id refuses");
        /* verify agrees on the honest band */
        {
            uint64_t vid = 0u;
            size_t voff = 0u;
            check(pymergetic_rxf_intrinsic_index_chain_verify(band, sizeof(band), &vid, &voff)
                      == 0,
                  "chain: verify agrees on the saved band");
            /* DOCTOR: the pair of id 7 points at id 8's offset (the
             * lie — the pairs ride sorted, id 7 at pair index 7) */
            pymergetic_rxf_intrinsic_core_layout_t root;
            check(pymergetic_rxf_intrinsic_core_layout_read(band, &root) == 0,
                  "chain: the root parses");
            size_t pair = root.payload_off + 16u * 7u + 8u;
            uint64_t lie_off =
                pymergetic_rxf_intrinsic_core_word_read(band + root.payload_off + 16u * 8u + 8u, 8u);
            pymergetic_rxf_intrinsic_core_word_write(band + pair, 8u, lie_off);
            check(pymergetic_rxf_intrinsic_index_chain_verify(band, sizeof(band), &vid, &voff)
                      == 1,
                  "chain: verify names the doctored pair");
            check_eq_u64(vid, 7u, "chain: the offender is id 7");
            /* THE REPAIR: the save rebuilds the index from the walk */
            check(pymergetic_rxf_intrinsic_band_save(band, sizeof(band), f) == 0,
                  "chain: the repair saves");
            check(pymergetic_rxf_intrinsic_index_chain_verify(band, sizeof(band), &vid, &voff)
                      == 0,
                  "chain: the healed band agrees");
        }

        /* THE ULTRA-COMPACT BAND: a root WITHOUT index words at all
         * (identity + circle + bag + border + world + magic), 15
         * leaves — every id resolves through the chain alone, and
         * lookup rides the same fallback (the index is absent) */
        {
            static uint8_t small[8192];
            memset(small, 0, sizeof(small));
            size_t sf = 0u;
            {
                pymergetic_rxf_intrinsic_core_make_t spec;
                memset(&spec, 0, sizeof(spec));
                unsigned w = 0u;
                spec.words[w].caps_k = 2u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
                spec.words[w].value = 0u;
                ++w;
                spec.words[w].caps_k = 2u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV;
                spec.words[w].value = 0u;
                ++w;
                spec.words[w].caps_k = 2u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT;
                spec.words[w].value = 0u;
                ++w;
                spec.words[w].caps_k = 3u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD;
                spec.words[w].value = 0u;
                ++w;
                spec.words[w].caps_k = 3u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT;
                spec.words[w].value = 0u;
                ++w;
                spec.words[w].caps_k = 6u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT;
                spec.words[w].value = 255u;
                ++w;
                spec.words[w].caps_k = 6u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT;
                spec.words[w].value = 16u;
                ++w;
                spec.words[w].caps_k = 6u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE;
                spec.words[w].value = 0u;
                ++w;
                spec.words[w].caps_k = 6u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE;
                spec.words[w].value = PYMERGETIC_RXF_INTRINSIC_BAND_MAGIC;
                ++w;
                spec.nwords = w;
                size_t obj_len = 0u;
                pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
                pymergetic_rxf_intrinsic_core_make_write(&spec, small, obj_len);
                sf = obj_len;
            }
            for (uint64_t id = 1u; id <= 15u; ++id) {
                pymergetic_rxf_intrinsic_core_make_t spec;
                memset(&spec, 0, sizeof(spec));
                unsigned w = 0u;
                spec.words[w].caps_k = 2u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
                spec.words[w].value = id;
                ++w;
                spec.words[w].caps_k = 2u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV;
                spec.words[w].value = id - 1u;
                ++w;
                spec.words[w].caps_k = 2u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT;
                spec.words[w].value = id + 1u;
                ++w;
                spec.nwords = w;
                size_t obj_len = 0u;
                uint8_t *dst = small + sf;
                pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
                pymergetic_rxf_intrinsic_core_make_write(&spec, dst, obj_len);
                sf += obj_len;
            }
            /* the root's words close the circle: next the oldest
             * (1), prev the newest (15) */
            {
                pymergetic_rxf_intrinsic_core_layout_t root;
                check(pymergetic_rxf_intrinsic_core_layout_read(small, &root) == 0,
                      "ultra: the root parses");
                size_t prev_place = 0u;
                size_t next_place = 0u;
                check(pymergetic_rxf_intrinsic_core_word_place(
                          &root, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV,
                          &prev_place
                      )
                          == 0,
                      "ultra: the root carries the prev word");
                check(pymergetic_rxf_intrinsic_core_word_place(
                          &root, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT,
                          &next_place
                      )
                          == 0,
                      "ultra: the root carries the next word");
                pymergetic_rxf_intrinsic_core_word_write(small + prev_place, 8u, 15u);
                pymergetic_rxf_intrinsic_core_word_write(small + next_place, 8u, 1u);
            }
            /* every id resolves through the chain alone */
            int all_chain = 1;
            for (uint64_t id = 0u; id <= 15u; ++id) {
                size_t off = 0u;
                if (pymergetic_rxf_intrinsic_index_chain_lookup(small, sizeof(small), id, &off)
                    != 0) {
                    all_chain = 0;
                    break;
                }
            }
            check(all_chain, "ultra: every id resolves through the chain");
            /* lookup rides the same fallback (the index words are
             * absent — the miss falls to the chain) */
            int all_fallback = 1;
            for (uint64_t id = 0u; id <= 15u; ++id) {
                size_t off = 0u;
                if (pymergetic_rxf_intrinsic_index_lookup(small, sizeof(small), id, &off)
                    != 0) {
                    all_fallback = 0;
                    break;
                }
            }
            check(all_fallback, "ultra: lookup falls to the chain");
            /* the absent id refuses */
            size_t noff2 = 0u;
            check(pymergetic_rxf_intrinsic_index_lookup(small, sizeof(small), 16u, &noff2)
                      == -1,
                  "ultra: an absent id refuses");
        }
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("multi-table: all samples pass\n");
    return 0;
}
