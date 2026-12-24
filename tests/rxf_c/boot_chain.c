/* Round 12-complete — the boot chain under real execution: the C seat.
 *
 * The same chain tests/test_rxf_boot_chain.py proves, here through
 * the C faces (built as C11 and as C++20 — the seats law):
 *
 *   image → the seat finds the band at the packed offset → the
 *   band opens (magic) → init binds (impl, binary, entry) → the
 *   binary's use.count pins +1 → the payload RUNS from the band
 *   bytes → unpin.
 *
 * The Binary carries REAL machine bytes: the harness hands the
 * door's unit text to the floor's own compiler (parse + emit, the
 * same two stages pack_seated runs) and lays the emitted payload
 * into the band's Binary object — the placeholder entry 0x2000 of
 * the bootstrap round is gone. The four-step call (code.md — Run)
 * runs those bytes out of the band: pin, jump, answer, unpin; and
 * the run law (make/park/resume) proves the pin guard the docs
 * promise — the pin comes before the jump, never between resolve
 * and jump (use.md: the count never drops below zero).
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
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/intrinsic/core/call.h"
#include "pymergetic/rxf/intrinsic/core/init.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/intrinsic/run/__init__.h"
#include "pymergetic/rxf/intrinsic/run/make.h"
#include "pymergetic/rxf/intrinsic/run/park.h"
#include "pymergetic/rxf/intrinsic/run/resume.h"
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

/* the door the band carries: a real unit the floor's compiler emits */
static const char DOOR_TEXT[] = "uint64_t f(uint64_t a, uint64_t b) { return a + b; }";

/* one word of an object spec, filled portably (no compound literals:
 * ISO C++ forbids them — the flow seat's pattern) */
static void word_of(
    pymergetic_rxf_intrinsic_core_make_t *spec, size_t idx, unsigned caps_k, uint8_t bit,
    uint64_t value
) {
    spec->words[idx].caps_k = caps_k;
    spec->words[idx].bit = bit;
    spec->words[idx].value = value;
}

/* the root: identity, index (room 16), bag, border, world, magic */
static void build_root(pymergetic_rxf_intrinsic_core_make_t *spec) {
    memset(spec, 0, sizeof(*spec));
    spec->len.face_is_set = 1;
    spec->len.type_face = 12u;
    spec->len.payload_long = 1;
    spec->len.payload_bytes = 16u * 16u;
    unsigned w = 0u;
    word_of(spec, w++, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 0u);
    word_of(spec, w++, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, 16u);
    word_of(spec, w++, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, 0u);
    word_of(spec, w++, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 1u);
    word_of(spec, w++, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 1u);
    word_of(spec, w++, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT, 255u);
    word_of(spec, w++, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET, 0u);
    word_of(spec, w++, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT, 7u);
    word_of(spec, w++, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, 0u);
    word_of(spec, w++, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE,
            PYMERGETIC_RXF_INTRINSIC_BAND_MAGIC);
    spec->nwords = w;
    spec->pairs = 0;
    spec->pairs_bytes = 0u;
}

/* a bag node: identity, tree bag+item+link, a name */
static void build_bag(
    pymergetic_rxf_intrinsic_core_make_t *spec, uint64_t me, uint64_t parent, uint64_t head,
    uint64_t count, const char *name
) {
    memset(spec, 0, sizeof(*spec));
    spec->len.name_len_is_set = 1;
    spec->len.name = (const uint8_t *)name;
    spec->len.name_bytes = strlen(name);
    unsigned w = 0u;
    word_of(spec, w++, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, me);
    word_of(spec, w++, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, me);
    word_of(spec, w++, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, me);
    word_of(spec, w++, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, parent);
    if (head != 0u || count != 0u) {
        word_of(spec, w++, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, head);
        word_of(spec, w++, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, count);
    }
    spec->nwords = w;
    spec->pairs = 0;
    spec->pairs_bytes = 0u;
}

/* lay one measured object at the frontier; (size_t)-1 on failure */
static size_t lay(
    uint8_t *band, size_t band_len, size_t *frontier,
    pymergetic_rxf_intrinsic_core_make_t *spec, uint8_t *obj, size_t obj_cap
) {
    size_t obj_len = 0u;
    size_t off = 0u;
    if (pymergetic_rxf_intrinsic_core_make_measure(spec, &obj_len) != 0) {
        return (size_t)-1;
    }
    if (obj_len > obj_cap) {
        return (size_t)-1;
    }
    if (pymergetic_rxf_intrinsic_core_make_write(spec, obj, obj_cap) != 0) {
        return (size_t)-1;
    }
    if (pymergetic_rxf_intrinsic_band_write(band, band_len, frontier, obj, obj_len, &off) != 0) {
        return (size_t)-1;
    }
    return off;
}

