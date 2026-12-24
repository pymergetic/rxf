/* Round P2A — the placeholder mint's C seat (id-index.md — *The
 * placeholder mint*): the same laws the python seat pins, under
 * the strict flags.
 *
 * 1. THE FILL: a register (the holder's words hold.inst.head/count
 *    + ring.inst.next), a series of 8 placeholders behind the
 *    frontier — real objects (identity.me, the circle words
 *    threading the batch in mint order — round CH — and the
 *    caps-8 placeholder.owner word; the ring self-words retired
 *    with the diet), gate to
 *    gate; the register rebinds; world.mint moved.
 * 2. THE DRAW: mint_pool answers rising ids, the cursor walks,
 *    world.mint STAYS; the exhausted tail refuses.
 * 3. THE TAKE: a real object takes a placeholder's id — the bytes
 *    land first, the pair flips last, the old bytes become the
 *    hole shape (the walk stays gate-to-gate). A take of a
 *    non-placeholder refuses.
 */

#include "pymergetic/rxf/intrinsic/band/__init__.h"
#include "pymergetic/rxf/intrinsic/band/save.h"
#include "pymergetic/rxf/intrinsic/band/walk.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/index/fill.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/intrinsic/index/mint_pool.h"
#include "pymergetic/rxf/intrinsic/index/next.h"
#include "pymergetic/rxf/intrinsic/index/take.h"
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

/* one word of a make spec, without a compound literal (ISO C++ forbids them) */
static void spec_word(
    pymergetic_rxf_intrinsic_core_make_t *spec, unsigned *w,
    unsigned caps_k, uint8_t bit, uint64_t value
) {
    spec->words[*w].caps_k = caps_k;
    spec->words[*w].bit = bit;
    spec->words[*w].value = value;
    ++*w;
}

/* the root: identity (the circle words included — round CH: the
 * mint's cursor and the open end), the index words, 512 pairs of
 * room, the world words. Answers the frontier. */
static size_t build_root(uint8_t *band, size_t cap, uint64_t mint) {
    pymergetic_rxf_intrinsic_core_make_t spec;
    memset(&spec, 0, sizeof(spec));
    spec.len.payload_long = 1u;
    spec.len.payload_bytes = 16u * 512u;
    unsigned w = 0u;
    spec_word(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 0u);
    spec_word(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV, 0u);
    spec_word(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT, 0u);
    spec_word(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, 512u);
    spec_word(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, 0u);
    spec_word(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_PREV, 0u);
    spec_word(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT, 0u);
    spec_word(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 0u);
    spec_word(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 0u);
    spec_word(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT, 255u);
    spec_word(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT, mint);
    spec_word(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, 0u);
    spec_word(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE, 0x216A6230667872ull);
    spec.nwords = w;
    static uint8_t obj[16 * 1024]; /* the root's own payload: 512 pairs = 8 KiB */
    size_t obj_len = 0u;
    size_t off = 0u;
    size_t frontier = 0u;
    pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
    pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
    pymergetic_rxf_intrinsic_band_write(band, cap, &frontier, obj, obj_len, &off);
    return frontier;
}

