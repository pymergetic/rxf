/* The bootstrap against the docs: the whole chain.
 *
 * loader bytes → unpack → setup → init → the band lives
 * (docs/specs/architecture/intrinsics.md — Bootstrap & band
 * build). The test builds a small band (make/write from Stage 3),
 * lays loader bytes in front of it (pack — the image ships as
 * [seat][band]), finds the band inside the image (unpack — the
 * scan of the package face), makes the band usable (setup) and
 * hands off (init — the bind of pymergetic.rxf.intrinsic.init,
 * pinned once). Built and run by tests/test_rxf_bootstrap.py in
 * C11 and C++20.
 */

#include "pymergetic/rxf/intrinsic/band/__init__.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/bootstrap/__init__.h"
#include "pymergetic/rxf/intrinsic/bootstrap/pack.h"
#include "pymergetic/rxf/intrinsic/bootstrap/setup.h"
#include "pymergetic/rxf/intrinsic/bootstrap/unpack.h"
#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/call.h"
#include "pymergetic/rxf/intrinsic/core/init.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/types/object.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>

/* the seat unit's source: the test hands pack_seated the same bytes
 * the band's source object carries in the real law (round 9: pack
 * never reads the filesystem — the caller feeds it) */
#define SRC_SEAT_PATH "src/pymergetic/rxf/intrinsic/bootstrap/seat.c"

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

/* the root: identity, index (room 8), bag, border, world, magic */
static void build_root(pymergetic_rxf_intrinsic_core_make_t *spec) {
    memset(spec, 0, sizeof(*spec));
    spec->len.face_is_set = 1;
    spec->len.type_face = 12u;
    spec->len.payload_long = 1;
    spec->len.payload_bytes = 32u * 8u;
    unsigned w = 0u;
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 0u};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, 16u};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, 0u};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 1u};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 1u};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT, 255u};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET, 0u};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT, 7u};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, 0u};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE, PYMERGETIC_RXF_INTRINSIC_BAND_MAGIC};
    spec->nwords = w;
}

/* a bag node: identity, tree bag+item+link, a name */
static void build_bag(pymergetic_rxf_intrinsic_core_make_t *spec, uint64_t me, uint64_t parent,
                      uint64_t item_prev, uint64_t item_next, uint64_t head, uint64_t count,
                      const char *name) {
    memset(spec, 0, sizeof(*spec));
    spec->len.name_len_is_set = 1;
    spec->len.name = (const uint8_t *)name;
    spec->len.name_bytes = strlen(name);
    unsigned w = 0u;
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, me};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, item_prev};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, item_next};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, parent};
    if (head != 0u || count != 0u) {
        spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, head};
        spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, count};
    }
    spec->nwords = w;
}