int main(void) {
    /* ---- the door: the floor's compiler emits REAL x86_64 bytes ---- */
    pymergetic_rxf_intrinsic_compiler_function_t fn;
    check(
        pymergetic_rxf_intrinsic_compiler_parse(
            (const uint8_t *)DOOR_TEXT, sizeof(DOOR_TEXT) - 1u, &fn
        )
            == 0,
        "emit: the door parses"
    );
    pymergetic_rxf_intrinsic_compiler_emitted_t em;
    check(
        pymergetic_rxf_intrinsic_compiler_emit(
            PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64, &fn, 0, 0, 0, 0, 0, &em
        )
            == 0,
        "emit: the door lowers to x86_64"
    );
    check(em.code_len > 0u, "emit: the payload holds bytes");
    check(em.nslots == 0u, "emit: the door calls nothing (no bridge needed)");
    check_eq_u64((uint64_t)em.entry, 0u, "emit: the entry sits at the payload start");

    /* ---- build the band: root, the tree down to the init Face,
     * its Impl, its REAL Binary ---- */
    static uint8_t band[8192];
    memset(band, 0, sizeof(band));
    size_t frontier = 0u;
    uint8_t obj[1024];
    pymergetic_rxf_intrinsic_core_make_t spec;
    size_t off = 0u;

    build_root(&spec);
    off = lay(band, sizeof(band), &frontier, &spec, obj, sizeof(obj));
    check(off != (size_t)-1, "band: the root lays");

    /* ROUND S6 — THE EMIT READS THE NAME: the band carries the
     * named arch object (id 40, the seed's own x86_64 word) —
     * the setup's self-build and the pack_seated cross-emit
     * resolve the id to this object's NAME */
    {
        memset(&spec, 0, sizeof(spec));
        spec.len.name_len_is_set = 1u;
        spec.len.name = (const uint8_t *)"x86_64";
        spec.len.name_bytes = 6u;
        word_of(&spec, 0u, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 40u);
        spec.nwords = 1u;
        off = lay(band, sizeof(band), &frontier, &spec, obj, sizeof(obj));
        check(off != (size_t)-1, "band: the named arch object lays (S6)");
    }

    {
        static const struct {
            uint64_t me, parent, head, count;
            const char *name;
        } nodes[4] = {
            {1u, 0u, 2u, 1u, "pymergetic"},
            {2u, 1u, 3u, 1u, "rxf"},
            {3u, 2u, 4u, 1u, "intrinsic"},
            {4u, 3u, 0u, 0u, "init"},
        };
        for (unsigned i = 0u; i < 4u; ++i) {
            build_bag(&spec, nodes[i].me, nodes[i].parent, nodes[i].head, nodes[i].count,
                      nodes[i].name);
            if (i == 3u) {
                /* the init Face: version.face.current -> the live Impl 5 */
                word_of(
                    &spec, spec.nwords, 4u,
                    PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, 5u
                );
                spec.nwords += 1u;
            }
            off = lay(band, sizeof(band), &frontier, &spec, obj, sizeof(obj));
            check(off != (size_t)-1, "band: the tree node lays");
        }
    }

    /* the Impl: id 5, one binary pair (arch 40 -> binary 6) */
    {
        uint8_t pairs[16];
        pymergetic_rxf_intrinsic_core_word_write(pairs, 8u, 40u);
        pymergetic_rxf_intrinsic_core_word_write(pairs + 8u, 8u, 6u);
        memset(&spec, 0, sizeof(spec));
        word_of(&spec, 0u, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 5u);
        word_of(&spec, 1u, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, 1u);
        spec.nwords = 2u;
        spec.pairs = pairs;
        spec.pairs_bytes = sizeof(pairs);
        off = lay(band, sizeof(band), &frontier, &spec, obj, sizeof(obj));
        check(off != (size_t)-1, "band: the Impl lays");
    }

    /* the Binary: id 6, arch 40, the REAL entry (the payload start),
     * use.count 0, edition.bind -> the Impl, the emitted payload */
    {
        memset(&spec, 0, sizeof(spec));
        word_of(&spec, 0u, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 6u);
        word_of(&spec, 1u, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ARCH, 40u);
        word_of(&spec, 2u, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY,
                (uint64_t)em.entry);
        word_of(&spec, 3u, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, 0u);
        word_of(&spec, 4u, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_EDITION_BIND, 5u);
        spec.nwords = 5u;
        spec.pairs = 0;
        spec.pairs_bytes = 0u;
        spec.len.payload = em.code;
        spec.len.payload_bytes = em.code_len;
        if (em.code_len < 256u) {
            spec.len.payload_short = 1;
        } else {
            spec.len.payload_long = 1;
        }
        off = lay(band, sizeof(band), &frontier, &spec, obj, sizeof(obj));
        check(off != (size_t)-1, "band: the real Binary lays");
    }

    /* ---- setup: the world words, the index pairs, freeze ---- */
    check(
        pymergetic_rxf_intrinsic_bootstrap_setup(band, sizeof(band), frontier, 0x40000000ull)
            == 0,
        "setup: the band becomes usable"
    );

    /* ---- pack_seated: [seat][band] ---- */
    static const char *seat_path = "src/pymergetic/rxf/intrinsic/bootstrap/seat.c";
    FILE *sf = fopen(seat_path, "rb");
    check(sf != NULL, "pack_seated: the seat source opens (run from the package root)");
    if (sf == NULL) {
        printf("%d failures\n", failures);
        return 1;
    }
    static uint8_t seat_text[16384];
    size_t seat_text_len = fread(seat_text, 1, sizeof(seat_text) - 1u, sf);
    fclose(sf);

    static uint8_t image[0x8000];
    memset(image, 0, sizeof(image));
    size_t band_off = 0u;
    check(
        pymergetic_rxf_intrinsic_bootstrap_pack_seated(
            image, sizeof(image), band, frontier, seat_text, seat_text_len,
            40u, &band_off
        )
            == 0,
        "pack_seated: the seated image lays"
    );

    /* ---- the seat EXECUTES from the image and finds the band ---- */
    {
        void *seat_page = mmap(NULL, 8192u, PROT_READ | PROT_WRITE | PROT_EXEC,
                                MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        check(seat_page != MAP_FAILED, "seat: the page maps");
        if (seat_page != MAP_FAILED) {
            memcpy(seat_page, image, band_off);
            union {
                void *data;
                int (*fn)(const uint8_t *, size_t, size_t *);
            } cast;
            cast.data = seat_page;
            size_t found_off = 0u;
            int found_rc = cast.fn(image, sizeof(image), &found_off);
            check(found_rc == 0, "seat: the executed bytes answer the find");
            check_eq_u64((uint64_t)found_off, (uint64_t)band_off,
                         "seat: the band sits at the packed offset");
            munmap(seat_page, 8192u);
        }
    }

    /* ---- unpack: the band opens (the magic, the world words) ---- */
    pymergetic_rxf_intrinsic_bootstrap_unpacked_t opened;
    check(
        pymergetic_rxf_intrinsic_bootstrap_unpack(image, sizeof(image), &opened) == 0,
        "unpack: the scan finds the band"
    );
    check_eq_u64((uint64_t)opened.band_off, (uint64_t)band_off, "unpack: the band offset");
    check_eq_u64(opened.opened.world_offset, 0x40000000ull, "unpack: world.offset");

    /* ---- init: the hand-off binds the floor's own entry ---- */
    uint8_t *live = image + opened.band_off;
    size_t live_len = sizeof(image) - opened.band_off; /* the room the band may grow into */
    pymergetic_rxf_intrinsic_core_call_t bind;
    uint64_t pin = 0u;
    check(
        pymergetic_rxf_intrinsic_core_init(live, frontier, 40u, &bind, &pin) == 0,
        "init: the hand-off binds pymergetic.rxf.intrinsic.init"
    );
    check_eq_u64(bind.impl_id, 5u, "init: current names Impl 5");
    check_eq_u64(bind.binary_id, 6u, "init: the pair names Binary 6");
    check_eq_u64(bind.entry, (uint64_t)em.entry, "init: the REAL entry word (the payload start)");
    check_eq_u64(pin, 1u, "init: pinned once, never unpinned");

    /* ---- the four-step call (code.md — Run) ---- */
    {
        size_t binary_off = 0u;
        check(
            pymergetic_rxf_intrinsic_index_lookup(live, frontier, 6u, &binary_off) == 0,
            "call: the Binary resolves through the index"
        );

        /* 2. Pin: use.count +1 BEFORE the jump */
        uint64_t pinned = 0u;
        check(
            pymergetic_rxf_intrinsic_core_call_pin(live, frontier, 6u, &pinned) == 0,
            "call: the pin comes before the jump"
        );
        check_eq_u64(pinned, 2u, "call: the pin rises over init's 1");
        {
            uint64_t count = 0u;
            check(
                pymergetic_rxf_intrinsic_core_word_get(
                    live + binary_off, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &count
                )
                    == 0,
                "call: the use count reads"
            );
            check_eq_u64(count, 2u, "call: the pin sits on the band");
        }

        /* 3. Jump: the payload runs FROM THE BAND bytes */
        pymergetic_rxf_intrinsic_core_layout_t bin_lay;
        check(
            pymergetic_rxf_intrinsic_core_layout_read(live + binary_off, &bin_lay) == 0,
            "call: the Binary reads back"
        );
        uint8_t payload[512];
        int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
            live + binary_off, pymergetic_rxf_intrinsic_core_bytes_payload, payload,
            sizeof(payload)
        );
        check(got == (int64_t)em.code_len, "call: the payload cursor answers the length");
        if (got == (int64_t)em.code_len) {
            void *page = mmap(NULL, 4096u, PROT_READ | PROT_WRITE | PROT_EXEC,
                              MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
            check(page != MAP_FAILED, "call: the page maps");
            if (page != MAP_FAILED) {
                memcpy(page, payload, (size_t)got);
                union {
                    void *data;
                    uint64_t (*fn)(uint64_t, uint64_t);
                } cast;
                cast.data = page;
                check_eq_u64(
                    cast.fn(3u, 4u), 7u, "call: (3+4) answers 7 — the band's bytes run"
                );
                check_eq_u64(cast.fn(20u, 22u), 42u, "call: (20+22) answers 42");
                munmap(page, 4096u);
            }
        }

        /* 4. Unpin: use.count -1 on the way back */
        uint64_t unpinned = 0u;
        check(
            pymergetic_rxf_intrinsic_core_call_unpin(live, frontier, 6u, &unpinned) == 0,
            "call: the unpin lands"
        );
        check_eq_u64(unpinned, 1u, "call: the count falls back to init's pin");

        /* ---- the run law (make/park/resume): the pin guard the docs
         * promise, with the run the machine stack rides. The run
         * lands on the LIVE band — init's pin of 1 is on it. The
         * band_len is the ROOM behind the band (the image's rest):
         * run.make lays at the frontier, past the frozen bytes. ---- */
        {
            pymergetic_rxf_intrinsic_run_made_t run;
            memset(&run, 0, sizeof(run));
            size_t front = frontier;
            check(
                pymergetic_rxf_intrinsic_run_make(live, live_len, &front, 5u, 64u, &run) == 0,
                "run: make lays the temp object with the stack"
            );
            /* the call in flight: pin again, park drops it */
            uint64_t call_pin_count = 0u;
            check(
                pymergetic_rxf_intrinsic_core_call_pin(live, frontier, 6u, &call_pin_count)
                    == 0,
                "run: the in-flight call pins (the pin before the jump)"
            );
            check_eq_u64(call_pin_count, 2u, "run: the pin is 2 while the call runs");

            uint64_t count = 0u;
            check(
                pymergetic_rxf_intrinsic_run_park(live, frontier, run.run_id, 6u, 24u, &count)
                    == 0,
                "run: park writes the continuation and drops the pin"
            );
            check_eq_u64(count, 1u, "run: the use count falls to init's pin");
            {
                pymergetic_rxf_intrinsic_core_layout_t run_lay;
                check(
                    pymergetic_rxf_intrinsic_core_layout_read(live + run.run_off, &run_lay)
                        == 0,
                    "run: the run object reads back"
                );
                uint64_t cont = pymergetic_rxf_intrinsic_core_word_read(
                    live + run.run_off + run_lay.payload_off, 8u
                );
                check_eq_u64(cont, 24u, "run: the continuation is a payload offset");
            }
            size_t cont = 0u;
            uint64_t resume_count = 0u;
            check(
                pymergetic_rxf_intrinsic_run_resume(
                    live, frontier, run.run_id, 6u, &cont, &resume_count
                )
                    == 0,
                "run: resume is the ordinary call"
            );
            check_eq_u64((uint64_t)cont, 24u, "run: the entry reads the continuation");
            check_eq_u64(resume_count, 2u, "run: the pin rises again");
            /* the way back */
            uint64_t back = 0u;
            check(
                pymergetic_rxf_intrinsic_core_call_unpin(live, frontier, 6u, &back) == 0,
                "run: the way back unpins"
            );
            check_eq_u64(back, 1u, "run: the count returns to init's pin");
        }

        /* the guard: a pin that is not there is not unpinned — the
         * count falls to zero the honest way, then the next unpin
         * refuses (use.md: never below zero) */
        {
            uint64_t last = 0u;
            check(
                pymergetic_rxf_intrinsic_core_call_unpin(live, frontier, 6u, &last) == 0,
                "guard: the last pin falls"
            );
            check_eq_u64(last, 0u, "guard: the count reaches zero");
            check(
                pymergetic_rxf_intrinsic_core_call_unpin(live, frontier, 6u, &last) != 0,
                "guard: an unpin without a pin is refused"
            );
        }
    }

    /* ---- the refusal: the arch the Impl holds no binary for ---- */
    {
        pymergetic_rxf_intrinsic_core_call_t bad;
        uint64_t bad_pin = 0u;
        check(
            pymergetic_rxf_intrinsic_core_init(live, frontier, 41u, &bad, &bad_pin) != 0,
            "refused: an arch without a binary never binds"
        );
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("boot chain: all samples pass\n");
    return 0;
}
