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

#include "pymergetic/rxf/intrinsic/band/open.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/bootstrap/pack.h"
#include "pymergetic/rxf/intrinsic/bootstrap/setup.h"
#include "pymergetic/rxf/intrinsic/bootstrap/unpack.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/call.h"
#include "pymergetic/rxf/intrinsic/core/find.h"
#include "pymergetic/rxf/intrinsic/core/init.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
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

/* the root: identity, index (room 8), bag, border, world, magic */
static void build_root(pymergetic_rxf_intrinsic_core_make_t *spec) {
    memset(spec, 0, sizeof(*spec));
    spec->len.face_is_set = 1;
    spec->len.type_face = 12u;
    spec->len.payload_long = 1;
    spec->len.payload_bytes = 16u * 8u;
    unsigned w = 0u;
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 0u};
    spec->words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, 8u};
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

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("bootstrap: all samples pass\n");
    return 0;
}
