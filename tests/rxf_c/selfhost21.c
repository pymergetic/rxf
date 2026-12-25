/* Round 21 — THE SEED WIRING on the C seats (rung 7, the selfhost
 * ladder's last step): the seed band CARRIES the translator — the
 * python seat's builder lowered the three .rx texts through the
 * floor door at build time, and the band it answers carries the
 * family (the def Faces + Impls whose payloads ARE the step
 * streams, the frames under them).
 *
 * THE PROOF (the mirror of tests/test_rxf_seed_band.py's r21 pins,
 * read from the C seat): the driver hands this binary the seed
 * band FILE; the seat opens it (band.open), finds the selfhost
 * tree through the name walk (pymergetic.rxf.selfhost.lower),
 * resolves pow256's Face by name, binds the param frame (i = 3),
 * and RUNS the def through flow.run_of — the runner walks the
 * step stream the build laid, no C door lowers anything here.
 * pow256(3) answers 256^3: the seed band translates from within,
 * on the strict C11/C++20 seats.
 *
 * ROUND LX — THE LAY DOORS' OWN BINARIES, the C seat's mirror of
 * tests/test_rxf_selfhost20.py's no-re-point proof: the seed tree
 * carries the lay doors (index.mint_pool/fill/take Faces + Impls,
 * ids 518-538), band.write's Impl rides a REAL x86_64 binary (the
 * subset unit the seed build compiled — the prologue opens the
 * payload), and the composed writer's CALL steps name the DOORS'
 * OWN FACE IDS (no stub defs, no re-point). The seat's stand-in
 * resolves the door Impls through the band's own words and answers
 * through the REAL C doors (mint_pool) and the door's REAL BINARY
 * (write — mmap, the executable page, the pin law on the Binary's
 * code.use.count); the run lays real objects at the drawn ids. THE
 * CENSUS pins the IN shape (8212 — the bases grammar grew the sources (CX, then IN);
 * joined).
 *
 * Built and run by tests/test_rxf_selfhost21_c.py in C11 and C++20.
 */

#include "pymergetic/rxf/intrinsic/band/open.h"
#include "pymergetic/rxf/intrinsic/band/save.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/intrinsic/core/find.h"
#include "pymergetic/rxf/intrinsic/core/len_get.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/flow/__init__.h"
#include "pymergetic/rxf/intrinsic/flow/run.h"
#include "pymergetic/rxf/intrinsic/index/fill.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/intrinsic/index/mint_pool.h"
#include "pymergetic/rxf/intrinsic/index/next.h"
#include "pymergetic/rxf/intrinsic/index/take.h"
#include "pymergetic/rxf/types/object.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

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

/* the payload start of the object at off (the derived place) */
static size_t payload_at(const uint8_t *band, size_t off) {
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + off, &lay) != 0) {
        return 0u;
    }
    return off + lay.payload_off;
}

/* ------------------------------------------------------------------
 * ROUND LX — the stand-in's own room (the single-threaded seat's
 * statics; the thread law: a seat process runs one band): the
 * door Face ids, the Binary's place, the frontier. The stand-in
 * resolves the doors through the band's own words — mint_pool
 * answers through the REAL C door, write through the door's REAL
 * BINARY (the executable page, the door's own C ABI, the pin law
 * +1/-1 on the Binary's code.use.count). NO RE-POINT: nothing
 * here moves a version.face.current word.
 * ------------------------------------------------------------------ */
static uint8_t *g_band;
static size_t g_band_len;
static uint64_t g_mp_face;   /* mint_pool's Face id */
static uint64_t g_wr_face;   /* write's Face id */
static uint64_t g_bin_id;    /* write's x86_64 Binary id */
static size_t g_bin_off;     /* its band offset */
static size_t g_frontier;    /* the lay frontier (0: read world.size lazy) */

/* the value law: a variable IS an object — the word rides the
 * payload of the object the argv names */
static uint64_t lx_word_of(uint64_t obj_id) {
    size_t off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(g_band, g_band_len, obj_id, &off) != 0) {
        return 0u;
    }
    size_t at = payload_at(g_band, off);
    return pymergetic_rxf_intrinsic_core_word_read(g_band + at, 8u);
}

