/* Stage 6 against the docs: the living band.
 *
 * edition.make writes a new Impl beside the old and hangs it in
 * the ring (the newest is head → prev, version.md); current_move
 * names it live; edition.release unhooks the old when nothing
 * points at it. run.make/park/resume/grow carry the stack
 * exception's law (the continuation is a payload offset). alloc
 * .make finds the hole, compact pulls the band together. The LZ4
 * pair seals and unseals real bytes. Built and run by
 * tests/test_rxf_living_band.py in C11.
 */

#include "pymergetic/rxf/intrinsic/alloc/compact.h"
#include "pymergetic/rxf/intrinsic/alloc/make.h"
#include "pymergetic/rxf/intrinsic/alloc/of.h"
#include "pymergetic/rxf/intrinsic/band/__init__.h"
#include "pymergetic/rxf/intrinsic/band/save.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/compress/pack.h"
#include "pymergetic/rxf/intrinsic/compress/unpack.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/call.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/edition/make.h"
#include "pymergetic/rxf/intrinsic/edition/move.h"
#include "pymergetic/rxf/intrinsic/edition/release.h"
#include "pymergetic/rxf/intrinsic/run/grow.h"
#include "pymergetic/rxf/intrinsic/run/make.h"
#include "pymergetic/rxf/intrinsic/run/park.h"
#include "pymergetic/rxf/intrinsic/run/resume.h"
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

/* build the root with the mint word and room for the pairs */
static size_t build_root(uint8_t *band, size_t cap, uint64_t mint) {
    size_t frontier = 0u;
    pymergetic_rxf_intrinsic_core_make_t spec;
    {
        pymergetic_rxf_intrinsic_core_make_len_t empty;
        empty.type_face = 0u;
        empty.type_impl = 0u;
        empty.face_is_set = 1u;
        empty.size_short = 0u;
        empty.size_long = 0u;
        empty.payload_short = 0u;
        empty.payload_long = 1u;
        empty.trash_short = 0u;
        empty.trash_long = 0u;
        empty.name_len_is_set = 0u;
        empty.payload = 0;
        empty.payload_bytes = 16u * 16u;
        empty.name = 0;
        empty.name_bytes = 0u;
        empty.trash_bytes = 0u;
        spec.len = empty;
    }
    unsigned w = 0u;
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 0u};
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, 16u};
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, 0u};
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT, 0u};
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 0u};
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 0u};
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT, 255u};
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT, mint};
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, 0u};
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE, PYMERGETIC_RXF_INTRINSIC_BAND_MAGIC};
    spec.nwords = w;
    spec.pairs = 0;
    spec.pairs_bytes = 0u;
    uint8_t obj[512];
    size_t obj_len = 0u;
    size_t off = 0u;
    pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
    pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
    pymergetic_rxf_intrinsic_band_write(band, cap, &frontier, obj, obj_len, &off);
    return frontier;
}

/* build a Face with head/count/current words */
static size_t build_face(uint8_t *band, size_t cap, size_t *frontier, uint64_t me,
                         const char *name) {
    pymergetic_rxf_intrinsic_core_make_t spec;
    {
        pymergetic_rxf_intrinsic_core_make_len_t empty;
        empty.type_face = 0u;
        empty.type_impl = 0u;
        empty.face_is_set = 0u;
        empty.impl_is_set = 0u;
        empty.size_short = 0u;
        empty.size_long = 0u;
        empty.payload_short = 0u;
        empty.payload_long = 0u;
        empty.trash_short = 0u;
        empty.trash_long = 0u;
        empty.name_len_is_set = 1u;
        empty.payload = 0;
        empty.payload_bytes = 0u;
        empty.name = (const uint8_t *)name;
        empty.name_bytes = strlen(name);
        empty.trash_bytes = 0u;
        spec.len = empty;
    }
    unsigned w = 0u;
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, me};
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, 0u};
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 0u};
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, 0u};
    spec.nwords = w;
    spec.pairs = 0;
    spec.pairs_bytes = 0u;
    uint8_t obj[512];
    size_t obj_len = 0u;
    size_t off = 0u;
    pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
    pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
    pymergetic_rxf_intrinsic_band_write(band, cap, frontier, obj, obj_len, &off);
    return off;
}

