/* Round 4: the band-side link — the floor's own code walks.
 *
 * Two functions link onto the band: `double` (no calls) and
 * `scale` (calls slot 0). The alias table on scale's Impl maps
 * slot 0 → double's Impl. The proof walks code.md's four call
 * steps ON THE BAND: bind (scale's binary via the index), pin,
 * jump — the machine runs the Binary's payload from the band,
 * and INSIDE it the slot call resolves through the bridge which
 * reads THE BAND's alias table (the host proof of the band's
 * law). The re-point moves slot 0 to another Impl and the SAME
 * band answers differently — the whole floor's upgrade path.
 *
 * Built and run by tests/test_rxf_selfhost.py in C11.
 */

#include "pymergetic/rxf/intrinsic/band/__init__.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/compiler/link.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/types/object.h"

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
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

/* the root: identity, index (room 16), world, magic */
static size_t build_root(uint8_t *band, size_t cap) {
    size_t frontier = 0u;
    pymergetic_rxf_intrinsic_core_make_t spec;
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
    unsigned w = 0u;
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 0u};
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, 16u};
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, 0u};
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_NEXT, 0u};
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT, 255u};
    spec.words[w++] = (pymergetic_rxf_intrinsic_core_make_word_t){6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT, 1u};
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
    /* ROUND S6 — THE EMIT READS THE NAME: the band carries the
     * named arch object (id 40, the seed's x86_64 word) — the
     * link door resolves the id to this object's NAME */
    {
        pymergetic_rxf_intrinsic_core_make_t as;
        memset(&as, 0, sizeof(as));
        as.len.name_len_is_set = 1u;
        as.len.name = (const uint8_t *)"x86_64";
        as.len.name_bytes = 6u;
        as.words[0] = (pymergetic_rxf_intrinsic_core_make_word_t){
            2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 40u};
        as.nwords = 1u;
        size_t alen = 0u;
        if (pymergetic_rxf_intrinsic_core_make_measure(&as, &alen) != 0 || alen > sizeof(obj)) {
            return 0u;
        }
        if (pymergetic_rxf_intrinsic_core_make_write(&as, obj, sizeof(obj)) != 0) {
            return 0u;
        }
        if (pymergetic_rxf_intrinsic_band_write(band, cap, &frontier, obj, alen, &off) != 0) {
            return 0u;
        }
    }
    return frontier;
}

/* ---------- the band-side bridge: resolve slots through the band ---------- */

/* the bridge's world: the band + the linked Impls' alias tables.
 * The firmware seat resolves the slot through core.call's bind;
 * the host proof reads the SAME words the band holds: the
 * Impl's code.alias.count pairs after the last word. */
typedef struct {
    uint8_t *band;
    size_t band_len;
} bridge_world_t;

/* resolve slot -> Impl -> the newest binary's payload offset +
 * entry: the four call steps of code.md, on the band alone */
static int resolve_slot(const bridge_world_t *world, uint64_t impl_id, uint64_t arch_id,
                        size_t *out_payload_off, uint64_t *out_entry) {
    /* the Impl by id */
    size_t impl_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(world->band, world->band_len, impl_id, &impl_off)
        != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (pymergetic_rxf_intrinsic_core_layout_read(world->band + impl_off, &impl) != 0) {
        return -1;
    }
    /* code.binary.count → the pairs after the last word
     * (bit-map.md: the binary pairs follow the include ids —
     * this round: right after the words) */
    uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 7u);
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT) == 0u) {
        return -1; /* the Impl holds no binaries */
    }
    size_t place;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, &place
        )
        != 0) {
        return -1;
    }
    uint64_t count = pymergetic_rxf_intrinsic_core_word_read(world->band + impl_off + place, 8u);
    /* the alias pairs sit AFTER the binary pairs (bit order) */
    uint64_t alias_count = 0u;
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT) != 0u) {
        if (pymergetic_rxf_intrinsic_core_word_place(
                &impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT, &place
            )
            != 0) {
            return -1;
        }
        alias_count =
            pymergetic_rxf_intrinsic_core_word_read(world->band + impl_off + place, 8u);
    }
    /* the binary pairs begin right after the words (bit order:
     * include ids first — none this round — then the binary
     * pairs); the loop walks the count of them */
    size_t pairs_at = impl.words_start + impl.words_len;
    (void)alias_count;
    /* walk the binary pairs: the arch's binary wins */
    for (uint64_t i = 0; i < count; ++i) {
        size_t pair = pairs_at + 16u * (size_t)i;
        if (pair + 16u > impl.total_len) {
            return -1;
        }
        uint64_t arch = pymergetic_rxf_intrinsic_core_word_read(world->band + impl_off + pair, 8u);
        uint64_t bin = pymergetic_rxf_intrinsic_core_word_read(
            world->band + impl_off + pair + 8u, 8u
        );
        if (arch != arch_id) {
            continue;
        }
        /* the Binary by id */
        size_t bin_off = 0u;
        if (pymergetic_rxf_intrinsic_index_lookup(world->band, world->band_len, bin, &bin_off)
            != 0) {
            return -1;
        }
        pymergetic_rxf_intrinsic_core_layout_t bin_lay;
        if (pymergetic_rxf_intrinsic_core_layout_read(world->band + bin_off, &bin_lay) != 0) {
            return -1;
        }
        /* code.binary.entry */
        uint8_t bc7 = pymergetic_rxf_intrinsic_core_caps_get(&bin_lay.header, 7u);
        if ((bc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY) == 0u) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_core_word_place(
                &bin_lay, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY, &place
            )
            != 0) {
            return -1;
        }
        *out_entry = pymergetic_rxf_intrinsic_core_word_read(
            world->band + bin_off + place, 8u
        );
        *out_payload_off = bin_off + bin_lay.payload_off;
        return 0;
    }
    return -1; /* no binary for the arch */
}

