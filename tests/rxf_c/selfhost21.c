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
 * Built and run by tests/test_rxf_selfhost21_c.py in C11 and C++20.
 */

#include "pymergetic/rxf/intrinsic/band/open.h"
#include "pymergetic/rxf/intrinsic/band/save.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/intrinsic/core/find.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/flow/__init__.h"
#include "pymergetic/rxf/intrinsic/flow/run.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/types/object.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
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

/* the payload start of the object at off (the derived place) */
static size_t payload_at(const uint8_t *band, size_t off) {
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + off, &lay) != 0) {
        return 0u;
    }
    return off + lay.payload_off;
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
     * 511 of rounds S4/P2A — round 21's family joins (4258) */
    pymergetic_rxf_intrinsic_band_opened_t opened;
    check(
        pymergetic_rxf_intrinsic_band_open(band, band_len, &opened) == 0,
        "open: the seed band opens"
    );
    check_eq_u64(opened.world_mint, 4258u, "open: world.mint names the round-21 census");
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

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("selfhost21: all samples pass\n");
    return 0;
}