/* the pin: code.use.count +delta on the Binary (the word_set door) */
static void lx_pin(int64_t delta) {
    uint64_t use = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            g_band + g_bin_off, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &use
        )
        != 0) {
        return;
    }
    if (delta >= 0) {
        use += (uint64_t)delta;
    } else {
        use = (use > (uint64_t)(-delta)) ? use - (uint64_t)(-delta) : 0u;
    }
    (void)pymergetic_rxf_intrinsic_core_word_set(
        g_band + g_bin_off, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, use
    );
}

/* THE LX STAND-IN (answer_for): the writer's CALL steps name the
 * doors' own Face ids; the runner's live bind and operator paths
 * refuse them (no stream, no op slot), the calls land here. */
static uint64_t lx_answer(uint64_t target, const uint64_t *args, unsigned argc, void *ctx) {
    (void)argc;
    (void)ctx;
    if (target == g_mp_face) {
        uint64_t reg = lx_word_of(args[0]);
        uint64_t n = lx_word_of(args[1]);
        uint64_t drew[8];
        uint64_t take_n = (n <= 8u) ? n : 8u;
        if (take_n == 0u) {
            take_n = 1u;
        }
        if (pymergetic_rxf_intrinsic_index_mint_pool(
                g_band, g_band_len, reg, take_n, drew
            )
            != 0) {
            return 0u;
        }
        return drew[0];
    }
    if (target == g_wr_face) {
        uint64_t nid = lx_word_of(args[0]);
        uint64_t wv = lx_word_of(args[1]);
        /* the Node payload: the word rides the kind field */
        uint8_t payload[24u * 8u];
        for (size_t b = 0u; b < sizeof(payload); ++b) {
            payload[b] = 0u;
        }
        pymergetic_rxf_intrinsic_core_word_write(payload, 8u, wv);
        pymergetic_rxf_intrinsic_core_make_t spec;
        memset(&spec.len, 0, sizeof(spec.len));
        unsigned w = 0u;
        spec.words[w].caps_k = 2u;
        spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
        spec.words[w].value = nid;
        ++w;
        spec.nwords = w;
        spec.pairs = 0;
        spec.pairs_bytes = 0u;
        spec.len.payload = payload;
        spec.len.payload_bytes = sizeof(payload);
        spec.len.payload_short = 1u; /* 192 < 256: the short length field */
        uint8_t obj[512];
        size_t obj_len = 0u;
        if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0
            || obj_len > sizeof(obj)) {
            return 0u;
        }
        if (pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj)) != 0) {
            return 0u;
        }
        if (g_frontier == 0u) {
            uint64_t ws = 0u;
            (void)pymergetic_rxf_intrinsic_core_word_get(
                g_band, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, &ws
            );
            g_frontier = (size_t)ws;
        }
        /* THE PIN (+1 before the jump) */
        lx_pin(1);
        /* THE EXECUTABLE PAGE: the door's REAL binary lays the object
         * (the entry at code.binary.entry, the door's own C ABI) */
        pymergetic_rxf_intrinsic_core_layout_t blay;
        if (pymergetic_rxf_intrinsic_core_layout_read(g_band + g_bin_off, &blay) != 0) {
            lx_pin(-1);
            return 0u;
        }
        uint64_t entry = 0u;
        (void)pymergetic_rxf_intrinsic_core_word_get(
            g_band + g_bin_off, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY, &entry
        );
        void *page = mmap(0, 8192u, 7, 0x22, -1, 0);
        if (page == MAP_FAILED) {
            lx_pin(-1);
            return 0u;
        }
        size_t at = g_bin_off + blay.payload_off;
        for (uint64_t b = 0u; b < blay.payload_bytes; ++b) {
            ((uint8_t *)page)[b] = g_band[at + b];
        }
        union {
            void *data;
            int (*fn)(uint8_t *, size_t, size_t *, const uint8_t *, size_t, size_t *);
        } cast;
        cast.data = (void *)((uint8_t *)page + (size_t)entry);
        size_t out = 0u;
        int rc = cast.fn(g_band, g_band_len, &g_frontier, obj, obj_len, &out);
        munmap(page, 8192u);
        /* THE UNPIN (-1 after the jump) */
        lx_pin(-1);
        if (rc != 0) {
            return 0u;
        }
        /* THE PAIR FLIP (P2A's take law): the drawn id names the real
         * object now; the save names the laid bytes */
        if (pymergetic_rxf_intrinsic_index_take(
                g_band, g_band_len, nid, out, obj, obj_len
            )
            != 0) {
            return 0u;
        }
        (void)pymergetic_rxf_intrinsic_band_save(g_band, g_band_len, g_frontier);
        return (uint64_t)out;
    }
    return 0u;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        printf("usage: selfhost21 <seed.band>\n");
        return 2;
    }

    /* the seed band file: read whole */
    FILE *fh = fopen(argv[1], "rb");
    check(fh != 0, "the seed band file opens");
    if (fh == 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    static uint8_t band[16 * 1024 * 1024];
    size_t band_len = fread(band, 1u, sizeof(band), fh);
    fclose(fh);
    check(band_len > 0, "the seed band reads");

    /* the open answers the world words: the census grew past the
     * 511 of rounds S4/P2A — round 21's family joins (6026) */
    pymergetic_rxf_intrinsic_band_opened_t opened;
    check(
        pymergetic_rxf_intrinsic_band_open(band, band_len, &opened) == 0,
        "open: the seed band opens"
    );
    check_eq_u64(opened.world_mint, 8212u, "open: world.mint names the IN census");
    check(opened.world_size <= (uint64_t)band_len, "open: world.size holds the file");

    /* the selfhost tree resolves through the name walk: the seed
     * carries the translator's own modules (seed.md's round-21
     * tree, ids 511-517) */
    size_t lo_off = 0u;
    check(
        pymergetic_rxf_intrinsic_core_find(
            band, band_len, (const uint8_t *)"pymergetic.rxf.selfhost.lower",
            sizeof("pymergetic.rxf.selfhost.lower") - 1u, &lo_off
        ) == 0,
        "find: pymergetic.rxf.selfhost.lower resolves on the seed band"
    );
    size_t sh_off = 0u;
    check(
        pymergetic_rxf_intrinsic_core_find(
            band, band_len, (const uint8_t *)"pymergetic.rxf.selfhost",
            sizeof("pymergetic.rxf.selfhost") - 1u, &sh_off
        ) == 0,
        "find: pymergetic.rxf.selfhost resolves"
    );
    uint64_t sh_id = 0u;
    check(
        pymergetic_rxf_intrinsic_core_word_get(
            band + sh_off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &sh_id
        ) == 0,
        "the selfhost module's id reads"
    );
    check_eq_u64(sh_id, 511u, "the selfhost module's id is the round-21 pin");

    /* the Source child: the lower module's bag names the .rx text
     * (code.md's own law — the seed carries its sources) */
    {
        size_t src_off = 0u;
        check(
            pymergetic_rxf_intrinsic_core_find(
                band, band_len, (const uint8_t *)"pymergetic.rxf.selfhost.lower.source",
                sizeof("pymergetic.rxf.selfhost.lower.source") - 1u, &src_off
            ) == 0,
            "find: the lower source resolves"
        );
        uint64_t src_id = 0u;
        (void)pymergetic_rxf_intrinsic_core_word_get(
            band + src_off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &src_id
        );
        check_eq_u64(src_id, 515u, "the lower source's id is the round-21 pin");
    }

    /* pow256's Face: the module's bag walk by name (the composed
     * def the build laid — the family's own Face) */
    uint64_t pow_impl = 0u;
    {
        uint64_t lo_id = 0u;
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band + lo_off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &lo_id
            ) == 0,
            "the lower module's id reads"
        );
        size_t moff = 0u;
        check(
            pymergetic_rxf_intrinsic_index_lookup(band, band_len, lo_id, &moff) == 0,
            "lookup: the lower module resolves"
        );
        uint64_t cur = 0u;
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band + moff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &cur
            ) == 0,
            "the lower module's bag reads"
        );
        uint64_t count = 0u;
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band + moff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &count
            ) == 0,
            "the lower module's count reads"
        );
        int found = 0;
        for (uint64_t i = 0u; i < count && cur != 0u; ++i) {
            size_t coff = 0u;
            if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, cur, &coff) != 0) {
                break;
            }
            uint8_t nbuf[16];
            int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                band + coff, pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf)
            );
            if (got == 6 && strncmp("pow256", (const char *)nbuf, 6u) == 0) {
                check(
                    pymergetic_rxf_intrinsic_core_word_get(
                        band + coff, 4u,
                        PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, &pow_impl
                    ) == 0,
                    "pow256's current Impl reads"
                );
                found = 1;
                break;
            }
            if (pymergetic_rxf_intrinsic_core_word_get(
                    band + coff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur
                )
                != 0) {
                break;
            }
        }
        check(found, "pow256's composed def resolves on the seed band");
    }

    /* the composed shape (flow.md): the Impl's payload IS the step
     * stream — no code.source.text word, no binary pairs */
    {
        size_t ioff = 0u;
        check(
            pymergetic_rxf_intrinsic_index_lookup(band, band_len, pow_impl, &ioff) == 0,
            "pow256's Impl resolves"
        );
        uint64_t word = 0u;
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band + ioff, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_SOURCE_TEXT, &word
            ) != 0,
            "the composed Impl carries no code.source.text"
        );
    }

    /* bind the param frame (i = 3) and RUN — flow.run_of walks the
     * step stream the build laid: NO C DOOR LOWERS ANYTHING HERE,
     * the rung's measure (the seed band translates from within) */
    {
        size_t ioff = 0u;
        check(
            pymergetic_rxf_intrinsic_index_lookup(band, band_len, pow_impl, &ioff) == 0,
            "pow256's Impl resolves for the bind"
        );
        uint64_t cur = 0u;
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band + ioff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &cur
            ) == 0,
            "pow256's bag reads"
        );
        uint64_t count = 0u;
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band + ioff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &count
            ) == 0,
            "pow256's count reads"
        );
        int bound = 0;
        for (uint64_t i = 0u; i < count && cur != 0u; ++i) {
            size_t coff = 0u;
            if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, cur, &coff) != 0) {
                break;
            }
            uint8_t nbuf[16];
            int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                band + coff, pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf)
            );
            if (got == 1 && nbuf[0] == (uint8_t)'i') {
                size_t at = payload_at(band, coff);
                pymergetic_rxf_intrinsic_core_word_write(band + at, 8u, 3u);
                bound = 1;
                break;
            }
            if (pymergetic_rxf_intrinsic_core_word_get(
                    band + coff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur
                )
                != 0) {
                break;
            }
        }
        check(bound, "the i param frame binds (i = 3)");

        pymergetic_rxf_intrinsic_flow_ran_t ran;
        check(
            pymergetic_rxf_intrinsic_flow_run_of(
                band, band_len, pow_impl, 0, 0, 5000u, 40u, &ran
            ) == 0,
            "THE COMPOSED RUN: pow256's stream runs on the seed band"
        );
        check(ran.ended != 0, "the composed stream returns");
        check_eq_u64(ran.last_word, 16777216u, "pow256(3) answers 256^3 from the SEED band");
    }

    /* ------------------------------------------------------------------
     * ROUND LX — THE LAY DOORS' OWN BINARIES (the C seat's mirror of
     * tests/test_rxf_selfhost20.py): the doors ride the seed tree
     * (index.mint_pool/fill/take, ids 518-538), write's Impl carries
     * a REAL x86_64 binary (the prologue opens the payload), and the
     * composed writer's CALL steps name the doors' OWN Face ids —
     * the seat's stand-in resolves the door Impls through the band's
     * words and answers: mint_pool through the REAL C door, write
     * through the door's REAL BINARY (mmap, the executable page, the
     * pin law +1/-1 on the Binary's code.use.count). NO RE-POINT:
     * the seat never moves a version.face.current word.
     * ------------------------------------------------------------------ */
    {
        /* the doors resolve through the tree */
        size_t mp_off = 0u;
        check(
            pymergetic_rxf_intrinsic_core_find(
                band, band_len, (const uint8_t *)"pymergetic.rxf.intrinsic.index.mint_pool",
                sizeof("pymergetic.rxf.intrinsic.index.mint_pool") - 1u, &mp_off
            ) == 0,
            "LX: the mint_pool door resolves on the seed tree"
        );
        uint64_t mp_face = 0u;
        (void)pymergetic_rxf_intrinsic_core_word_get(
            band + mp_off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &mp_face
        );
        check_eq_u64(mp_face, 518u, "LX: mint_pool's Face id is the tree pin");

        size_t wr_off = 0u;
        check(
            pymergetic_rxf_intrinsic_core_find(
                band, band_len, (const uint8_t *)"pymergetic.rxf.intrinsic.band.write",
                sizeof("pymergetic.rxf.intrinsic.band.write") - 1u, &wr_off
            ) == 0,
            "LX: the write door resolves on the seed tree"
        );
        uint64_t wr_face = 0u;
        (void)pymergetic_rxf_intrinsic_core_word_get(
            band + wr_off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &wr_face
        );
        check_eq_u64(wr_face, 63u, "LX: write's Face id is the tree pin");

        /* write's binary is REAL machine code: the emitted prologue
         * (push rbp; mov rbp, rsp) opens the payload — the signature
         * placeholder is gone */
        uint64_t wr_impl = 0u;
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band + wr_off, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                &wr_impl
            ) == 0,
            "LX: write's current Impl reads"
        );
        size_t wioff = 0u;
        check(
            pymergetic_rxf_intrinsic_index_lookup(band, band_len, wr_impl, &wioff) == 0,
            "LX: write's Impl resolves"
        );
        /* the binary pair of the x86_64 arch (the same span walk the
         * runner spells): after the last word, behind the include ids */
        pymergetic_rxf_intrinsic_core_layout_t wlay;
        check(
            pymergetic_rxf_intrinsic_core_layout_read(band + wioff, &wlay) == 0,
            "LX: write's Impl walks"
        );
        uint64_t bcount = 0u;
        (void)pymergetic_rxf_intrinsic_core_word_get(
            band + wioff, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, &bcount
        );
        check(bcount >= 1u, "LX: write's Impl carries its binary pair");
        size_t pairs_at = wioff + wlay.words_start + wlay.words_len;
        {
            uint8_t c3 = pymergetic_rxf_intrinsic_core_caps_get(&wlay.header, 3u);
            if ((c3 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT) != 0u) {
                uint64_t n = 0u;
                (void)pymergetic_rxf_intrinsic_core_word_get(
                    band + wioff, 3u,
                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_INHERIT_BASES_COUNT, &n
                );
                pairs_at += 16u * (size_t)n;
            }
        }
        {
            uint8_t c5 = pymergetic_rxf_intrinsic_core_caps_get(&wlay.header, 5u);
            if ((c5 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT) != 0u) {
                uint64_t n = 0u;
                (void)pymergetic_rxf_intrinsic_core_word_get(
                    band + wioff, 5u,
                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT, &n
                );
                pairs_at += 16u * (size_t)n;
            }
        }
        {
            uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&wlay.header, 7u);
            if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT) != 0u) {
                uint64_t n = 0u;
                (void)pymergetic_rxf_intrinsic_core_word_get(
                    band + wioff, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_INCLUDE_COUNT, &n
                );
                pairs_at += 8u * (size_t)n;
            }
        }
        uint64_t bin_id = 0u;
        for (uint64_t i = 0u; i < bcount; ++i) {
            uint64_t arch = pymergetic_rxf_intrinsic_core_word_read(
                band + pairs_at + 16u * (size_t)i, 8u
            );
            if (arch == 40u) {
                bin_id = pymergetic_rxf_intrinsic_core_word_read(
                    band + pairs_at + 16u * (size_t)i + 8u, 8u
                );
            }
        }
        check(bin_id != 0u, "LX: the x86_64 binary pair names the Binary");
        size_t boff = 0u;
        check(
            pymergetic_rxf_intrinsic_index_lookup(band, band_len, bin_id, &boff) == 0,
            "LX: the Binary resolves"
        );
        uint64_t plen = 0u;
        check(
            pymergetic_rxf_intrinsic_core_len_get(
                band + boff, pymergetic_rxf_intrinsic_core_len_payload, &plen
            ) == 0,
            "LX: the Binary's payload length reads"
        );
        size_t pat = payload_at(band, boff);
        check(
            plen >= 4u && band[pat] == 0x55u && band[pat + 1u] == 0x48u
            && band[pat + 2u] == 0x89u && band[pat + 3u] == 0xe5u,
            "LX: write's binary opens with the emitted prologue (REAL bytes)"
        );
        uint64_t use_before = 0u;
        (void)pymergetic_rxf_intrinsic_core_word_get(
            band + boff, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &use_before
        );

        /* THE LX RUN: the composed writer lays a family through the
         * doors — a register, a small record chain (one def, two
         * mints, two steps), the writer's state, and the stand-in */
        size_t frontier = (size_t)opened.world_size;

        /* the register: mint + make + write + save + fill */
        uint64_t reg_id = 0u;
        check(
            pymergetic_rxf_intrinsic_index_mint(band, band_len, &reg_id) == 0,
            "LX: the register mints"
        );
        {
            pymergetic_rxf_intrinsic_core_make_t spec;
            memset(&spec.len, 0, sizeof(spec.len));
            unsigned w = 0u;
            spec.words[w].caps_k = 2u;
            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
            spec.words[w].value = reg_id;
            ++w;
            spec.words[w].caps_k = 4u;
            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_HEAD;
            spec.words[w].value = 0u;
            ++w;
            spec.words[w].caps_k = 4u;
            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_COUNT;
            spec.words[w].value = 0u;
            ++w;
            spec.words[w].caps_k = 5u;
            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_NEXT;
            spec.words[w].value = 0u;
            ++w;
            spec.nwords = w;
            spec.pairs = 0;
            spec.pairs_bytes = 0u;
            spec.len.payload = 0;
            spec.len.payload_bytes = 0u;
            uint8_t obj[512];
            size_t obj_len = 0u;
            check(
                pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) == 0
                && obj_len <= sizeof(obj),
                "LX: the register measures"
            );
            check(
                pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj)) == 0,
                "LX: the register makes"
            );
            size_t laid = 0u;
            check(
                pymergetic_rxf_intrinsic_band_write(
                    band, band_len, &frontier, obj, obj_len, &laid
                ) == 0,
                "LX: the register lays"
            );
        }
        check(
            pymergetic_rxf_intrinsic_band_save(band, band_len, frontier) == 0,
            "LX: the save names the register"
        );
        {
            uint64_t ws = 0u;
            (void)pymergetic_rxf_intrinsic_core_word_get(
                band, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, &ws
            );
            frontier = (size_t)ws;
        }
        check(
            pymergetic_rxf_intrinsic_index_fill(band, band_len, &frontier, reg_id, 64u) == 0,
            "LX: the register fills its series"
        );
        check(
            pymergetic_rxf_intrinsic_band_save(band, band_len, frontier) == 0,
            "LX: the save names the series"
        );
        {
            uint64_t ws = 0u;
            (void)pymergetic_rxf_intrinsic_core_word_get(
                band, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, &ws
            );
            frontier = (size_t)ws;
        }

        /* the record chain: Node-shaped payload objects (the record
         * pool's own shape — kind at word 0, next at the last word) */
        uint64_t rec_ids[5];
        {
            static const uint64_t kinds[5] = {7u, 12u, 12u, 13u, 13u};
            for (unsigned i = 0u; i < 5u; ++i) {
                uint64_t rid = 0u;
                check(
                    pymergetic_rxf_intrinsic_index_mint(band, band_len, &rid) == 0,
                    "LX: the record mints"
                );
                rec_ids[i] = rid;
                uint8_t payload[24u * 8u];
                for (size_t b = 0u; b < sizeof(payload); ++b) {
                    payload[b] = 0u;
                }
                pymergetic_rxf_intrinsic_core_word_write(payload, 8u, kinds[i]);
                uint64_t nxt = (i + 1u < 5u) ? 0u : 0u; /* patched below */
                (void)nxt;
                pymergetic_rxf_intrinsic_core_make_t spec;
                memset(&spec.len, 0, sizeof(spec.len));
                unsigned w = 0u;
                spec.words[w].caps_k = 2u;
                spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
                spec.words[w].value = rid;
                ++w;
                spec.nwords = w;
                spec.pairs = 0;
                spec.pairs_bytes = 0u;
                spec.len.payload = payload;
                spec.len.payload_bytes = sizeof(payload);
                spec.len.payload_short = 1u; /* 192 < 256: the short length field */
                uint8_t obj[512];
                size_t obj_len = 0u;
                check(
                    pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) == 0,
                    "LX: the record measures"
                );
                check(
                    pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj)) == 0,
                    "LX: the record makes"
                );
                size_t laid = 0u;
                check(
                    pymergetic_rxf_intrinsic_band_write(
                        band, band_len, &frontier, obj, obj_len, &laid
                    ) == 0,
                    "LX: the record lays"
                );
            }
            /* the save names the laid records (the pair table fills);
             * the chain links AFTER — the lookup needs the pairs */
            check(
                pymergetic_rxf_intrinsic_band_save(band, band_len, frontier) == 0,
                "LX: the save names the record chain"
            );
            /* the chain: record i's next word names record i+1 */
            for (unsigned i = 0u; i + 1u < 5u; ++i) {
                size_t roff = 0u;
                check(
                    pymergetic_rxf_intrinsic_index_lookup(
                        band, band_len, rec_ids[i], &roff
                    ) == 0,
                    "LX: the record resolves"
                );
                size_t at = payload_at(band, roff);
                pymergetic_rxf_intrinsic_core_word_write(
                    band + at + 23u * 8u, 8u, rec_ids[i + 1u]
                );
            }
        }

        /* the writer's state Node: a = the register, next = the head
         * record (the writer's own entry law) */
        uint64_t state_id = 0u;
        check(
            pymergetic_rxf_intrinsic_index_mint(band, band_len, &state_id) == 0,
            "LX: the state mints"
        );
        {
            uint8_t payload[24u * 8u];
            for (size_t b = 0u; b < sizeof(payload); ++b) {
                payload[b] = 0u;
            }
            /* a rides word 2 (the Node field index: kind,n,a,c,...) */
            pymergetic_rxf_intrinsic_core_word_write(payload + 2u * 8u, 8u, reg_id);
            /* next rides word 23 */
            pymergetic_rxf_intrinsic_core_word_write(payload + 23u * 8u, 8u, rec_ids[0]);
            pymergetic_rxf_intrinsic_core_make_t spec;
            memset(&spec.len, 0, sizeof(spec.len));
            unsigned w = 0u;
            spec.words[w].caps_k = 2u;
            spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
            spec.words[w].value = state_id;
            ++w;
            spec.nwords = w;
            spec.pairs = 0;
            spec.pairs_bytes = 0u;
            spec.len.payload = payload;
            spec.len.payload_bytes = sizeof(payload);
            spec.len.payload_short = 1u; /* 192 < 256: the short length field */
            uint8_t obj[512];
            size_t obj_len = 0u;
            check(
                pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) == 0,
                "LX: the state measures"
            );
            check(
                pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj)) == 0,
                "LX: the state makes"
            );
            size_t laid = 0u;
            check(
                pymergetic_rxf_intrinsic_band_write(
                    band, band_len, &frontier, obj, obj_len, &laid
                ) == 0,
                "LX: the state lays"
            );
        }
        check(
            pymergetic_rxf_intrinsic_band_save(band, band_len, frontier) == 0,
            "LX: the save names the state"
        );

        /* the writer's entry def: the module's Face child by name */
        size_t wmod_off = 0u;
        check(
            pymergetic_rxf_intrinsic_core_find(
                band, band_len, (const uint8_t *)"pymergetic.rxf.selfhost.writer",
                sizeof("pymergetic.rxf.selfhost.writer") - 1u, &wmod_off
            ) == 0,
            "LX: the writer module resolves"
        );
        uint64_t wmod = 0u;
        (void)pymergetic_rxf_intrinsic_core_word_get(
            band + wmod_off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &wmod
        );
        uint64_t writer_impl = 0u;
        {
            size_t moff = 0u;
            check(
                pymergetic_rxf_intrinsic_index_lookup(band, band_len, wmod, &moff) == 0,
                "LX: the writer module resolves"
            );
            uint64_t cur = 0u;
            check(
                pymergetic_rxf_intrinsic_core_word_get(
                    band + moff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &cur
                ) == 0,
                "LX: the writer bag reads"
            );
            uint64_t count = 0u;
            (void)pymergetic_rxf_intrinsic_core_word_get(
                band + moff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &count
            );
            int found = 0;
            for (uint64_t i = 0u; i < count && cur != 0u; ++i) {
                size_t coff = 0u;
                if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, cur, &coff) != 0) {
                    break;
                }
                uint8_t nbuf[16];
                int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                    band + coff, pymergetic_rxf_intrinsic_core_bytes_name, nbuf,
                    sizeof(nbuf)
                );
                if (got == 6 && strncmp("writer", (const char *)nbuf, 6u) == 0) {
                    check(
                        pymergetic_rxf_intrinsic_core_word_get(
                            band + coff, 4u,
                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                            &writer_impl
                        ) == 0,
                        "LX: the writer's current Impl reads"
                    );
                    found = 1;
                    break;
                }
                if (pymergetic_rxf_intrinsic_core_word_get(
                        band + coff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur
                    )
                    != 0) {
                    break;
                }
            }
            check(found, "LX: the writer's entry def resolves");
        }

        /* the param bind: the writer's st frame takes the state id */
        {
            size_t ioff = 0u;
            check(
                pymergetic_rxf_intrinsic_index_lookup(band, band_len, writer_impl, &ioff)
                == 0,
                "LX: the writer's Impl resolves"
            );
            uint64_t cur = 0u;
            (void)pymergetic_rxf_intrinsic_core_word_get(
                band + ioff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &cur
            );
            uint64_t count = 0u;
            (void)pymergetic_rxf_intrinsic_core_word_get(
                band + ioff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &count
            );
            int bound = 0;
            for (uint64_t i = 0u; i < count && cur != 0u; ++i) {
                size_t coff = 0u;
                if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, cur, &coff) != 0) {
                    break;
                }
                uint8_t nbuf[16];
                int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                    band + coff, pymergetic_rxf_intrinsic_core_bytes_name, nbuf,
                    sizeof(nbuf)
                );
                if (got == 2 && strncmp("st", (const char *)nbuf, 2u) == 0) {
                    size_t at = payload_at(band, coff);
                    pymergetic_rxf_intrinsic_core_word_write(band + at, 8u, state_id);
                    bound = 1;
                    break;
                }
                if (pymergetic_rxf_intrinsic_core_word_get(
                        band + coff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur
                    )
                    != 0) {
                    break;
                }
            }
            check(bound, "LX: the writer's st frame binds");
        }

        /* THE LX STAND-IN'S ROOM: wire the statics (the door Faces,
         * the Binary, the lazy frontier) and RUN — the writer's CALL
         * steps fall to lx_answer with the DOORS' OWN Face ids */
        g_band = band;
        g_band_len = band_len;
        g_mp_face = mp_face;
        g_wr_face = wr_face;
        g_bin_id = bin_id;
        g_bin_off = boff;
        g_frontier = 0u; /* the lazy mark: read world.size at the first write */

        pymergetic_rxf_intrinsic_flow_ran_t ran_lx;
        check(
            pymergetic_rxf_intrinsic_flow_run_of(
                band, band_len, writer_impl, lx_answer, 0, 2000000u, 40u, &ran_lx
            ) == 0,
            "LX: the composed writer runs through the doors"
        );
        check(ran_lx.ended != 0, "LX: the writer's walk ends");

        /* THE REGISTER DREW: the cursor moved past the head */
        {
            size_t roff = 0u;
            check(
                pymergetic_rxf_intrinsic_index_lookup(band, band_len, reg_id, &roff) == 0,
                "LX: the register resolves"
            );
            uint64_t head = 0u;
            uint64_t cursor = 0u;
            (void)pymergetic_rxf_intrinsic_core_word_get(
                band + roff, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_HOLD_INST_HEAD, &head
            );
            (void)pymergetic_rxf_intrinsic_core_word_get(
                band + roff, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_RING_INST_NEXT, &cursor
            );
            check(cursor > head, "LX: the writer drew ids through the door");
        }

        /* THE BINARY WAS CALLED: the pin law paired (+1/-1 around the
         * jump — the count returns to its before) */
        uint64_t use_after = 0u;
        (void)pymergetic_rxf_intrinsic_core_word_get(
            band + boff, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &use_after
        );
        check_eq_u64(use_after, use_before, "LX: the pin law pairs (use.count returns)");
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("selfhost21: all samples pass\n");
    return 0;
}