/* the bridge with a slot resolution: scale's Impl's table names
 * slot -> Impl; resolve, then jump */
static bridge_world_t g_world;
static uint64_t g_caller_impl;
size_t g_stage_len = 0u; /* the current link's code length (the bridge stages) */

static uint64_t bridge_resolve(uint64_t slot, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4,
                               uint64_t a5, uint64_t a6) {
    (void)a3; (void)a4; (void)a5; (void)a6;
    /* the caller's Impl: read the alias pairs after the binary
     * pairs (bit order — bit-map.md) */
    size_t impl_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(g_world.band, g_world.band_len, g_caller_impl,
                                              &impl_off)
        != 0) {
        return 0xDEAD;
    }
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (pymergetic_rxf_intrinsic_core_layout_read(g_world.band + impl_off, &impl) != 0) {
        return 0xDEAD;
    }
    uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 7u);
    size_t place;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT, &place
        )
        != 0) {
        return 0xDEAD;
    }
    uint64_t alias_count =
        pymergetic_rxf_intrinsic_core_word_read(g_world.band + impl_off + place, 8u);
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT) == 0u) {
        return 0xDEAD;
    }
    if (pymergetic_rxf_intrinsic_core_word_place(
            &impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, &place
        )
        != 0) {
        return 0xDEAD;
    }
    uint64_t bin_count =
        pymergetic_rxf_intrinsic_core_word_read(g_world.band + impl_off + place, 8u);
    /* the alias pairs: after the binary pairs */
    size_t alias_at = impl.words_start + impl.words_len + 16u * (size_t)bin_count;
    for (uint64_t i = 0; i < alias_count; ++i) {
        size_t pair = alias_at + 16u * (size_t)i;
        if (pair + 16u > impl.total_len) {
            return 0xDEAD;
        }
        uint64_t s = pymergetic_rxf_intrinsic_core_word_read(g_world.band + impl_off + pair, 8u);
        uint64_t target_impl =
            pymergetic_rxf_intrinsic_core_word_read(g_world.band + impl_off + pair + 8u, 8u);
        if (s == slot) {
            /* resolve the target's binary and jump — the four
             * steps, the last two by the machine. The firmware
             * seat maps the band executable; the host proof
             * stages the target's bytes into a page — the WORDS
             * the resolution reads are the band's either way. */
            size_t payload_off = 0u;
            uint64_t entry = 0u;
            if (resolve_slot(&g_world, target_impl, 40u, &payload_off, &entry) != 0) {
                return 0xDEAD;
            }
            /* stage the target's bytes into an executable page:
             * the firmware seat maps the band executable; the
             * host proof copies — the WORDS the resolution reads
             * are the band's either way. g_stage_len is the
             * target's code length (the test sets it when the
             * table re-points). */
            static uint8_t *staged = 0;
            if (staged == 0) {
                staged = mmap(NULL, 4096u, PROT_READ | PROT_WRITE | PROT_EXEC,
                               MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
                if (staged == MAP_FAILED) {
                    return 0xDEAD;
                }
            }
            memcpy(staged, g_world.band + payload_off, g_stage_len);
            union {
                uint64_t addr;
                uint64_t (*fn)(uint64_t, uint64_t);
            } cast;
            cast.addr = (uint64_t)(uintptr_t)(staged + entry);
            return cast.fn(a1, a2);
        }
    }
    return 0xDEAD; /* the slot names nothing */
}

typedef uint64_t (*fn2)(uint64_t, uint64_t);