int main(void) {
    static uint8_t band[4096];
    memset(band, 0, sizeof(band));

    /* ---- the band: root + a Face `word_get` (id 1) ---- */
    size_t frontier = build_root(band, sizeof(band), 2u); /* mint: 2 (root=0, face=1) */
    size_t face_off = build_face(band, sizeof(band), &frontier, 1u, "word_get");
    (void)face_off;
    check(pymergetic_rxf_intrinsic_band_save(band, sizeof(band), frontier) == 0,
          "save: the pairs follow the objects");

    /* ---- edition.make: the first Impl of the Face ---- */
    pymergetic_rxf_intrinsic_edition_made_t e1;
    check(
        pymergetic_rxf_intrinsic_edition_make(
            band, sizeof(band), &frontier, 1u, 0, 0u, 0, 0u, 0, 0u, &e1
        )
            == 0,
        "edition: the first Impl lands"
    );
    check_eq_u64(e1.impl_id, 2u, "edition: the mint named it 2");
    {
        /* the ring after the first insert: head = the Impl, count 1,
         * prev = next = itself */
        uint64_t head = 0u;
        pymergetic_rxf_intrinsic_core_word_get(
            band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, &head
        );
        check_eq_u64(head, 2u, "edition: the ring's head is the Impl");
        uint64_t prev = 0u;
        pymergetic_rxf_intrinsic_core_word_get(
            band + e1.impl_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, &prev
        );
        check_eq_u64(prev, 2u, "edition: an empty ring closes on itself");
    }

    /* ---- current_move: the first Impl goes live ---- */
    check(pymergetic_rxf_intrinsic_edition_move(band, sizeof(band), 1u, 2u) == 0,
          "move: current names the first Impl");
    {
        uint64_t current = 0u;
        pymergetic_rxf_intrinsic_core_word_get(
            band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, &current
        );
        check_eq_u64(current, 2u, "move: current moved");
    }

    /* ---- edition.make again: the second Impl hangs in the ring —
     * it carries a use.count word (the pin target of the run law,
     * use.md: only what runs can be held by runners) ---- */
    uint64_t e2_extra[3] = {7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, 0u};
    pymergetic_rxf_intrinsic_edition_made_t e2;
    check(
        pymergetic_rxf_intrinsic_edition_make(
            band, sizeof(band), &frontier, 1u, e2_extra, 1u, 0, 0u, 0, 0u, &e2
        )
            == 0,
        "edition: the second Impl lands"
    );
    check_eq_u64(e2.impl_id, 3u, "edition: the mint named it 3");
    {
        /* the ring law: the newest is head -> prev = the second Impl;
         * the first's next points at it; count is 2 */
        uint64_t prev_of_head = 0u;
        pymergetic_rxf_intrinsic_core_word_get(
            band + e1.impl_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV,
            &prev_of_head
        );
        (void)prev_of_head;
        uint64_t head_prev = 0u;
        pymergetic_rxf_intrinsic_core_word_get(
            band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, &head_prev
        );
        check_eq_u64(head_prev, 2u, "edition: head stays the oldest");
        /* e1.next == e2 */
        uint64_t e1_next = 0u;
        pymergetic_rxf_intrinsic_core_word_get(
            band + e1.impl_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, &e1_next
        );
        check_eq_u64(e1_next, 3u, "edition: the first's next is the second");
        /* head(e1).prev == e2 — the newest is one step back */
        uint64_t e1_prev = 0u;
        pymergetic_rxf_intrinsic_core_word_get(
            band + e1.impl_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, &e1_prev
        );
        check_eq_u64(e1_prev, 3u, "edition: the newest is one step back from head");
        uint64_t count = 0u;
        pymergetic_rxf_intrinsic_core_word_get(
            band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, &count
        );
        check_eq_u64(count, 2u, "edition: the Face counts two");
    }

    /* ---- current_move to the second; release the first ---- */
    check(pymergetic_rxf_intrinsic_edition_move(band, sizeof(band), 1u, 3u) == 0,
          "move: current names the second Impl");
    check(pymergetic_rxf_intrinsic_edition_release(band, sizeof(band), 2u) == 0,
          "release: the old Impl unhooks (reverse 0, not current)");
    {
        uint64_t count = 0u;
        pymergetic_rxf_intrinsic_core_word_get(
            band + face_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, &count
        );
        check_eq_u64(count, 1u, "release: the Face counts one again");
        /* the ring closed over the hole */
        uint64_t e2_prev = 0u;
        pymergetic_rxf_intrinsic_core_word_get(
            band + e2.impl_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, &e2_prev
        );
        check_eq_u64(e2_prev, 3u, "release: the ring closed on itself");
    }
    /* refused: the live edition never releases */
    check(pymergetic_rxf_intrinsic_edition_release(band, sizeof(band), 3u) == -1,
          "release: the live Impl stays");
    /* the released Impl unhooked from the ring; its pair stays
     * until compaction (round 1's law) — the move law is the bind
     * check: an Impl of ANOTHER Face is refused. (Impl 0 is the
     * root — a border, not an edition of Face 1.) */
    check(pymergetic_rxf_intrinsic_edition_move(band, sizeof(band), 1u, 0u) == -1,
          "move: the root is not an edition of this Face: refused");

    /* ---- run.make / park / resume / grow ---- */
    pymergetic_rxf_intrinsic_run_made_t run1;
    check(
        pymergetic_rxf_intrinsic_run_make(band, sizeof(band), &frontier, e2.impl_id, 64u, &run1) == 0,
        "run: the run lands (64 bytes of stack)"
    );
    check_eq_u64(run1.run_id, 4u, "run: the mint named it 4");
    {
        /* the continuation starts empty (a fresh call) */
        uint64_t cont = pymergetic_rxf_intrinsic_core_word_read(
            band + run1.run_off + run1.stack_off, 8u
        );
        check_eq_u64(cont, 0u, "run: the continuation starts empty");
    }
    /* park: write the continuation, drop the pin. The law of
     * use.md: a pin that is not there is not unpinned — the
     * honest proof pins first (a call in flight), park drops it. */
    {
        uint64_t pin = 0u;
        check(pymergetic_rxf_intrinsic_core_call_pin(band, sizeof(band), e2.impl_id, &pin) == 0,
              "park: the call pins its binary (use.count 1)");
        check_eq_u64(pin, 1u, "park: the pin is 1");
        uint64_t count = 0u;
        check(pymergetic_rxf_intrinsic_run_park(band, sizeof(band), run1.run_id, e2.impl_id, 24u, &count)
                  == 0,
              "park: drops the in-flight pin");
        check_eq_u64(count, 0u, "park: the use count is 0 again");
        uint64_t cont = pymergetic_rxf_intrinsic_core_word_read(
            band + run1.run_off + run1.stack_off, 8u
        );
        check_eq_u64(cont, 24u, "park: the continuation is a payload offset");
    }
    {
        /* resume: the continuation answers, the pin rises */
        size_t cont = 0u;
        uint64_t count = 0u;
        check(
            pymergetic_rxf_intrinsic_run_resume(band, sizeof(band), run1.run_id, e2.impl_id, &cont, &count)
                == 0,
            "resume: the ordinary call"
        );
        check_eq_u64((uint64_t)cont, 24u, "resume: the entry reads the continuation");
        check_eq_u64(count, 1u, "resume: the pin rises");
    }
    {
        /* grow: the stack doubles, the frames copy, the id stays */
        pymergetic_rxf_intrinsic_run_made_t grown;
        check(
            pymergetic_rxf_intrinsic_run_grow(band, sizeof(band), &frontier, run1.run_id, 128u,
                                               &grown)
                == 0,
            "grow: the run is made anew (128 bytes)"
        );
        check_eq_u64(grown.run_id, run1.run_id, "grow: the id stays (the index keeps its pair)");
        uint64_t cont = pymergetic_rxf_intrinsic_core_word_read(
            band + grown.run_off + grown.stack_off, 8u
        );
        check_eq_u64(cont, 24u, "grow: the frames (and the continuation) copied");
    }

    /* ---- alloc.of: the weight arithmetic (round S3: an object
     * lands in the section of the NEXT HEAVIER border — the
     * border that opens it; of(200) = 208 stdlib; round W1
     * joins the bootstrap border: of(230) = 240 — the boot
     * chain's section between root and core; round S4 joins the
     * closing border: of(0) = 0 — the floor, the closing border
     * names itself and opens no section; every positive weight
     * at or below temp's border lands in temp) ---- */
    check_eq_u64(pymergetic_rxf_intrinsic_alloc_of(255u), 255u, "of: root");
    check_eq_u64(pymergetic_rxf_intrinsic_alloc_of(256u), 255u, "of: heavier than root is root's");
    check_eq_u64(pymergetic_rxf_intrinsic_alloc_of(250u), 255u, "of: 250 lands in root");
    check_eq_u64(pymergetic_rxf_intrinsic_alloc_of(240u), 240u, "of: the bootstrap border's own weight (round W1)");
    check_eq_u64(pymergetic_rxf_intrinsic_alloc_of(230u), 240u, "of: 230 lands in bootstrap (round W1)");
    check_eq_u64(pymergetic_rxf_intrinsic_alloc_of(225u), 240u, "of: 225 lands in bootstrap (round W1)");
    check_eq_u64(pymergetic_rxf_intrinsic_alloc_of(224u), 224u, "of: the core border's own weight");
    check_eq_u64(pymergetic_rxf_intrinsic_alloc_of(200u), 208u, "of: 200 lands in stdlib (round S3)");
    check_eq_u64(pymergetic_rxf_intrinsic_alloc_of(208u), 208u, "of: the stdlib border's own weight");
    check_eq_u64(pymergetic_rxf_intrinsic_alloc_of(190u), 192u, "of: 190 lands in driver");
    check_eq_u64(pymergetic_rxf_intrinsic_alloc_of(180u), 184u, "of: 180 lands in os");
    check_eq_u64(pymergetic_rxf_intrinsic_alloc_of(176u), 176u, "of: the original border's own weight");
    check_eq_u64(pymergetic_rxf_intrinsic_alloc_of(150u), 176u, "of: 150 lands in original");
    check_eq_u64(pymergetic_rxf_intrinsic_alloc_of(100u), 144u, "of: 100 lands in state");
    check_eq_u64(pymergetic_rxf_intrinsic_alloc_of(81u), 144u, "of: 81 lands in state");
    check_eq_u64(pymergetic_rxf_intrinsic_alloc_of(80u), 80u, "of: the temp border's own weight");
    check_eq_u64(pymergetic_rxf_intrinsic_alloc_of(50u), 80u, "of: a positive weight below temp lands in temp");
    check_eq_u64(pymergetic_rxf_intrinsic_alloc_of(1u), 80u, "of: 1 lands in temp, never behind the closing border");
    check_eq_u64(pymergetic_rxf_intrinsic_alloc_of(0u), 0u, "of: the closing border names itself — the floor (round S4)");

    /* ---- alloc.make: the hole search ---- */
    {
        /* the band: root, face, e1, e2, runs... find a hole: none
         * fits between (all objects touch); the answer is the
         * frontier. Then: a hole exists — write an object with a
         * gap (band.write leaves one by hand: skip 64 bytes). */
        size_t off = 0u;
        check(
            pymergetic_rxf_intrinsic_alloc_make(band, sizeof(band), 0u, frontier, 16u, &off) == 0,
            "alloc: the search runs"
        );
        check_eq_u64((uint64_t)off, (uint64_t)frontier,
                     "alloc: no hole fits, the frontier answers");

        /* make a real gap: an object, 64 skipped bytes, the next object.
         * The trash behind an object counts as part of it (no hole
         * there); the hole is the GAP BETWEEN objects. */
        pymergetic_rxf_intrinsic_core_make_t spec;
        memset(&spec, 0, sizeof(spec));
        spec.len.payload_short = 1u;
        spec.len.payload_bytes = 8u;
        spec.words[0] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 99u};
        spec.nwords = 1u;
        uint8_t obj[256];
        size_t obj_len = 0u;
        pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
        pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
        size_t first_off = 0u;
        pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, obj, obj_len,
                                            &first_off);
        size_t hole = frontier;      /* the gap starts at the first's end */
        frontier += 64u;             /* the skipped bytes: the hole */
        size_t second_off = 0u;
        pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, obj, obj_len,
                                            &second_off);
        size_t found = 0u;
        check(
            pymergetic_rxf_intrinsic_alloc_make(band, sizeof(band), 0u, frontier, 16u, &found) == 0,
            "alloc: the search finds the gap"
        );
        check_eq_u64((uint64_t)found, (uint64_t)hole,
                     "alloc: the first fit is the gap between the objects");
    }

    /* ---- alloc.compact: pull the range together ---- */
    {
        /* a small fresh band with two objects and a gap */
        static uint8_t small[512];
        memset(small, 0, sizeof(small));
        size_t f2 = build_root(small, sizeof(small), 1u);
        /* two objects with a 64-byte GAP between them (the trash
         * inside an object is not a hole — the gap between objects
         * is what compaction closes) */
        pymergetic_rxf_intrinsic_core_make_t spec;
        memset(&spec, 0, sizeof(spec));
        spec.len.payload_short = 1u;
        spec.len.payload_bytes = 8u;
        spec.words[0] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 5u};
        spec.nwords = 1u;
        uint8_t obj[256];
        size_t obj_len = 0u;
        pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
        pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
        size_t obj_off = 0u;
        pymergetic_rxf_intrinsic_band_write(small, sizeof(small), &f2, obj, obj_len, &obj_off);
        size_t first_end = obj_off + obj_len;
        f2 += 64u; /* the gap */
        size_t obj_off2 = 0u;
        pymergetic_rxf_intrinsic_band_write(small, sizeof(small), &f2, obj, obj_len, &obj_off2);

        /* compact the whole range: the gap closes, the second object
         * moves down to the first's end */
        size_t new_frontier = 0u;
        check(
            pymergetic_rxf_intrinsic_alloc_compact(small, sizeof(small), 0u, f2, &new_frontier)
                == 0,
            "compact: the range pulls together"
        );
        check_eq_u64((uint64_t)new_frontier, (uint64_t)(first_end + obj_len),
                     "compact: the gap closed (root + the two objects touch)");
    }

    /* ---- compress: the LZ4 round trip ---- */
    {
        static const uint8_t text[] =
            "rxf rxf rxf the band is the law the band is the law the band is the law";
        uint8_t sealed[512];
        size_t sealed_len = 0u;
        check(
            pymergetic_rxf_intrinsic_compress_pack(text, sizeof(text) - 1u, sealed, sizeof(sealed),
                                                    &sealed_len)
                == 0,
            "compress: the bytes seal"
        );
        check(sealed_len < sizeof(text) - 1u, "compress: repeated text shrinks");
        uint8_t back[512];
        size_t back_len = sizeof(back);
        check(
            pymergetic_rxf_intrinsic_compress_unpack(sealed, sealed_len, back, &back_len) == 0,
            "compress: the seal opens"
        );
        check_eq_u64((uint64_t)back_len, (uint64_t)(sizeof(text) - 1u),
                     "compress: the original length answers");
        check(memcmp(back, text, sizeof(text) - 1u) == 0, "compress: the bytes round-trip");

        /* the seal names the law: a wrong seal is refused */
        sealed[0] = 'x';
        size_t bl = sizeof(back);
        check(
            pymergetic_rxf_intrinsic_compress_unpack(sealed, sealed_len, back, &bl) == -1,
            "compress: a wrong seal is refused"
        );
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("living band: all samples pass\n");
    return 0;
}
