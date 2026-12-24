/* The operator doors on the C seats (round 15): every door's
 * binary, emitted from the door's own unit text, executes from
 * the band through the runner's bind (code.md — Run: alias pair
 * -> the door's Impl -> the live current -> the binary for the
 * arch -> pin -> call -> unpin).
 *
 * Each door's proof: a composed function whose ONE call step
 * names the door's slot; the composed Impl carries the alias
 * pair (slot, door Impl id); run_of runs it; the answer lands in
 * the result object. The word doors prove over real operand
 * values; the field doors prove over a Packet-like instance
 * (field.get reads, field.set writes at the resolved place);
 * value.copy proves the shallow copy.
 *
 * Built and run by tests/test_rxf_op_doors_c.py in C11 and C++20.
 */

#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/bootstrap/setup.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/flow/__init__.h"
#include "pymergetic/rxf/intrinsic/flow/run.h"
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

static void word_put(
    pymergetic_rxf_intrinsic_core_make_t *spec, unsigned *w, unsigned caps_k, uint8_t bit,
    uint64_t value
) {
    spec->words[*w].caps_k = caps_k;
    spec->words[*w].bit = bit;
    spec->words[*w].value = value;
    ++*w;
}

static size_t lay_spec(
    uint8_t *band, size_t cap, size_t frontier, const pymergetic_rxf_intrinsic_core_make_t *spec_in,
    const uint8_t *name, size_t name_len
) {
    pymergetic_rxf_intrinsic_core_make_t spec = *spec_in;
    if (name != 0) {
        spec.len.name_len_is_set = 1u;
        spec.len.name = name;
        spec.len.name_bytes = name_len;
    }
    static uint8_t buf[8192];
    size_t obj_len = 0u;
    if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
        return 0u;
    }
    if (obj_len > sizeof(buf)) {
        return 0u;
    }
    if (pymergetic_rxf_intrinsic_core_make_write(&spec, buf, sizeof(buf)) != 0) {
        return 0u;
    }
    size_t off = 0u;
    if (pymergetic_rxf_intrinsic_band_write(band, cap, &frontier, buf, obj_len, &off) != 0) {
        return 0u;
    }
    return frontier;
}

/* the door unit texts (the op cluster's own bodies) */
static const struct {
    const char *name;
    const char *text;
} DOORS[16] = {
    {"word_add", "uint64_t f(uint64_t a, uint64_t b) { return a + b; }"},
    {"word_sub", "uint64_t f(uint64_t a, uint64_t b) { return a - b; }"},
    {"word_mul", "uint64_t f(uint64_t a, uint64_t b) { return a * b; }"},
    {"word_div", "uint64_t f(uint64_t a, uint64_t b) { return a / b; }"},
    {"word_mod", "uint64_t f(uint64_t a, uint64_t b) { return a % b; }"},
    {"word_lt", "uint64_t f(uint64_t a, uint64_t b) { return a < b; }"},
    {"word_gt", "uint64_t f(uint64_t a, uint64_t b) { return a > b; }"},
    {"word_le", "uint64_t f(uint64_t a, uint64_t b) { return a <= b; }"},
    {"word_ge", "uint64_t f(uint64_t a, uint64_t b) { return a >= b; }"},
    {"word_eq", "uint64_t f(uint64_t a, uint64_t b) { return a == b; }"},
    {"word_ne", "uint64_t f(uint64_t a, uint64_t b) { return a != b; }"},
    {"word_not", "uint64_t f(uint64_t a) { return !a; }"},
    {"word_neg", "uint64_t f(uint64_t a) { return 0 - a; }"},
    {
        "field_get",
        "uint64_t f(uint64_t at, uint64_t width) { uint64_t v = 0; uint64_t i = width;"
        " while (i > 0) { i = i - 1; v = v * 256 + at[i]; } return v; }"
    },
    {
        "field_set",
        "uint64_t f(uint64_t at, uint64_t width, uint64_t v) { uint64_t i = 0;"
        " while (i < width) { at[i] = v % 256; v = v / 256; i = i + 1; } return v; }"
    },
    {"value_copy", "uint64_t f(uint64_t v) { return v; }"},
};