int main(void) {
    static uint8_t band[8192];
    memset(band, 0, sizeof(band));

    /* the band: root */
    size_t frontier = build_root(band, sizeof(band));

    /* ---- link `double`: no calls ---- */
    const char DOUBLE_TEXT[] = "uint64_t double(uint64_t x, uint64_t y) { return x + x + y; }";
    pymergetic_rxf_intrinsic_compiler_linked_t dbl;
    check(
        pymergetic_rxf_intrinsic_compiler_link(
            band, sizeof(band), &frontier, 40u, (const uint8_t *)DOUBLE_TEXT,
            sizeof(DOUBLE_TEXT) - 1u, 0, 0u, 0, &dbl
        )
            == 0,
        "link: double lands (source + impl + binary)"
    );
    check(dbl.source_id == 1u && dbl.impl_id == 2u && dbl.binary_id == 3u,
          "link: the mints named 1, 2, 3");
    check(dbl.nslots == 0u, "link: double calls nothing");
    g_stage_len = dbl.code_len;

    /* the Source reads back: the text is on the band */
    {
        pymergetic_rxf_intrinsic_core_layout_t src;
        check(
            pymergetic_rxf_intrinsic_core_layout_read(band + dbl.source_off, &src) == 0,
            "link: the Source reads back"
        );
        check(src.payload_bytes == sizeof(DOUBLE_TEXT) - 1u, "link: the payload holds the text");
        check(
            memcmp(band + dbl.source_off + src.payload_off, DOUBLE_TEXT,
                   sizeof(DOUBLE_TEXT) - 1u)
                == 0,
            "link: the text sits in the Source's payload"
        );
    }

    /* the Impl reads back: code.source.text names the Source */
    {
        pymergetic_rxf_intrinsic_core_layout_t impl;
        check(
            pymergetic_rxf_intrinsic_core_layout_read(band + dbl.impl_off, &impl) == 0,
            "link: the Impl reads back"
        );
        size_t place;
        check(
            pymergetic_rxf_intrinsic_core_word_place(
                &impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_SOURCE_TEXT, &place
            )
                == 0,
            "link: code.source.text has its place"
        );
        uint64_t src_id = pymergetic_rxf_intrinsic_core_word_read(band + dbl.impl_off + place, 8u);
        check_eq_u64(src_id, dbl.source_id, "link: the Impl names its Source");
        /* the binary pair after the words: (40, 3) */
        uint64_t bc = 0u;
        pymergetic_rxf_intrinsic_core_word_get(
            band + dbl.impl_off, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, &bc
        );
        check_eq_u64(bc, 1u, "link: one binary pair");
        size_t pair = impl.words_start + impl.words_len;
        uint64_t arch = pymergetic_rxf_intrinsic_core_word_read(band + dbl.impl_off + pair, 8u);
        uint64_t bin = pymergetic_rxf_intrinsic_core_word_read(band + dbl.impl_off + pair + 8u, 8u);
        check_eq_u64(arch, 40u, "link: the pair names the arch");
        check_eq_u64(bin, dbl.binary_id, "link: the pair names the Binary");
    }

    /* ---- the machine proof of double: run the Binary's payload ---- */
    {
        pymergetic_rxf_intrinsic_core_layout_t bin;
        check(
            pymergetic_rxf_intrinsic_core_layout_read(band + dbl.binary_off, &bin) == 0,
            "link: the Binary reads back"
        );
        void *page = mmap(NULL, 4096u, PROT_READ | PROT_WRITE | PROT_EXEC,
                          MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        check(page != MAP_FAILED, "link: the page maps");
        memcpy(page, band + dbl.binary_off + bin.payload_off, dbl.code_len);
        union {
            void *data;
            fn2 fn;
        } cast;
        cast.data = page;
        check_eq_u64(cast.fn(5u, 1u), 11u, "link: double(5) answers 11 — the band's bytes run");
        munmap(page, 4096u);
    }

    /* ---- link `scale`: calls slot 0 (double) ---- */
    const char SCALE_TEXT[] =
        "uint64_t scale(uint64_t x, uint64_t y) { return double(x, y) + 1; }";
    uint64_t alias0[1] = {dbl.impl_id}; /* slot 0 -> double's Impl */
    pymergetic_rxf_intrinsic_compiler_linked_t scl;
    check(
        pymergetic_rxf_intrinsic_compiler_link(
            band, sizeof(band), &frontier, 40u, (const uint8_t *)SCALE_TEXT,
            sizeof(SCALE_TEXT) - 1u, alias0, 1u, bridge_resolve, &scl
        )
            == 0,
        "link: scale lands (with the alias table)"
    );
    check(scl.nslots == 1u, "link: scale calls one slot");
    check_eq_u64(scl.impl_id, 5u, "link: the mints went on (5)");

    /* the alias table on the band: slot 0 -> double's Impl */
    {
        pymergetic_rxf_intrinsic_core_layout_t impl;
        check(
            pymergetic_rxf_intrinsic_core_layout_read(band + scl.impl_off, &impl) == 0,
            "link: scale's Impl reads back"
        );
        uint64_t ac = 0u;
        pymergetic_rxf_intrinsic_core_word_get(
            band + scl.impl_off, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT, &ac
        );
        check_eq_u64(ac, 1u, "link: one alias pair");
        uint64_t bc = 0u;
        pymergetic_rxf_intrinsic_core_word_get(
            band + scl.impl_off, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, &bc
        );
        check_eq_u64(bc, 1u, "link: one binary pair");
        /* the alias pair sits after the binary pair */
        size_t alias_at = impl.words_start + impl.words_len + 16u;
        uint64_t s = pymergetic_rxf_intrinsic_core_word_read(band + scl.impl_off + alias_at, 8u);
        uint64_t t = pymergetic_rxf_intrinsic_core_word_read(band + scl.impl_off + alias_at + 8u, 8u);
        check_eq_u64(s, 0u, "link: the pair names slot 0");
        check_eq_u64(t, dbl.impl_id, "link: the slot points at double's Impl");
    }

    /* ---- THE BAND RUNS THE CALL: scale(x) through the bridge ----
     * the world: the bridge reads the band; the caller's Impl is
     * scale's; the slot resolves through the alias table on the
     * band; the target's binary runs FROM THE BAND */
    {
        g_world.band = band;
        g_world.band_len = sizeof(band);
        g_caller_impl = scl.impl_id;

        pymergetic_rxf_intrinsic_core_layout_t bin;
        pymergetic_rxf_intrinsic_core_layout_read(band + scl.binary_off, &bin);
        void *page = mmap(NULL, 4096u, PROT_READ | PROT_WRITE | PROT_EXEC,
                          MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        check(page != MAP_FAILED, "run: the page maps");
        memcpy(page, band + scl.binary_off + bin.payload_off, scl.code_len);
        union {
            void *data;
            fn2 fn;
        } cast;
        cast.data = page;
        uint64_t r = cast.fn(5u, 1u);
        check_eq_u64(r, 12u, "run: scale(5) = double(5,1)+1 = 12 — THE CALL WALKED THE BAND");
        munmap(page, 4096u);
    }

    /* ---- the re-point: slot 0 -> scale's own Impl? no — build a
     * third function `triple` and re-point: the SAME scale bytes
     * answer differently (the alias table is the band's, not the
     * binary's) ---- */
    const char TRIPLE_TEXT[] = "uint64_t triple(uint64_t x, uint64_t y) { return x + x + x + y; }";
    pymergetic_rxf_intrinsic_compiler_linked_t tri;
    check(
        pymergetic_rxf_intrinsic_compiler_link(
            band, sizeof(band), &frontier, 40u, (const uint8_t *)TRIPLE_TEXT,
            sizeof(TRIPLE_TEXT) - 1u, 0, 0u, 0, &tri
        )
            == 0,
        "re-point: triple lands"
    );
    {
        g_stage_len = tri.code_len; /* the re-point target */
        /* rewrite the alias pair on scale's Impl: slot 0 -> triple */
        pymergetic_rxf_intrinsic_core_layout_t impl;
        pymergetic_rxf_intrinsic_core_layout_read(band + scl.impl_off, &impl);
        size_t alias_at = impl.words_start + impl.words_len + 16u;
        pymergetic_rxf_intrinsic_core_word_write(band + scl.impl_off + alias_at + 8u, 8u,
                                                 tri.impl_id);

        /* the same bytes, the new table */
        g_caller_impl = scl.impl_id;
        pymergetic_rxf_intrinsic_core_layout_t bin;
        pymergetic_rxf_intrinsic_core_layout_read(band + scl.binary_off, &bin);
        void *page = mmap(NULL, 4096u, PROT_READ | PROT_WRITE | PROT_EXEC,
                          MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        memcpy(page, band + scl.binary_off + bin.payload_off, scl.code_len);
        union {
            void *data;
            fn2 fn;
        } cast;
        cast.data = page;
        uint64_t r = cast.fn(5u, 1u);
        check_eq_u64(r, 17u, "re-point: scale(5) = triple(5,1)+1 = 17 — the table moved, the bytes stayed");
        munmap(page, 4096u);
    }

    /* refused: a slot with no Impl (the count mismatch) */
    {
        pymergetic_rxf_intrinsic_compiler_linked_t bad;
        check(
            pymergetic_rxf_intrinsic_compiler_link(
                band, sizeof(band), &frontier, 40u, (const uint8_t *)SCALE_TEXT,
                sizeof(SCALE_TEXT) - 1u, 0, 0u, 0, &bad
            )
                == -1,
            "refused: a call with no alias table"
        );
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("selfhost: all samples pass\n");
    return 0;
}