int main(void) {
    /* ---- build the band: root, the module tree down to the
     * init Face, its Impl, its Binary ---- */
    static uint8_t band[4096];
    memset(band, 0, sizeof(band));
    size_t frontier = 0u;
    uint8_t obj[512];
    size_t obj_len = 0u;
    size_t off = 0u;

    pymergetic_rxf_intrinsic_core_make_t spec;
    build_root(&spec);
    pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
    pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
    pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, obj, obj_len, &off);

    /* pymergetic: id 1, head 2, count 1 */
    build_bag(&spec, 1u, 0u, 1u, 1u, 2u, 1u, "pymergetic");
    pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
    pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
    pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, obj, obj_len, &off);

    /* rxf: id 2, head 3, count 1 */
    build_bag(&spec, 2u, 1u, 2u, 2u, 3u, 1u, "rxf");
    pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
    pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
    pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, obj, obj_len, &off);

    /* intrinsic: id 3, head 4, count 1 */
    build_bag(&spec, 3u, 2u, 3u, 3u, 4u, 1u, "intrinsic");
    pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
    pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
    pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, obj, obj_len, &off);

    /* init: the Face, id 4, current → 5 (the live Impl) */
    build_bag(&spec, 4u, 3u, 4u, 4u, 0u, 0u, "init");
    spec.words[spec.nwords++] = (pymergetic_rxf_intrinsic_core_make_word_t){
        4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, 5u};
    pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
    pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
    pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, obj, obj_len, &off);

    /* the Impl: id 5, one binary pair (arch 40 → 6) */
    uint8_t bin_pairs[16];
    pymergetic_rxf_intrinsic_core_word_write(bin_pairs, 8u, 40u);
    pymergetic_rxf_intrinsic_core_word_write(bin_pairs + 8u, 8u, 6u);
    memset(&spec, 0, sizeof(spec));
    spec.words[0] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 5u};
    spec.words[1] = (pymergetic_rxf_intrinsic_core_make_word_t){7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, 1u};
    spec.nwords = 2u;
    spec.pairs = bin_pairs;
    spec.pairs_bytes = sizeof(bin_pairs);
    pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
    pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
    pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, obj, obj_len, &off);

    /* the Binary: id 6, arch 40, entry 0x2000, use.count 0 */
    memset(&spec, 0, sizeof(spec));
    spec.words[0] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 6u};
    spec.words[1] = (pymergetic_rxf_intrinsic_core_make_word_t){7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ARCH, 40u};
    spec.words[2] = (pymergetic_rxf_intrinsic_core_make_word_t){7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY, 0x2000ull};
    spec.words[3] = (pymergetic_rxf_intrinsic_core_make_word_t){7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, 0u};
    spec.nwords = 4u;
    pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
    pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
    pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, obj, obj_len, &off);

    /* ROUND S6 — THE EMIT READS THE NAME: the band carries the
     * named arch object (id 40, the seed's x86_64 word) — the
     * setup's self-build resolves the id to this object's NAME */
    memset(&spec, 0, sizeof(spec));
    spec.len.name_len_is_set = 1u;
    spec.len.name = (const uint8_t *)"x86_64";
    spec.len.name_bytes = 6u;
    spec.words[0] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 40u};
    spec.nwords = 1u;
    pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
    pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
    pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, obj, obj_len, &off);

    /* ---- setup: world.offset (where the loader put it), the
     * pairs from a walk, freeze ---- */
    check(
        pymergetic_rxf_intrinsic_bootstrap_setup(band, sizeof(band), frontier, 0x40000000ull) == 0,
        "setup: the band becomes usable"
    );

    /* ---- pack: the image ships as [seat][band] ---- */
    static uint8_t image[8192];
    memset(image, 0xAB, 64u); /* the seat bytes the loader runs */
    size_t seat_len = 64u;
    size_t band_off = 0u;
    check(
        pymergetic_rxf_intrinsic_bootstrap_pack(
            image, sizeof(image), seat_len, band, frontier, &band_off
        )
            == 0,
        "pack: the band lands behind the seat bytes"
    );
    check_eq_u64((uint64_t)band_off, 64u, "pack: the band starts at the seat's end");

    /* ---- unpack: find the band inside the loader bytes ---- */
    pymergetic_rxf_intrinsic_bootstrap_unpacked_t unpacked;
    check(
        pymergetic_rxf_intrinsic_bootstrap_unpack(image, sizeof(image), &unpacked) == 0,
        "unpack: the scan finds the band"
    );
    check_eq_u64((uint64_t)unpacked.band_off, 64u, "unpack: the band offset");
    check_eq_u64(unpacked.opened.world_offset, 0x40000000ull, "unpack: world.offset");
    check_eq_u64(unpacked.opened.world_size, (uint64_t)frontier, "unpack: world.size is the frontier");

    /* refused: an image with no band in it */
    {
        static uint8_t noise[256];
        memset(noise, 0xAB, sizeof(noise));
        pymergetic_rxf_intrinsic_bootstrap_unpacked_t none;
        check(
            pymergetic_rxf_intrinsic_bootstrap_unpack(noise, sizeof(noise), &none) == -1,
            "unpack: noise is refused"
        );
    }

    /* ---- init: the hand-off on the unpacked band ---- */
    pymergetic_rxf_intrinsic_core_call_t bind;
    uint64_t pin = 0u;
    uint8_t *live = image + unpacked.band_off;
    check(
        pymergetic_rxf_intrinsic_core_init(live, (uint64_t)frontier, 40u, &bind, &pin) == 0,
        "init: the hand-off binds pymergetic.rxf.intrinsic.init"
    );
    check_eq_u64(bind.impl_id, 5u, "init: current names Impl 5");
    check_eq_u64(bind.binary_id, 6u, "init: the pair names Binary 6");
    check_eq_u64(bind.entry, 0x2000ull, "init: the entry word");
    check_eq_u64(pin, 1u, "init: pinned once, never unpinned");

    /* the pin holds: a second init pins again (2 holders — the
     * count is not exclusive, use.md) */
    uint64_t pin2 = 0u;
    check(
        pymergetic_rxf_intrinsic_core_init(live, (uint64_t)frontier, 40u, &bind, &pin2) == 0,
        "init: a second seat hands off too"
    );
    check_eq_u64(pin2, 2u, "init: two holders, the count is not exclusive");

    /* refused: an arch the Impl holds no binary for */
    pymergetic_rxf_intrinsic_core_call_t bad;
    uint64_t bad_pin = 0u;
    check(
        pymergetic_rxf_intrinsic_core_init(live, (uint64_t)frontier, 41u, &bad, &bad_pin) == -1,
        "init: an arch without a binary is refused"
    );

    /* ---- the self-build: setup_arch compiles the floor's sources ----
     *
     * A fresh band that ships a subset source: the Impl names its
     * Source through code.source.text; setup_arch reads the unit,
     * compiles it for x86_64, lays the Binary, rewrites the pair —
     * and the emitted bytes run: (3+4)*2 answers 14. */
    {
        static uint8_t sb_band[8192];
        memset(sb_band, 0, sizeof(sb_band));
        size_t sb_frontier = 0u;
        size_t sb_impl_off = 0u;

        /* the root (the same shape as above) */
        build_root(&spec);
        pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
        pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
        pymergetic_rxf_intrinsic_band_write(sb_band, sizeof(sb_band), &sb_frontier, obj, obj_len, &off);

        /* ROUND S6 — THE EMIT READS THE NAME: the band carries the
         * named arch object (id 40, the seed's x86_64 word) — the
         * self-build resolves the id to this object's NAME */
        memset(&spec, 0, sizeof(spec));
        spec.len.name_len_is_set = 1u;
        spec.len.name = (const uint8_t *)"x86_64";
        spec.len.name_bytes = 6u;
        spec.words[0] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 40u};
        spec.nwords = 1u;
        pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
        pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
        pymergetic_rxf_intrinsic_band_write(sb_band, sizeof(sb_band), &sb_frontier, obj, obj_len, &off);

        /* the Source: id 100, the unit text as the payload */
        static const char unit[] = "uint64_t f(uint64_t a, uint64_t b) { return (a + b) * 2; }";
        memset(&spec, 0, sizeof(spec));
        spec.words[0] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 100u};
        spec.nwords = 1u;
        spec.len.payload = (const uint8_t *)unit;
        spec.len.payload_bytes = sizeof(unit) - 1u;
        spec.len.payload_short = 1u;
        pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
        pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
        pymergetic_rxf_intrinsic_band_write(sb_band, sizeof(sb_band), &sb_frontier, obj, obj_len, &off);

        /* the Impl: id 101, source.text -> 100, the binary count 1
         * with the placeholder pair (the pair list is what the walk
         * sees — setup rewrites it) */
        uint8_t sb_pairs[16];
        memset(sb_pairs, 0, sizeof(sb_pairs));
        memset(&spec, 0, sizeof(spec));
        spec.words[0] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 101u};
        spec.words[1] = (pymergetic_rxf_intrinsic_core_make_word_t){7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_SOURCE_TEXT, 100u};
        spec.words[2] = (pymergetic_rxf_intrinsic_core_make_word_t){7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, 1u};
        spec.nwords = 3u;
        spec.pairs = sb_pairs;
        spec.pairs_bytes = sizeof(sb_pairs);
        pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
        pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
        sb_impl_off = sb_frontier;
        pymergetic_rxf_intrinsic_band_write(sb_band, sizeof(sb_band), &sb_frontier, obj, obj_len, &off);

        /* setup_arch: the self-build */
        uint64_t compiled = 0u;
        check(
            pymergetic_rxf_intrinsic_bootstrap_setup_arch(
                sb_band, sizeof(sb_band), sb_frontier, 0x40000000ull, 40u, &compiled
            )
                == 0,
            "setup_arch: the self-build runs"
        );
        check_eq_u64(compiled, 1u, "setup_arch: exactly one unit compiled");

        /* the pair: the impl's words at the aligned prefix (8), three
         * words, the pair list follows — read through the layout */
        pymergetic_rxf_intrinsic_core_layout_t sb_lay;
        check(
            pymergetic_rxf_intrinsic_core_layout_read(sb_band + sb_impl_off, &sb_lay) == 0,
            "setup_arch: the impl reads back"
        );
        size_t pair_at = sb_impl_off + sb_lay.words_start + sb_lay.words_len;
        uint64_t pair_arch = pymergetic_rxf_intrinsic_core_word_read(sb_band + pair_at, 8u);
        uint64_t binary_id = pymergetic_rxf_intrinsic_core_word_read(sb_band + pair_at + 8u, 8u);
        check_eq_u64(pair_arch, 40u, "setup_arch: the pair names the arch");
        check(binary_id != 0u, "setup_arch: the pair names the binary");

        /* the binary's payload runs: mmap + call */
        size_t binary_off = 0u;
        {
            /* the save wrote world.size — the frontier AFTER the
             * self-build (the binaries landed on fresh space) */
            pymergetic_rxf_intrinsic_core_layout_t root_lay;
            check(
                pymergetic_rxf_intrinsic_core_layout_read(sb_band, &root_lay) == 0,
                "setup_arch: the root reads back"
            );
            size_t ws_place = 0u;
            check(
                pymergetic_rxf_intrinsic_core_word_place(
                    &root_lay, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, &ws_place
                )
                    == 0,
                "setup_arch: the root carries world.size"
            );
            size_t new_front =
                (size_t)pymergetic_rxf_intrinsic_core_word_read(sb_band + ws_place, 8u);
            check(new_front > sb_frontier, "setup_arch: the frontier grew with the binary");

            /* find the binary through the flat walk over the grown band */
            size_t at = 0u;
            while (at < new_front) {
                pymergetic_rxf_intrinsic_core_layout_t lay;
                if (pymergetic_rxf_intrinsic_core_layout_read(sb_band + at, &lay) != 0) {
                    break;
                }
                uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&lay.header, 2u);
                if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME) != 0u) {
                    size_t place = 0u;
                    if (pymergetic_rxf_intrinsic_core_word_place(
                            &lay, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &place
                        )
                        == 0) {
                        uint64_t id = pymergetic_rxf_intrinsic_core_word_read(
                            sb_band + at + place, 8u
                        );
                        if (id == binary_id) {
                            binary_off = at;
                            break;
                        }
                    }
                }
                at += lay.total_len;
            }
        }
        check(binary_off != 0u, "setup_arch: the binary is in the band");
        pymergetic_rxf_intrinsic_core_layout_t bin_lay;
        check(
            pymergetic_rxf_intrinsic_core_layout_read(sb_band + binary_off, &bin_lay) == 0,
            "setup_arch: the binary reads back"
        );
        const uint8_t *code = sb_band + binary_off + bin_lay.payload_off;
        check(code[0] == 0x55u, "setup_arch: the payload opens with push rbp");

        void *page = mmap(NULL, 4096, PROT_READ | PROT_WRITE | PROT_EXEC,
                          MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        check(page != MAP_FAILED, "setup_arch: the page maps");
        if (page != MAP_FAILED) {
            memcpy(page, code, bin_lay.payload_bytes);
            union {
                void *data;
                uint64_t (*fn)(uint64_t, uint64_t);
            } cast;
            cast.data = page;
            check_eq_u64(cast.fn(3, 4), 14u, "setup_arch: (3+4)*2 answers 14");
            check_eq_u64(cast.fn(10, 20), 60u, "setup_arch: (10+20)*2 answers 60");
            munmap(page, 4096);
        }
    }

    /* ---- pack_seated (round 9): the image builds its own loader ----
     *
     * intrinsics.md — The loader is a band citizen: "The right stub
     * for the target." pack_seated takes the seat unit's source TEXT
     * (the band ships it as a source object; pack never reads the
     * filesystem), cross-emits it for the target arch through the
     * floor's own compiler and lays [seat of the target][band]. The
     * proof: the emitted seat bytes, executed from the image, find
     * the band INSIDE the seated image at the packed offset. */
    {
        /* the seat's own source: the file's text rides the band in the
         * real law; here the test hands it the same bytes a source
         * object would carry — read once, from the checked-in unit */
        FILE *sf = fopen(SRC_SEAT_PATH, "rb");
        check(sf != NULL, "pack_seated: the seat source opens");
        if (sf != NULL) {
            static uint8_t seat_text[16384];
            size_t seat_text_len = fread(seat_text, 1, sizeof(seat_text) - 1u, sf);
            fclose(sf);

            /* a fresh band (the same chain as above) */
            static uint8_t ps_band[4096];
            memset(ps_band, 0, sizeof(ps_band));
            size_t ps_frontier = 0u;
            build_root(&spec);
            pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
            pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
            pymergetic_rxf_intrinsic_band_write(ps_band, sizeof(ps_band), &ps_frontier, obj, obj_len, &off);
            /* ROUND S6 — THE EMIT READS THE NAME: the band carries
             * the named arch objects (the seed's words) — the
             * pack_seated cross-emit resolves each id to its
             * object's NAME */
            {
                static const struct {
                    uint64_t me;
                    const char *name;
                } archs[2] = {
                    {40u, "x86_64"},
                    {41u, "aarch64"},
                };
                for (unsigned arch_i = 0u; arch_i < 2u; ++arch_i) {
                    memset(&spec, 0, sizeof(spec));
                    spec.len.name_len_is_set = 1u;
                    spec.len.name = (const uint8_t *)archs[arch_i].name;
                    spec.len.name_bytes = strlen(archs[arch_i].name);
                    spec.words[0] = (pymergetic_rxf_intrinsic_core_make_word_t){
                        2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, archs[arch_i].me};
                    spec.nwords = 1u;
                    pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
                    pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
                    pymergetic_rxf_intrinsic_band_write(ps_band, sizeof(ps_band), &ps_frontier, obj, obj_len, &off);
                }
            }
            for (unsigned node_i = 0u; node_i < 4u; ++node_i) {
                static const struct {
                    uint64_t me, parent, head, count;
                    const char *name;
                } nodes[4] = {
                    {1u, 0u, 2u, 1u, "pymergetic"},
                    {2u, 1u, 3u, 1u, "rxf"},
                    {3u, 2u, 4u, 1u, "intrinsic"},
                    {4u, 3u, 0u, 0u, "init"},
                };
                build_bag(&spec, nodes[node_i].me, nodes[node_i].parent,
                          nodes[node_i].me, nodes[node_i].me, nodes[node_i].head,
                          nodes[node_i].count, nodes[node_i].name);
                if (node_i == 3u) {
                    spec.words[spec.nwords++] =
                        (pymergetic_rxf_intrinsic_core_make_word_t){
                            4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, 5u};
                }
                pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
                pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
                pymergetic_rxf_intrinsic_band_write(ps_band, sizeof(ps_band), &ps_frontier, obj, obj_len, &off);
            }
            /* the Impl and its Binary (the same shapes as above) */
            {
                uint8_t ps_pairs[16];
                pymergetic_rxf_intrinsic_core_word_write(ps_pairs, 8u, 40u);
                pymergetic_rxf_intrinsic_core_word_write(ps_pairs + 8u, 8u, 6u);
                memset(&spec, 0, sizeof(spec));
                spec.words[0] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 5u};
                spec.words[1] = (pymergetic_rxf_intrinsic_core_make_word_t){7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, 1u};
                spec.nwords = 2u;
                spec.pairs = ps_pairs;
                spec.pairs_bytes = sizeof(ps_pairs);
                pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
                pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
                pymergetic_rxf_intrinsic_band_write(ps_band, sizeof(ps_band), &ps_frontier, obj, obj_len, &off);
            }
            {
                memset(&spec, 0, sizeof(spec));
                spec.words[0] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 6u};
                spec.words[1] = (pymergetic_rxf_intrinsic_core_make_word_t){7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ARCH, 40u};
                spec.words[2] = (pymergetic_rxf_intrinsic_core_make_word_t){7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY, 0x2000ull};
                spec.words[3] = (pymergetic_rxf_intrinsic_core_make_word_t){7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, 0u};
                spec.nwords = 4u;
                pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len);
                pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj));
                pymergetic_rxf_intrinsic_band_write(ps_band, sizeof(ps_band), &ps_frontier, obj, obj_len, &off);
            }
            check(
                pymergetic_rxf_intrinsic_bootstrap_setup(
                    ps_band, sizeof(ps_band), ps_frontier, 0x40000000ull
                )
                    == 0,
                "pack_seated: the band becomes usable"
            );

            /* pack_seated: emit the seat for x86_64, lay [seat][band] */
            static uint8_t ps_image[16384];
            memset(ps_image, 0, sizeof(ps_image));
            size_t ps_band_off = 0u;
            check(
                pymergetic_rxf_intrinsic_bootstrap_pack_seated(
                    ps_image, sizeof(ps_image), ps_band, ps_frontier,
                    seat_text, seat_text_len,
                    40u, &ps_band_off
                )
                    == 0,
                "pack_seated: the seated image lays"
            );

            /* the emitted seat: the same bytes a plain parse+emit makes —
             * the proof names what sits in front */
            pymergetic_rxf_intrinsic_compiler_function_t seat_fn;
            check(
                pymergetic_rxf_intrinsic_compiler_parse(seat_text, seat_text_len, &seat_fn)
                    == 0,
                "pack_seated: the seat parses"
            );
            pymergetic_rxf_intrinsic_compiler_emitted_t seat_em;
            check(
                pymergetic_rxf_intrinsic_compiler_emit(
                    PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64, &seat_fn, 0, 0, 0, 0, 0, &seat_em
                )
                    == 0,
                "pack_seated: the seat emits"
            );
            check(seat_em.code_len > 1000u, "pack_seated: the seat is real bytes");
            check(
                memcmp(ps_image, seat_em.code, seat_em.code_len) == 0,
                "pack_seated: the image opens with the emitted seat"
            );
            check(ps_band_off == pymergetic_rxf_intrinsic_core_align_up(seat_em.code_len),
                  "pack_seated: the band lands behind the padded seat");

            /* EXECUTE the seat from the image: the loader's own bytes,
             * mmap'd, find the band INSIDE the seated image */
            void *seat_page = mmap(NULL, 8192, PROT_READ | PROT_WRITE | PROT_EXEC,
                                   MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
            check(seat_page != MAP_FAILED, "pack_seated: the seat page maps");
            if (seat_page != MAP_FAILED) {
                memcpy(seat_page, ps_image, ps_band_off);
                union {
                    void *data;
                    int (*fn)(const uint8_t *, size_t, size_t *);
                } cast;
                cast.data = seat_page;
                size_t found_off = 0u;
                int found_rc = cast.fn(ps_image, sizeof(ps_image), &found_off);
                check(found_rc == 0, "pack_seated: the executed seat answers the find");
                check_eq_u64((uint64_t)found_off, (uint64_t)ps_band_off,
                             "pack_seated: the seat finds the band at the packed offset");
                munmap(seat_page, 8192);
            }

            /* the cross-emit for aarch64: the right stub for the target —
             * the bytes in front are aarch64 words (the disassembly law:
             * whole 4-byte words, and the band lands behind them) */
            static uint8_t arm_image[16384];
            memset(arm_image, 0, sizeof(arm_image));
            size_t arm_band_off = 0u;
            check(
                pymergetic_rxf_intrinsic_bootstrap_pack_seated(
                    arm_image, sizeof(arm_image), ps_band, ps_frontier,
                    seat_text, seat_text_len,
                    41u, &arm_band_off
                )
                    == 0,
                "pack_seated: the aarch64 seated image lays"
            );
            pymergetic_rxf_intrinsic_compiler_emitted_t arm_em;
            check(
                pymergetic_rxf_intrinsic_compiler_emit(
                    PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_AARCH64, &seat_fn, 0, 0, 0, 0, 0, &arm_em
                )
                    == 0,
                "pack_seated: the seat cross-emits for aarch64"
            );
            check(arm_em.code_len % 4u == 0u, "pack_seated: the aarch64 seat is whole words");
            check(memcmp(arm_image, arm_em.code, arm_em.code_len) == 0,
                  "pack_seated: the aarch64 image opens with the target's seat");
            check_eq_u64((uint64_t)arm_band_off,
                         (uint64_t)pymergetic_rxf_intrinsic_core_align_up(arm_em.code_len),
                         "pack_seated: the band lands behind the aarch64 seat");
            check(
                memcmp(arm_image + arm_band_off, ps_band, ps_frontier) == 0,
                "pack_seated: the band rides behind the aarch64 seat"
            );

            /* the refusals: a bad text, an unknown arch, a missing room */
            check(
                pymergetic_rxf_intrinsic_bootstrap_pack_seated(
                    ps_image, sizeof(ps_image), ps_band, ps_frontier,
                    (const uint8_t *)"not a unit", 10u,
                    40u, &ps_band_off
                )
                    != 0,
                "pack_seated: a text that does not parse is refused"
            );
            check(
                pymergetic_rxf_intrinsic_bootstrap_pack_seated(
                    ps_image, sizeof(ps_image), ps_band, ps_frontier,
                    seat_text, seat_text_len, 99u, &ps_band_off
                )
                    != 0,
                "pack_seated: an unknown arch is refused"
            );
            check(
                pymergetic_rxf_intrinsic_bootstrap_pack_seated(
                    ps_image, 64u, ps_band, ps_frontier,
                    seat_text, seat_text_len,
                    40u, &ps_band_off
                )
                    != 0,
                "pack_seated: the missing room is refused"
            );
        }
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("bootstrap: all samples pass\n");
    return 0;
}