int main(void) {
    static uint8_t band[32768];
    memset(band, 0, sizeof(band));
    size_t frontier = 0u;

    /* the root */
    {
        pymergetic_rxf_intrinsic_core_make_t spec;
        memset(&spec, 0, sizeof(spec));
        spec.len.payload_long = 1;
        spec.len.payload_bytes = 256u * 16u;
        unsigned w = 0u;
        word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 0u);
        word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, 256u);
        word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, 0u);
        word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 1u);
        word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 1u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT, 255u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET, 0u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT, 100u); /* S6: the mints sit above the arch object's 40 */
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, 0u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE, 0x216A6230667872ull);
        spec.nwords = w;
        size_t obj_len = 0u;
        static uint8_t buf[8192];
        if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0
            || obj_len > sizeof(buf)
            || pymergetic_rxf_intrinsic_core_make_write(&spec, buf, sizeof(buf)) != 0) {
            printf("1 failures\n");
            return 1;
        }
        size_t off = 0u;
        if (pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, buf, obj_len, &off)
            != 0) {
            printf("1 failures\n");
            return 1;
        }
    }
    /* ROUND S6 — THE EMIT READS THE NAME: the band carries the
     * named arch object (id 40, the seed's x86_64 word) — the
     * setup resolves the id to this object's NAME */
    {
        pymergetic_rxf_intrinsic_core_make_t spec;
        memset(&spec, 0, sizeof(spec));
        spec.len.name_len_is_set = 1u;
        spec.len.name = (const uint8_t *)"x86_64";
        spec.len.name_bytes = 6u;
        unsigned w = 0u;
        word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 40u);
        spec.nwords = w;
        size_t obj_len = 0u;
        static uint8_t abuf[128];
        if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0
            || obj_len > sizeof(abuf)
            || pymergetic_rxf_intrinsic_core_make_write(&spec, abuf, sizeof(abuf)) != 0) {
            printf("1 failures\n");
            return 1;
        }
        size_t off2 = 0u;
        if (pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, abuf, obj_len,
                                                &off2)
            != 0) {
            printf("1 failures\n");
            return 1;
        }
    }

    /* the module chain: pymergetic(1) rxf(2) intrinsic(3) op(4) */
    {
        typedef struct {
            uint64_t id;
            const char *name;
            uint64_t parent;
            uint64_t head;
            uint64_t count;
        } mod_t;
        static const mod_t mods[4] = {
            {1u, "pymergetic", 0u, 2u, 1u},
            {2u, "rxf", 1u, 3u, 1u},
            {3u, "intrinsic", 2u, 4u, 1u},
            {4u, "op", 3u, 0u, 0u},
        };
        for (unsigned i = 0u; i < 4u; ++i) {
            pymergetic_rxf_intrinsic_core_make_t lspec;
            memset(&lspec, 0, sizeof(lspec));
            unsigned w = 0u;
            word_put(&lspec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, mods[i].id);
            word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, mods[i].id);
            word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, mods[i].id);
            word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, mods[i].parent);
            word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, mods[i].head);
            word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, mods[i].count);
            lspec.nwords = w;
            frontier = lay_spec(
                band, sizeof(band), frontier, &lspec, (const uint8_t *)mods[i].name,
                strlen(mods[i].name)
            );
            check(frontier != 0u, "the module chain lays");
        }
    }

    /* the doors: Face + Impl + Binary under op(4); the door Impl
     * ids recorded for the alias pairs */
    uint64_t door_impls[16];
    static size_t face_offs[16];
    static uint64_t face_ids[16];
    {
        for (unsigned s = 0u; s < 16u; ++s) {
            const char *door = DOORS[s].name;
            pymergetic_rxf_intrinsic_compiler_function_t fn;
            pymergetic_rxf_intrinsic_compiler_emitted_t em;
            check(
                pymergetic_rxf_intrinsic_compiler_parse(
                    (const uint8_t *)DOORS[s].text, strlen(DOORS[s].text), &fn
                )
                    == 0,
                "parse: the door reads"
            );
            check(
                pymergetic_rxf_intrinsic_compiler_emit(PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64, &fn, 0, 0, 0, 0, 0, &em) == 0,
                "emit: the door lowers to x86_64"
            );
            uint64_t face_id = 0u;
            uint64_t impl_id = 0u;
            uint64_t bin_id = 0u;
            check(
                pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &face_id) == 0
                    && pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &impl_id) == 0
                    && pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &bin_id) == 0,
                "the door family mints"
            );
            door_impls[s] = impl_id;
            /* the Face under op(4) */
            {
                pymergetic_rxf_intrinsic_core_make_t lspec;
                memset(&lspec, 0, sizeof(lspec));
                unsigned w = 0u;
                word_put(&lspec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, face_id);
                word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, face_id);
                word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, face_id);
                word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, 4u);
                word_put(
                    &lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, impl_id
                );
                word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u);
                word_put(
                    &lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, impl_id
                );
                lspec.nwords = w;
                face_offs[s] = frontier;
                face_ids[s] = face_id;
                frontier = lay_spec(
                    band, sizeof(band), frontier, &lspec, (const uint8_t *)door, strlen(door)
                );
                check(frontier != 0u, "the door Face lays");
            }
            /* the Impl: binary.count 1 + the (40, binary) pair */
            {
                pymergetic_rxf_intrinsic_core_make_t lspec;
                memset(&lspec, 0, sizeof(lspec));
                unsigned w = 0u;
                word_put(&lspec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, impl_id);
                word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, face_id);
                word_put(&lspec, &w, 3u, 0x40u, 0u);
                word_put(&lspec, &w, 3u, 0x80u, 0u);
                word_put(
                    &lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, impl_id
                );
                word_put(
                    &lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, impl_id
                );
                word_put(
                    &lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, face_id
                );
                word_put(&lspec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, 1u);
                lspec.nwords = w;
                static uint8_t pairs[16u];
                pymergetic_rxf_intrinsic_core_word_write(pairs, 8u, 40u);
                pymergetic_rxf_intrinsic_core_word_write(pairs + 8u, 8u, bin_id);
                lspec.pairs = pairs;
                lspec.pairs_bytes = 16u;
                frontier = lay_spec(band, sizeof(band), frontier, &lspec, 0, 0u);
                check(frontier != 0u, "the door Impl lays");
            }
            /* the Binary */
            {
                pymergetic_rxf_intrinsic_core_make_t lspec;
                memset(&lspec, 0, sizeof(lspec));
                unsigned w = 0u;
                word_put(&lspec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, bin_id);
                word_put(&lspec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ARCH, 40u);
                word_put(&lspec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY, 0u);
                word_put(&lspec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, 0u);
                word_put(&lspec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_EDITION_BIND, impl_id);
                lspec.nwords = w;
                lspec.len.payload = em.code;
                lspec.len.payload_bytes = em.code_len;
                lspec.len.payload_long = 1u;
                frontier = lay_spec(band, sizeof(band), frontier, &lspec, 0, 0u);
                check(frontier != 0u, "the door Binary lays");
            }
        }
        /* the door item ring + op's bag */
        for (unsigned s = 0u; s < 16u; ++s) {
            uint64_t prev = (s == 0u) ? face_ids[15u] : face_ids[s - 1u];
            uint64_t next = (s == 15u) ? face_ids[0u] : face_ids[s + 1u];
            check(
                pymergetic_rxf_intrinsic_core_word_set(
                    band + face_offs[s], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, prev
                )
                    == 0,
                "the door ring splices"
            );
            check(
                pymergetic_rxf_intrinsic_core_word_set(
                    band + face_offs[s], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, next
                )
                    == 0,
                "the door ring splices"
            );
        }
    }
    check(
        pymergetic_rxf_intrinsic_bootstrap_setup(band, sizeof(band), frontier, 0x40000000u) == 0,
        "setup: the pairs build"
    );

    /* the value objects the proofs bind: a, b, the result */
    uint64_t a_id = 0u;
    uint64_t b_id = 0u;
    uint64_t r_id = 0u;
    {
        uint64_t ids[3] = {0u, 0u, 0u};
        static const uint64_t vals[3] = {21u, 5u, 0u};
        for (unsigned i = 0u; i < 3u; ++i) {
            check(
                pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &ids[i]) == 0,
                "the value id mints"
            );
            pymergetic_rxf_intrinsic_core_make_t spec;
            memset(&spec, 0, sizeof(spec));
            unsigned w = 0u;
            word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, ids[i]);
            spec.nwords = w;
            const uint8_t *bytes = (const uint8_t *)&vals[i];
            spec.len.payload = bytes;
            spec.len.payload_bytes = 8u;
            spec.len.payload_long = 1u;
            frontier = lay_spec(band, sizeof(band), frontier, &spec, 0, 0u);
            check(frontier != 0u, "the value object lays");
        }
        a_id = ids[0];
        b_id = ids[1];
        r_id = ids[2];
        check(
            pymergetic_rxf_intrinsic_bootstrap_setup(band, sizeof(band), frontier, 0x40000000u)
                == 0,
            "setup: the values resolve"
        );
    }

    /* A COMPOSED CALLER per word door: one call step whose target
     * is the slot, the composed Impl carries the alias pair. The
     * stream runs through run_of; the answer lands in r. */
    typedef struct {
        uint64_t slot;
        uint64_t want;
        const char *what;
    } word_case_t;
    static const word_case_t cases[] = {
        {0u, 26u, "word.add: 21 + 5"},
        {1u, 16u, "word.sub: 21 - 5"},
        {2u, 105u, "word.mul: 21 * 5"},
        {3u, 4u, "word.div: 21 / 5"},
        {4u, 1u, "word.mod: 21 % 5"},
        {5u, 0u, "word.lt: 21 < 5"},
        {6u, 1u, "word.gt: 21 > 5"},
        {7u, 0u, "word.le: 21 <= 5"},
        {8u, 1u, "word.ge: 21 >= 5"},
        {9u, 0u, "word.eq: 21 == 5"},
        {10u, 1u, "word.ne: 21 != 5"},
    };
    for (unsigned c = 0u; c < sizeof(cases) / sizeof(cases[0]); ++c) {
        const word_case_t *tc = &cases[c];
        uint64_t slot = tc->slot;
        /* the stream: call slot (a, b) -> r; return */
        uint64_t stream[7];
        stream[0] = 0u; /* CALL */
        stream[1] = slot;
        stream[2] = 2u; /* argc */
        stream[3] = a_id;
        stream[4] = b_id;
        stream[5] = r_id;
        stream[6] = 3u; /* RETURN */
        /* the composed Face + Impl with the alias pair */
        uint64_t face_id = 0u;
        uint64_t impl_id = 0u;
        check(
            pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &face_id) == 0
                && pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &impl_id) == 0,
            "the caller family mints"
        );
        {
            pymergetic_rxf_intrinsic_core_make_t spec;
            memset(&spec, 0, sizeof(spec));
            unsigned w = 0u;
            word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, face_id);
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, 4u);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, impl_id);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, impl_id);
            spec.nwords = w;
            frontier = lay_spec(band, sizeof(band), frontier, &spec, 0, 0u);
            check(frontier != 0u, "the caller Face lays");
        }
        {
            pymergetic_rxf_intrinsic_core_make_t spec;
            memset(&spec, 0, sizeof(spec));
            unsigned w = 0u;
            word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, impl_id);
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, face_id);
            word_put(&spec, &w, 3u, 0x40u, 0u);
            word_put(&spec, &w, 3u, 0x80u, 0u);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, impl_id);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, impl_id);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, face_id);
            word_put(&spec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT, 1u);
            spec.nwords = w;
            uint8_t pairs[16u];
            pymergetic_rxf_intrinsic_core_word_write(pairs, 8u, slot);
            pymergetic_rxf_intrinsic_core_word_write(pairs + 8u, 8u, door_impls[slot]);
            spec.pairs = pairs;
            spec.pairs_bytes = 16u;
            spec.len.payload = (const uint8_t *)stream;
            spec.len.payload_bytes = sizeof(stream);
            spec.len.payload_long = 1u;
            frontier = lay_spec(band, sizeof(band), frontier, &spec, 0, 0u);
            check(frontier != 0u, "the caller Impl lays");
        }
        check(
            pymergetic_rxf_intrinsic_bootstrap_setup(band, sizeof(band), frontier, 0x40000000u)
                == 0,
            "setup: the caller resolves"
        );
        pymergetic_rxf_intrinsic_flow_ran_t ran;
        check(
            pymergetic_rxf_intrinsic_flow_run_of(
                band, sizeof(band), impl_id, 0, 0, 100u, 40u, &ran
            )
                == 0,
            tc->what
        );
        check(ran.ended != 0, tc->what);
        /* the answer landed in r */
        uint64_t got = 0u;
        check(
            pymergetic_rxf_intrinsic_flow_value_word(band, sizeof(band), r_id, &got) == 0,
            tc->what
        );
        check_eq_u64(got, tc->want, tc->what);
    }

    /* the one-word doors: word.not (0 -> 1), word.neg (5 -> -5),
     * value.copy (21 -> 21) — one-argument call steps */
    {
        typedef struct {
            uint64_t slot;
            uint64_t arg;
            uint64_t want;
            const char *what;
        } one_case_t;
        static const one_case_t ones[] = {
            {11u, 0u, 1u, "word.not: !0 answers 1"},
            {12u, 5u, 0ull - 5ull, "word.neg: 0-5 answers -5"},
            {15u, 21u, 21u, "value.copy: the shallow copy"},
        };
        for (unsigned c = 0u; c < sizeof(ones) / sizeof(ones[0]); ++c) {
            const one_case_t *tc = &ones[c];
            /* the arg object's word is tc->arg: write it into a */
            check(
                pymergetic_rxf_intrinsic_flow_value_word_write(
                    band, sizeof(band), a_id, tc->arg
                )
                    == 0,
                tc->what
            );
            uint64_t stream[6];
            stream[0] = 0u; /* CALL */
            stream[1] = tc->slot;
            stream[2] = 1u; /* argc */
            stream[3] = a_id;
            stream[4] = r_id;
            stream[5] = 3u; /* RETURN */
            uint64_t face_id = 0u;
            uint64_t impl_id = 0u;
            check(
                pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &face_id) == 0
                    && pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &impl_id) == 0,
                "the one-word caller mints"
            );
            {
                pymergetic_rxf_intrinsic_core_make_t spec;
                memset(&spec, 0, sizeof(spec));
                unsigned w = 0u;
                word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, face_id);
                word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, 4u);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, impl_id);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, impl_id);
                spec.nwords = w;
                frontier = lay_spec(band, sizeof(band), frontier, &spec, 0, 0u);
                check(frontier != 0u, "the one-word caller Face lays");
            }
            {
                pymergetic_rxf_intrinsic_core_make_t spec;
                memset(&spec, 0, sizeof(spec));
                unsigned w = 0u;
                word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, impl_id);
                word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, face_id);
                word_put(&spec, &w, 3u, 0x40u, 0u);
                word_put(&spec, &w, 3u, 0x80u, 0u);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, impl_id);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, impl_id);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, face_id);
                word_put(&spec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT, 1u);
                spec.nwords = w;
                uint8_t pairs[16u];
                pymergetic_rxf_intrinsic_core_word_write(pairs, 8u, tc->slot);
                pymergetic_rxf_intrinsic_core_word_write(pairs + 8u, 8u, door_impls[tc->slot]);
                spec.pairs = pairs;
                spec.pairs_bytes = 16u;
                spec.len.payload = (const uint8_t *)stream;
                spec.len.payload_bytes = sizeof(stream);
                spec.len.payload_long = 1u;
                frontier = lay_spec(band, sizeof(band), frontier, &spec, 0, 0u);
                check(frontier != 0u, "the one-word caller Impl lays");
            }
            check(
                pymergetic_rxf_intrinsic_bootstrap_setup(band, sizeof(band), frontier, 0x40000000u)
                    == 0,
                "setup: the one-word caller resolves"
            );
            pymergetic_rxf_intrinsic_flow_ran_t ran;
            check(
                pymergetic_rxf_intrinsic_flow_run_of(
                    band, sizeof(band), impl_id, 0, 0, 100u, 40u, &ran
                )
                    == 0,
                tc->what
            );
            check(ran.ended != 0, tc->what);
            uint64_t got = 0u;
            check(
                pymergetic_rxf_intrinsic_flow_value_word(band, sizeof(band), r_id, &got) == 0,
                tc->what
            );
            check_eq_u64(got, tc->want, tc->what);
        }
    }

    /* THE FIELD DOORS: field.get / field.set over a resolved
     * place. The proof lays a Packet-like instance (a value
     * object whose payload carries the struct's layout — the
     * reference law) and a field object (layout.offset 4, the
     * ref.face naming a scalar Face whose Impl carries
     * layout.width 4). A composed caller's slot call resolves
     * the place through the runner (the body split), the door's
     * binary reads/writes the instance's bytes. */
    {
        /* the scalar Face u32(31) + its Impl(32, layout.width 4) */
        uint64_t sface = 0u;
        uint64_t simpl = 0u;
        check(
            pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &sface) == 0
                && pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &simpl) == 0,
            "the scalar family mints"
        );
        {
            pymergetic_rxf_intrinsic_core_make_t spec;
            memset(&spec, 0, sizeof(spec));
            unsigned w = 0u;
            word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, sface);
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, 4u);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, simpl);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, simpl);
            spec.nwords = w;
            frontier = lay_spec(band, sizeof(band), frontier, &spec, (const uint8_t *)"u32", 3u);
            check(frontier != 0u, "the scalar Face lays");
        }
        {
            pymergetic_rxf_intrinsic_core_make_t spec;
            memset(&spec, 0, sizeof(spec));
            unsigned w = 0u;
            word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, simpl);
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, sface);
            word_put(&spec, &w, 3u, 0x40u, 0u);
            word_put(&spec, &w, 3u, 0x80u, 0u);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, simpl);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, simpl);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, sface);
            word_put(&spec, &w, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH, 4u);
            spec.nwords = w;
            frontier = lay_spec(band, sizeof(band), frontier, &spec, 0, 0u);
            check(frontier != 0u, "the scalar Impl lays");
        }
        /* the field object: layout.offset 4 + ref.face sface */
        uint64_t fld = 0u;
        check(pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &fld) == 0, "the field mints");
        {
            pymergetic_rxf_intrinsic_core_make_t spec;
            memset(&spec, 0, sizeof(spec));
            unsigned w = 0u;
            word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, fld);
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, 4u);
            word_put(&spec, &w, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_OFFSET, 4u);
            word_put(&spec, &w, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_REF_FACE, sface);
            spec.nwords = w;
            frontier = lay_spec(band, sizeof(band), frontier, &spec, (const uint8_t *)"dst", 3u);
            check(frontier != 0u, "the field object lays");
        }
        /* the base + instance: the base value object's word names
         * the instance; the instance holds a 16-byte payload */
        uint64_t base_id = 0u;
        uint64_t inst_id = 0u;
        check(
            pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &base_id) == 0
                && pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &inst_id) == 0,
            "the base/instance mint"
        );
        {
            uint64_t word = inst_id;
            pymergetic_rxf_intrinsic_core_make_t spec;
            memset(&spec, 0, sizeof(spec));
            unsigned w = 0u;
            word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, base_id);
            spec.nwords = w;
            const uint8_t *bytes = (const uint8_t *)&word;
            spec.len.payload = bytes;
            spec.len.payload_bytes = 8u;
            spec.len.payload_long = 1u;
            frontier = lay_spec(band, sizeof(band), frontier, &spec, 0, 0u);
            check(frontier != 0u, "the base object lays");
        }
        {
            uint8_t payload[16];
            memset(payload, 0, sizeof(payload));
            pymergetic_rxf_intrinsic_core_word_write(payload, 4u, 0x11111111u);
            pymergetic_rxf_intrinsic_core_word_write(payload + 4u, 4u, 0x22222222u);
            pymergetic_rxf_intrinsic_core_make_t spec;
            memset(&spec, 0, sizeof(spec));
            unsigned w = 0u;
            word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, inst_id);
            spec.nwords = w;
            spec.len.payload = payload;
            spec.len.payload_bytes = sizeof(payload);
            spec.len.payload_long = 1u;
            frontier = lay_spec(band, sizeof(band), frontier, &spec, 0, 0u);
            check(frontier != 0u, "the instance lays");
        }
        check(
            pymergetic_rxf_intrinsic_bootstrap_setup(band, sizeof(band), frontier, 0x40000000u)
                == 0,
            "setup: the field proof resolves"
        );
        check(
            pymergetic_rxf_intrinsic_flow_value_word_write(band, sizeof(band), base_id, inst_id)
                == 0,
            "the base binds the instance"
        );
        /* field.get: read the dst word (offset 4, width 4) */
        {
            uint64_t stream[7];
            stream[0] = 0u; /* CALL */
            stream[1] = 13u; /* field.get */
            stream[2] = 2u;
            stream[3] = base_id;
            stream[4] = fld;
            stream[5] = r_id;
            stream[6] = 3u;
            uint64_t face_id = 0u;
            uint64_t impl_id = 0u;
            check(
                pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &face_id) == 0
                    && pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &impl_id) == 0,
                "the field.get caller mints"
            );
            {
                pymergetic_rxf_intrinsic_core_make_t spec;
                memset(&spec, 0, sizeof(spec));
                unsigned w = 0u;
                word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, face_id);
                word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, 4u);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, impl_id);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, impl_id);
                spec.nwords = w;
                frontier = lay_spec(band, sizeof(band), frontier, &spec, 0, 0u);
                check(frontier != 0u, "the field.get Face lays");
            }
            {
                pymergetic_rxf_intrinsic_core_make_t spec;
                memset(&spec, 0, sizeof(spec));
                unsigned w = 0u;
                word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, impl_id);
                word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, face_id);
                word_put(&spec, &w, 3u, 0x40u, 0u);
                word_put(&spec, &w, 3u, 0x80u, 0u);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, impl_id);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, impl_id);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, face_id);
                word_put(&spec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT, 1u);
                spec.nwords = w;
                uint8_t pairs[16u];
                pymergetic_rxf_intrinsic_core_word_write(pairs, 8u, 13u);
                pymergetic_rxf_intrinsic_core_word_write(pairs + 8u, 8u, door_impls[13u]);
                spec.pairs = pairs;
                spec.pairs_bytes = 16u;
                spec.len.payload = (const uint8_t *)stream;
                spec.len.payload_bytes = sizeof(stream);
                spec.len.payload_long = 1u;
                frontier = lay_spec(band, sizeof(band), frontier, &spec, 0, 0u);
                check(frontier != 0u, "the field.get Impl lays");
            }
            check(
                pymergetic_rxf_intrinsic_bootstrap_setup(band, sizeof(band), frontier, 0x40000000u)
                    == 0,
                "setup: the field.get caller resolves"
            );
            pymergetic_rxf_intrinsic_flow_ran_t ran;
            check(
                pymergetic_rxf_intrinsic_flow_run_of(
                    band, sizeof(band), impl_id, 0, 0, 100u, 40u, &ran
                )
                    == 0,
                "field.get runs"
            );
            check(ran.ended != 0, "field.get returns");
            uint64_t got = 0u;
            check(
                pymergetic_rxf_intrinsic_flow_value_word(band, sizeof(band), r_id, &got) == 0,
                "field.get answers"
            );
            check_eq_u64(got, 0x22222222u, "field.get: the dst word answers");
        }

        /* field.set: write 0x33333333 into the dst word, answer it */
        {
            check(
                pymergetic_rxf_intrinsic_flow_value_word_write(
                    band, sizeof(band), b_id, 0x33333333u
                )
                    == 0,
                "field.set binds the value"
            );
            uint64_t stream[8];
            stream[0] = 0u; /* CALL */
            stream[1] = 14u; /* field.set */
            stream[2] = 3u;
            stream[3] = base_id;
            stream[4] = fld;
            stream[5] = b_id;
            stream[6] = r_id;
            stream[7] = 3u; /* RETURN */
            uint64_t face_id = 0u;
            uint64_t impl_id = 0u;
            check(
                pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &face_id) == 0
                    && pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &impl_id) == 0,
                "the field.set caller mints"
            );
            {
                pymergetic_rxf_intrinsic_core_make_t spec;
                memset(&spec, 0, sizeof(spec));
                unsigned w = 0u;
                word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, face_id);
                word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, 4u);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, impl_id);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, impl_id);
                spec.nwords = w;
                frontier = lay_spec(band, sizeof(band), frontier, &spec, 0, 0u);
                check(frontier != 0u, "the field.set Face lays");
            }
            {
                pymergetic_rxf_intrinsic_core_make_t spec;
                memset(&spec, 0, sizeof(spec));
                unsigned w = 0u;
                word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, impl_id);
                word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, face_id);
                word_put(&spec, &w, 3u, 0x40u, 0u);
                word_put(&spec, &w, 3u, 0x80u, 0u);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, impl_id);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, impl_id);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, face_id);
                word_put(&spec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT, 1u);
                spec.nwords = w;
                uint8_t pairs[16u];
                pymergetic_rxf_intrinsic_core_word_write(pairs, 8u, 14u);
                pymergetic_rxf_intrinsic_core_word_write(pairs + 8u, 8u, door_impls[14u]);
                spec.pairs = pairs;
                spec.pairs_bytes = 16u;
                spec.len.payload = (const uint8_t *)stream;
                spec.len.payload_bytes = sizeof(stream);
                spec.len.payload_long = 1u;
                frontier = lay_spec(band, sizeof(band), frontier, &spec, 0, 0u);
                check(frontier != 0u, "the field.set Impl lays");
            }
            check(
                pymergetic_rxf_intrinsic_bootstrap_setup(band, sizeof(band), frontier, 0x40000000u)
                    == 0,
                "setup: the field.set caller resolves"
            );
            pymergetic_rxf_intrinsic_flow_ran_t ran;
            check(
                pymergetic_rxf_intrinsic_flow_run_of(
                    band, sizeof(band), impl_id, 0, 0, 100u, 40u, &ran
                )
                    == 0,
                "field.set runs"
            );
            check(ran.ended != 0, "field.set returns");
            /* the instance's dst word now holds the written word */
            size_t inst_off = 0u;
            check(
                pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), inst_id, &inst_off)
                    == 0,
                "the instance resolves"
            );
            pymergetic_rxf_intrinsic_core_layout_t ilay;
            check(
                pymergetic_rxf_intrinsic_core_layout_read(band + inst_off, &ilay) == 0,
                "the instance reads"
            );
            uint64_t wrote = pymergetic_rxf_intrinsic_core_word_read(
                band + inst_off + ilay.payload_off + 4u, 4u
            );
            check_eq_u64(wrote, 0x33333333u, "field.set: the dst word holds the written value");
        }
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("op_doors: all samples pass\n");
    return 0;
}
