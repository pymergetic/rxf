/* The writer against its own reader: the whole cycle.
 *
 * make writes an object, band.write lays it onto fresh space,
 * index.build collects the pairs, band.save freezes the band —
 * and the reader of Stage 2 proves it back: open finds the
 * stamp and the world words, walk steps the objects, find
 * resolves the paths, lookup answers the ids, call binds a Face
 * through current to its binary. Built and run by
 * tests/test_rxf_band_writer.py in C11 and C++20.
 */

#include "pymergetic/rxf/intrinsic/band/__init__.h"
#include "pymergetic/rxf/intrinsic/band/open.h"
#include "pymergetic/rxf/intrinsic/band/save.h"
#include "pymergetic/rxf/intrinsic/band/walk.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/call.h"
#include "pymergetic/rxf/intrinsic/core/find.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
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

/* the root spec: identity, index (room 8, count 0), bag, border,
 * world, magic — the pairs land via save */
static void spec_root(pymergetic_rxf_intrinsic_core_make_t *spec, uint64_t mint) {
    memset(spec, 0, sizeof(*spec));
    spec->len.face_is_set = 1;
    spec->len.type_face = 12u; /* the border Face */
    spec->len.size_long = 1;
    spec->len.payload_long = 1;
    spec->len.payload_bytes = 16u * 8u; /* room for 8 pairs */
    unsigned w = 0u;
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 0u};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, 8u};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, 0u};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT, 0u};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 1u};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 2u};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT, 255u};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET, 0x40000000ull};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, 0u};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT, mint};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE, PYMERGETIC_RXF_INTRINSIC_BAND_MAGIC};
    spec->nwords = w;
}

/* a named node spec: identity me/prev/next/name_len, tree
 * bag/item/link, a name */
static void spec_node(pymergetic_rxf_intrinsic_core_make_t *spec, uint64_t me, uint64_t prev,
                      uint64_t next, uint64_t parent, uint64_t head, uint64_t count,
                      uint64_t item_prev, uint64_t item_next, const char *name) {
    memset(spec, 0, sizeof(*spec));
    size_t name_len = strlen(name);
    spec->len.name_len_is_set = 1;
    spec->len.name = (const uint8_t *)name;
    spec->len.name_bytes = name_len;
    unsigned w = 0u;
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, me};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_PREV, prev};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_NEXT, next};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, head};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, count};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, item_prev};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, item_next};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, parent};
    spec->nwords = w;
}

/* a Face spec: version.face.current, an Impl id (found by the
 * bind), use.count and binary.entry live on the Impl and the
 * Binary — this test binds to a Binary-shaped object */
static void spec_face(pymergetic_rxf_intrinsic_core_make_t *spec, uint64_t current) {
    memset(spec, 0, sizeof(*spec));
    spec->len.name_len_is_set = 1;
    spec->len.name = (const uint8_t *)"core";
    spec->len.name_bytes = 4u;
    unsigned w = 0u;
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 3u};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, current};
    spec->nwords = w;
}

/* an Impl spec: identity, code words; the binary pairs as the
 * pair list (bit-map.md: N arch+binary pairs after the last
 * word) */
static void spec_impl(pymergetic_rxf_intrinsic_core_make_t *spec, uint64_t me, uint64_t source,
                      uint64_t nbinaries, const uint8_t *pairs, size_t pairs_bytes) {
    memset(spec, 0, sizeof(*spec));
    unsigned w = 0u;
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, me};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_SOURCE_TEXT, source};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, nbinaries};
    spec->nwords = w;
    spec->pairs = pairs;
    spec->pairs_bytes = pairs_bytes;
}

/* a Binary spec: identity, arch, entry, use.count */
static void spec_binary(pymergetic_rxf_intrinsic_core_make_t *spec, uint64_t me, uint64_t arch,
                        uint64_t entry) {
    memset(spec, 0, sizeof(*spec));
    unsigned w = 0u;
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, me};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ARCH, arch};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY, entry};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, 0u};
    spec->nwords = w;
}