int main(void) {
    static uint8_t band[128 * 1024];
    memset(band, 0, sizeof(band));

    /* the band: a root, then a register */
    size_t frontier = build_root(band, sizeof(band), 1u);
    uint64_t reg_id = 0u;
    check(pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &reg_id) == 0,
          "mint: the register's id");
    {
        pymergetic_rxf_intrinsic_core_make_t spec;
        memset(&spec, 0, sizeof(spec));
        unsigned w = 0u;
        spec_word(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, reg_id);
        spec_word(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_HEAD, 0u);
        spec_word(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_COUNT, 0u);
        spec_word(&spec, &w, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_NEXT, 0u);
        spec.nwords = w;
        uint8_t obj[256];
        size_t obj_len = 0u;
        size_t off = 0u;
        pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
        pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
        check(pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, obj, obj_len, &off)
                  == 0,
              "the register lands");
    }
    /* the register's pair must resolve: save builds the pairs */
    check(pymergetic_rxf_intrinsic_band_save(band, sizeof(band), frontier) == 0,
          "save: the register's pair rides");

    /* 1. THE FILL: 8 placeholders */
    uint64_t mint_before = 0u;
    check(pymergetic_rxf_intrinsic_index_next(band, sizeof(band), &mint_before) == 0,
          "next: the mint reads");
    check(pymergetic_rxf_intrinsic_index_fill(band, sizeof(band), &frontier, reg_id, 8u) == 0,
          "fill: the series lays");

    size_t reg_off = 0u;
    check(pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), reg_id, &reg_off) == 0,
          "lookup: the register resolves");
    uint64_t head = 0u;
    uint64_t count = 0u;
    uint64_t cursor = 0u;
    pymergetic_rxf_intrinsic_core_word_get(
        band + reg_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_HEAD, &head
    );
    pymergetic_rxf_intrinsic_core_word_get(
        band + reg_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_COUNT, &count
    );
    pymergetic_rxf_intrinsic_core_word_get(
        band + reg_off, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_NEXT, &cursor
    );
    check_eq_u64(count, 8u, "fill: the register counts eight");
    check_eq_u64(cursor, head, "fill: the cursor sits at the head");

    /* every placeholder: real, self-closed, owned */
    for (uint64_t i = 0u; i < 8u; ++i) {
        uint64_t sid = head + i;
        size_t off = 0u;
        check(pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), sid, &off) == 0,
              "fill: the placeholder resolves");
        uint64_t me = 0u;
        uint64_t prev = 0u;
        uint64_t next = 0u;
        uint64_t owner = 0u;
        pymergetic_rxf_intrinsic_core_word_get(
            band + off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &me
        );
        /* ROUND CH — the circle words thread the batch in mint
         * order; the ring self-words retired with the diet */
        pymergetic_rxf_intrinsic_core_word_get(
            band + off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV, &prev
        );
        pymergetic_rxf_intrinsic_core_word_get(
            band + off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT, &next
        );
        pymergetic_rxf_intrinsic_core_word_get(
            band + off, 8u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_PLACEHOLDER_OWNER, &owner
        );
        check_eq_u64(me, sid, "fill: the placeholder's me");
        check_eq_u64(prev, (i == 0u) ? reg_id : sid - 1u, "fill: the circle's prev");
        check_eq_u64(next, (i + 1u == 8u) ? 0u : sid + 1u, "fill: the circle's next");
        check_eq_u64(owner, reg_id, "fill: the owner names the register");
    }

    /* the mint moved past the series */
    uint64_t mint_after = 0u;
    check(pymergetic_rxf_intrinsic_index_next(band, sizeof(band), &mint_after) == 0,
          "next: the mint reads again");
    check_eq_u64(mint_after, head + 8u, "fill: the mint moved past the series");

    /* the walk stays gate-to-gate: root + register + 8 */
    {
        pymergetic_rxf_intrinsic_band_walk_t cursor_w = {0u, frontier};
        pymergetic_rxf_intrinsic_band_step_t step;
        size_t n = 0u;
        int rc;
        while ((rc = pymergetic_rxf_intrinsic_band_walk(band, sizeof(band), &cursor_w, &step))
               == 1) {
            ++n;
        }
        check(rc == 0, "walk: the band walks clean");
        check_eq_u64((uint64_t)n, 10u, "walk: root + register + eight placeholders");
    }

    /* 2. THE DRAW: 3, then 5, then the refuse */
    uint64_t drawn[3] = {0u, 0u, 0u};
    check(pymergetic_rxf_intrinsic_index_mint_pool(band, sizeof(band), reg_id, 3u, drawn) == 0,
          "draw: three ids answer");
    check_eq_u64(drawn[0], head, "draw: the first id is the head");
    check_eq_u64(drawn[1], head + 1u, "draw: the ids rise");
    check_eq_u64(drawn[2], head + 2u, "draw: the ids rise");
    pymergetic_rxf_intrinsic_core_word_get(
        band + reg_off, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_NEXT, &cursor
    );
    check_eq_u64(cursor, head + 3u, "draw: the cursor walked");
    /* world.mint did NOT move */
    {
        uint64_t m = 0u;
        check(pymergetic_rxf_intrinsic_index_next(band, sizeof(band), &m) == 0, "next: reads");
        check_eq_u64(m, mint_after, "draw: the mint stays");
    }
    uint64_t drawn2[5] = {0u, 0u, 0u, 0u, 0u};
    check(pymergetic_rxf_intrinsic_index_mint_pool(band, sizeof(band), reg_id, 5u, drawn2) == 0,
          "draw: the tail's five answer");
    check_eq_u64(drawn2[4], head + 7u, "draw: the last id of the series");
    check(pymergetic_rxf_intrinsic_index_mint_pool(band, sizeof(band), reg_id, 1u, drawn) != 0,
          "draw: the exhausted series refuses");

    /* 3. THE TAKE: the real object takes the first placeholder's id */
    uint64_t ph_id = head;
    size_t ph_off = 0u;
    check(pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), ph_id, &ph_off) == 0,
          "take: the placeholder resolves");
    {
        /* the real object: the placeholder's id, a payload, no owner word */
        pymergetic_rxf_intrinsic_core_make_t spec;
        memset(&spec, 0, sizeof(spec));
        spec.len.payload_short = 1u;
        spec.len.payload_bytes = 16u;
        unsigned w = 0u;
        spec_word(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, ph_id);
        spec_word(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV, ph_id);
        spec_word(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT, ph_id);
        spec.nwords = w;
        uint8_t obj[256];
        size_t obj_len = 0u;
        pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
        pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
        /* the destination: the FRONTIER (the honest placement —
         * band.write's own fresh space; the take's move law lands
         * the bytes there, the pair flips to it) */
        size_t dst = frontier;
        check((dst + obj_len) <= sizeof(band), "take: the room holds the destination");
        check(pymergetic_rxf_intrinsic_index_take(band, sizeof(band), ph_id, dst, obj, obj_len)
                  == 0,
              "take: the real object lands");
        frontier += obj_len; /* the destination was the frontier: it grew */
        /* the pair flipped */
        size_t got = 0u;
        check(pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), ph_id, &got) == 0,
              "take: the id still resolves");
        check_eq_u64((uint64_t)got, (uint64_t)dst, "take: the pair names the destination");
        /* the real object carries no owner word */
        uint64_t owner = 1u;
        if (pymergetic_rxf_intrinsic_core_word_get(
                band + dst, 8u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS8_PLACEHOLDER_OWNER, &owner
            )
            != 0) {
            owner = 0u; /* the bit is clear: word_get refuses — the honest answer */
        }
        check_eq_u64(owner, 0u, "take: the real object carries no owner word");
        /* the old bytes: the hole shape (the anchor stays, the caps
         * say trash only) */
        check((band[ph_off] & 0x01u) != 0u, "take: the freed room keeps its anchor");
        check_eq_u64(band[ph_off], 0x05u, "take: the hole's gate");
        check_eq_u64(band[ph_off + 1u], 0x40u, "take: the hole's caps say trash");
        /* a take of a non-placeholder refuses */
        check(pymergetic_rxf_intrinsic_index_take(band, sizeof(band), reg_id, dst, obj, obj_len)
                  != 0,
              "take: the register is not a placeholder");
    }

    /* the save still runs over the consumed band (the pairs follow
     * the walk; the hole is an object the walk steps over) */
    {
        /* the walk first: the consumed band walks clean, gate to gate */
        pymergetic_rxf_intrinsic_band_walk_t cursor_w = {0u, frontier};
        pymergetic_rxf_intrinsic_band_step_t step;
        size_t n = 0u;
        int rc = 0;
        while ((rc = pymergetic_rxf_intrinsic_band_walk(band, sizeof(band), &cursor_w, &step))
               == 1) {
            ++n;
        }
        check(rc == 0, "walk: the consumed band walks clean");
        check(pymergetic_rxf_intrinsic_band_save(band, sizeof(band), frontier) == 0,
              "save: the consumed band saves");
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("all samples pass\n");
    return 0;
}