int main(void) {
    static uint8_t band[8192];
    memset(band, 0, sizeof(band));
    size_t frontier = 0u;

    /* ---- lay the band: root, pymergetic, rxf, a Face, an Impl,
     * a Binary — make writes, band.write lays ---- */
    pymergetic_rxf_intrinsic_core_make_t spec;
    uint8_t obj[512];
    size_t obj_len = 0u;
    size_t off_root = 0u, off_pymergetic = 0u, off_rxf = 0u, off_face = 0u, off_impl = 0u,
           off_binary = 0u;

    /* the root first (its pair writes itself in save's walk) */
    spec_root(&spec, 6u); /* mint starts at 6: ids 1..5 exist below */
    check(pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) == 0, "make: the root measures");
    check(pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj)) == 0, "make: the root writes");
    check(pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, obj, obj_len, &off_root) == 0,
          "write: the root lands");

    /* pymergetic: id 1, the bag that holds rxf and the Face; the
     * item ring of two: rxf then core (tree.md — one ring per
     * bag, head first) */
    spec_node(&spec, 1u, 0u, 0u, 0u, 2u, 2u, 3u, 3u, "pymergetic");
    pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
    pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
    pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, obj, obj_len, &off_pymergetic);

    /* rxf: id 2, the head child, under pymergetic */
    spec_node(&spec, 2u, 0u, 0u, 1u, 0u, 0u, 3u, 3u, "rxf"); /* ring: core both ways */
    pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
    pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
    pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, obj, obj_len, &off_rxf);

    /* the Face `core`: id 3, the second child, current → 4 */
    spec_face(&spec, 4u);
    /* the item words of a Face come through the tree: link the
     * ring by hand — rxf(2) <-> core(3) */
    spec.words[spec.nwords++] = (pymergetic_rxf_intrinsic_core_make_word_t){
        3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 2u};
    spec.words[spec.nwords++] = (pymergetic_rxf_intrinsic_core_make_word_t){
        3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 2u};
    spec.words[spec.nwords++] = (pymergetic_rxf_intrinsic_core_make_word_t){
        3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, 1u};
    pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
    pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
    pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, obj, obj_len, &off_face);

    /* the Impl: id 4, one binary pair (arch 40 → binary 5) */
    uint8_t bin_pairs[16];
    pymergetic_rxf_intrinsic_core_word_write(bin_pairs, 8u, 40u);
    pymergetic_rxf_intrinsic_core_word_write(bin_pairs + 8u, 8u, 5u);
    spec_impl(&spec, 4u, 99u, 1u, bin_pairs, sizeof(bin_pairs));
    pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
    pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
    pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, obj, obj_len, &off_impl);

    /* the Binary: id 5, arch 40, entry 0x1000, use.count 0 */
    spec_binary(&spec, 5u, 40u, 0x1000ull);
    pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
    pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
    pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, obj, obj_len, &off_binary);

    /* ---- save: the pairs from a walk, world.size, freeze ---- */
    check(pymergetic_rxf_intrinsic_band_save(band, sizeof(band), frontier) == 0, "save: the band freezes");

    /* ---- open: the reader proves the writer ---- */
    pymergetic_rxf_intrinsic_band_opened_t opened;
    check(pymergetic_rxf_intrinsic_band_open(band, frontier, &opened) == 0, "open: the band opens");
    check_eq_u64(opened.world_mint, 6u, "open: world.mint is 6");
    check_eq_u64(opened.world_size, (uint64_t)frontier, "open: world.size is the frontier");
    check_eq_u64(opened.border_weight, 255u, "open: the root's weight");

    /* ---- walk: every object, in lay order ---- */
    {
        pymergetic_rxf_intrinsic_band_walk_t cursor = {0u, frontier};
        pymergetic_rxf_intrinsic_band_step_t step;
        size_t offs[8];
        unsigned n = 0u;
        int rc;
        while ((rc = pymergetic_rxf_intrinsic_band_walk(band, frontier, &cursor, &step)) == 1
               && n < 8u) {
            offs[n++] = step.off;
        }
        check(rc == 0 && n == 6u, "walk: six objects, the walk ends");
        check(offs[0] == off_root && offs[1] == off_pymergetic && offs[2] == off_rxf
                  && offs[3] == off_face && offs[4] == off_impl && offs[5] == off_binary,
              "walk: the offsets are the lay order");
    }

    /* ---- lookup: the pairs save wrote ---- */
    {
        size_t off = 0u;
        check(pymergetic_rxf_intrinsic_index_lookup(band, frontier, 2u, &off) == 0,
              "lookup: id 2");
        check_eq_u64((uint64_t)off, (uint64_t)off_rxf, "lookup: rxf's offset");
        check(pymergetic_rxf_intrinsic_index_lookup(band, frontier, 5u, &off) == 0,
              "lookup: id 5");
        check_eq_u64((uint64_t)off, (uint64_t)off_binary, "lookup: the binary's offset");
        check(pymergetic_rxf_intrinsic_index_lookup(band, frontier, 99u, &off) == -1,
              "lookup: an id that is not in the band");
    }

    /* ---- find: the paths ---- */
    {
        size_t off = 0u;
        check(pymergetic_rxf_intrinsic_core_find(band, frontier, (const uint8_t *)"pymergetic.rxf", 14, &off) == 0,
              "find: pymergetic.rxf");
        check_eq_u64((uint64_t)off, (uint64_t)off_rxf, "find: rxf's offset");
        check(pymergetic_rxf_intrinsic_core_find(band, frontier, (const uint8_t *)"pymergetic.core", 15, &off) == 0,
              "find: pymergetic.core");
        check_eq_u64((uint64_t)off, (uint64_t)off_face, "find: the face's offset");
    }

    /* ---- next/mint: the frontier of the ids ---- */
    {
        uint64_t id = 0u;
        check(pymergetic_rxf_intrinsic_index_next(band, frontier, &id) == 0, "next: reads the mint");
        check_eq_u64(id, 6u, "next: the next fresh id is 6");
        check(pymergetic_rxf_intrinsic_index_mint(band, frontier, &id) == 0, "mint: takes it");
        check_eq_u64(id, 6u, "mint: answered 6");
        uint64_t again = 0u;
        check(pymergetic_rxf_intrinsic_index_next(band, frontier, &again) == 0, "next: after mint");
        check_eq_u64(again, 7u, "next: the frontier moved to 7");
    }

    /* ---- M1 — the mint overflow law: a doctored band answers a
     * free id. world.mint is moved back onto the LIVING id 2
     * (rxf, mid-band — the shape of a world that wrapped): the
     * mint probes the index, walks past the taken 2, and answers
     * the free id above the honest frontier. The word is
     * rewritten through the writer's own door (word_set). ---- */
    {
        /* reset the mint to the honest 7 first (the take above moved it) */
        check(pymergetic_rxf_intrinsic_core_word_set(
                  band, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT, 7u
              )
                  == 0,
              "mint-law: word_set resets world.mint");
        check(pymergetic_rxf_intrinsic_core_word_set(
                  band, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT, 2u
              )
                  == 0,
              "mint-law: word_set doctors world.mint onto id 2");
        /* the index is honest, only the word lied: id 2 resolves */
        size_t taken = 0u;
        check(pymergetic_rxf_intrinsic_index_lookup(band, frontier, 2u, &taken) == 0,
              "mint-law: the taken id 2 still resolves");
        /* the walk: the living ids 2, 3, 4, 5 resolve, so the
         * probe skips them; id 6 was MINTED (the take above) but
         * never laid — no object holds it — so the walk answers
         * it: the first id the index does not know (6) */
        uint64_t id = 0u;
        check(pymergetic_rxf_intrinsic_index_mint(band, frontier, &id) == 0,
              "mint-law: the mint answers on a doctored band");
        check_eq_u64(id, 6u, "mint-law: the mint walked past the taken ids (6)");
        uint64_t word = 0u;
        check(pymergetic_rxf_intrinsic_index_next(band, frontier, &word) == 0,
              "mint-law: next reads the moved word");
        check_eq_u64(word, 7u, "mint-law: the frontier moved past the answer");
    }

    /* ---- call: the bind through current to the binary ---- */
    {
        pymergetic_rxf_intrinsic_core_call_t bind;
        check(pymergetic_rxf_intrinsic_core_call_live(
                  band, frontier, (const uint8_t *)"pymergetic.core", 15, 40u, &bind
              )
                  == 0,
              "call: pymergetic.core binds for arch 40");
        check_eq_u64(bind.impl_id, 4u, "call: current names Impl 4");
        check_eq_u64(bind.binary_id, 5u, "call: the pair names Binary 5");
        check_eq_u64(bind.entry, 0x1000ull, "call: the entry word");

        /* pin/unpin: the count on the Binary */
        uint64_t count = 0u;
        check(pymergetic_rxf_intrinsic_core_call_pin(band, frontier, 5u, &count) == 0,
              "pin: +1");
        check_eq_u64(count, 1u, "pin: the count is 1");
        check(pymergetic_rxf_intrinsic_core_call_pin(band, frontier, 5u, &count) == 0,
              "pin: +1 again");
        check_eq_u64(count, 2u, "pin: the count is 2");
        check(pymergetic_rxf_intrinsic_core_call_unpin(band, frontier, 5u, &count) == 0,
              "unpin: -1");
        check_eq_u64(count, 1u, "unpin: the count is 1");
        check(pymergetic_rxf_intrinsic_core_call_unpin(band, frontier, 5u, &count) == 0,
              "unpin: -1 again");
        check_eq_u64(count, 0u, "unpin: the count is 0");
        check(pymergetic_rxf_intrinsic_core_call_unpin(band, frontier, 5u, &count) == -1,
              "unpin: a pin that is not there is refused");
    }

    /* ---- make refuses: both bits of a length pair ---- */
    {
        pymergetic_rxf_intrinsic_core_make_t bad;
        memset(&bad, 0, sizeof(bad));
        bad.len.size_short = 1;
        bad.len.size_long = 1;
        size_t len = 0u;
        check(pymergetic_rxf_intrinsic_core_make_measure(&bad, &len) == -1,
              "make: both size bits are refused");
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("band writer: all samples pass\n");
    return 0;
}
