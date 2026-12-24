/* The re-point proof on the C seats (round 15 — code.md's
 * alias-table law).
 *
 * The same proof tests/test_rxf_lower.py's test_the_repoint_proof
 * runs, here through the C faces (built as C11 and as C++20 —
 * the seats law): a NEW EDITION of word.gt — the inverted compare
 * (a < b), its binary emitted from its own unit text — lands
 * beside the old Impl, a current move points the door's Face at
 * it, and the SAME lowered length_of stream answers DIFFERENTLY:
 * the original compare answers 0 (100 > 1500 is false — the run
 * returns the length); the inverted edition answers 1 (100 <
 * 1500) — the SAME bytes refuse TooLong.
 *
 * The band wiring (the op cluster under pymergetic.rxf.intrinsic
 * .op, every door a Face + Impl + Binary emitted from the door's
 * own unit text) mirrors the python seat's build_lower_band.
 */

#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/bootstrap/setup.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/intrinsic/core/find.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/edition/move.h"
#include "pymergetic/rxf/intrinsic/flow/__init__.h"
#include "pymergetic/rxf/intrinsic/flow/lower.h"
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

/* the tour subset (docs/samples/echo_subset.rx, verbatim) */
static const char SUBSET[] =
    "\"\"\"Echo: bounce a packet back to where it came from.\"\"\"\n"
    "\n"
    "from pymergetic.rxf.types.uint import u16, u32\n"
    "\n"
    "u16 MTU = 1500\n"
    "\"\"\"Largest payload in bytes.\"\"\"\n"
    "\n"
    "## The window check below is the MTU guard: notes are objects, children\n"
    "## of this module, and print back at their place in the bag.\n"
    "\n"
    "struct Packet:\n"
    "    \"\"\"One datagram.\"\"\"\n"
    "    u32 src\n"
    "    u32 dst\n"
    "    u16 length\n"
    "\n"
    "def swap(Packet self):\n"
    "    \"\"\"Swap the two addresses in place.\"\"\"\n"
    "    u32 tmp = self.src\n"
    "    self.src = self.dst\n"
    "    self.dst = tmp\n"
    "\n"
    "def u16 length_of(Packet p) recursion none:\n"
    "    \"\"\"The wire length, refused past the MTU.\"\"\"\n"
    "    if p.length > MTU:\n"
    "        refuse TooLong\n"
    "    return p.length\n";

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

/* the op door unit texts (the op cluster's own bodies) */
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

/* THE OP WIRING: intrinsic(8) -> op(9) under rxf(2), every door a
 * Face + Impl + Binary. Answers the frontier; 0 on a failure. */
static size_t wire_op_cluster(uint8_t *band, size_t cap, size_t frontier, size_t *offs) {
    /* the module nodes */
    static const struct {
        uint64_t id;
        const char *name;
        uint64_t parent;
        uint64_t head;
        uint64_t count;
    } mods[2] = {
        {8u, "intrinsic", 2u, 9u, 1u},
        {9u, "op", 8u, 0u, 0u},
    };
    size_t op_node_off = 0u;
    for (unsigned i = 0u; i < 2u; ++i) {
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
        if (mods[i].id == 9u) {
            op_node_off = frontier;
        }
        offs[mods[i].id] = frontier;
        frontier = lay_spec(
            band, cap, frontier, &lspec, (const uint8_t *)mods[i].name, strlen(mods[i].name)
        );
        if (frontier == 0u) {
            return 0u;
        }
    }
    /* rxf's bag gains intrinsic; the item ring splices it in */
    if (pymergetic_rxf_intrinsic_core_word_set(
            band + offs[2], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 8u
        )
        != 0
        || pymergetic_rxf_intrinsic_core_word_set(
               band + offs[2], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 2u
           )
            != 0
        || pymergetic_rxf_intrinsic_core_word_set(
               band + offs[3], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 8u
           )
            != 0
        || pymergetic_rxf_intrinsic_core_word_set(
               band + offs[8], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 3u
           )
            != 0
        || pymergetic_rxf_intrinsic_core_word_set(
               band + offs[8], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 3u
           )
            != 0
        || pymergetic_rxf_intrinsic_core_word_set(
               band + offs[3], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 8u
           )
            != 0) {
        return 0u;
    }
    /* the doors */
    static size_t face_offs[16];
    static uint64_t face_ids[16];
    for (unsigned s = 0u; s < 16u; ++s) {
        const char *door = DOORS[s].name;
        pymergetic_rxf_intrinsic_compiler_function_t fn;
        if (pymergetic_rxf_intrinsic_compiler_parse(
                (const uint8_t *)DOORS[s].text, strlen(DOORS[s].text), &fn
            )
            != 0) {
            return 0u;
        }
        pymergetic_rxf_intrinsic_compiler_emitted_t em;
        if (pymergetic_rxf_intrinsic_compiler_emit(PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64, &fn, 0, 0, 0, 0, 0, &em) != 0) {
            return 0u;
        }
        uint64_t face_id = 0u;
        uint64_t impl_id = 0u;
        uint64_t bin_id = 0u;
        if (pymergetic_rxf_intrinsic_index_mint(band, cap, &face_id) != 0
            || pymergetic_rxf_intrinsic_index_mint(band, cap, &impl_id) != 0
            || pymergetic_rxf_intrinsic_index_mint(band, cap, &bin_id) != 0) {
            return 0u;
        }
        /* the Face */
        {
            pymergetic_rxf_intrinsic_core_make_t lspec;
            memset(&lspec, 0, sizeof(lspec));
            unsigned w = 0u;
            word_put(&lspec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, face_id);
            word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, face_id);
            word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, face_id);
            word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, 9u);
            word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, impl_id);
            word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u);
            word_put(
                &lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, impl_id
            );
            lspec.nwords = w;
            face_offs[s] = frontier;
            face_ids[s] = face_id;
            frontier = lay_spec(
                band, cap, frontier, &lspec, (const uint8_t *)door, strlen(door)
            );
            if (frontier == 0u) {
                return 0u;
            }
        }
        /* the Impl: the binary pair after the words */
        {
            pymergetic_rxf_intrinsic_core_make_t lspec;
            memset(&lspec, 0, sizeof(lspec));
            unsigned w = 0u;
            word_put(&lspec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, impl_id);
            word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, face_id);
            word_put(&lspec, &w, 3u, 0x40u, 0u);
            word_put(&lspec, &w, 3u, 0x80u, 0u);
            word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, impl_id);
            word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, impl_id);
            word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, face_id);
            word_put(&lspec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, 1u);
            lspec.nwords = w;
            static uint8_t pairs[16u];
            pymergetic_rxf_intrinsic_core_word_write(pairs, 8u, 40u);
            pymergetic_rxf_intrinsic_core_word_write(pairs + 8u, 8u, bin_id);
            lspec.pairs = pairs;
            lspec.pairs_bytes = 16u;
            frontier = lay_spec(band, cap, frontier, &lspec, 0, 0u);
            if (frontier == 0u) {
                return 0u;
            }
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
            frontier = lay_spec(band, cap, frontier, &lspec, 0, 0u);
            if (frontier == 0u) {
                return 0u;
            }
        }
    }
    /* op's bag + the door item ring (closed) */
    for (unsigned s = 0u; s < 16u; ++s) {
        uint64_t prev = (s == 0u) ? face_ids[15u] : face_ids[s - 1u];
        uint64_t next = (s == 15u) ? face_ids[0u] : face_ids[s + 1u];
        if (pymergetic_rxf_intrinsic_core_word_set(
                band + face_offs[s], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, prev
            )
            != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + face_offs[s], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, next
               )
                != 0) {
            return 0u;
        }
    }
    if (pymergetic_rxf_intrinsic_core_word_set(
            band + op_node_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, face_ids[0u]
        )
        != 0
        || pymergetic_rxf_intrinsic_core_word_set(
               band + op_node_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 16u
           )
            != 0) {
        return 0u;
    }
    return frontier;
}

int main(void) {
    static uint8_t band[32768];
    memset(band, 0, sizeof(band));
    size_t frontier = 0u;
    size_t offs[32] = {0u};

    /* the root: identity, a wide index, bag, border, world, magic */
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
            printf("%d failures\n", 1);
            return 1;
        }
        size_t off = 0u;
        if (pymergetic_rxf_intrinsic_band_write(band, sizeof(band), &frontier, buf, obj_len, &off)
            != 0) {
            printf("%d failures\n", 1);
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

    /* the tree nodes: pymergetic(1) rxf(2) types(3) uint(19) — the
     * module chain; u16(21)/u32(22) Faces with Impls 5/6 */
    {
        typedef struct {
            uint64_t id;
            const char *name;
            uint64_t parent;
            int kind; /* 0 module, 1 face, 2 impl */
            uint64_t impl;
        } node_spec_t;
        static const node_spec_t nodes[] = {
            {1u, "pymergetic", 0u, 0, 0u},
            {2u, "rxf", 1u, 0, 0u},
            {3u, "types", 2u, 0, 0u},
            {19u, "uint", 3u, 0, 0u},
            {21u, "u16", 19u, 1, 5u},
            {22u, "u32", 19u, 1, 6u},
            {5u, 0, 19u, 2, 21u},
            {6u, 0, 19u, 2, 22u},
            {7u, "echo_subset", 0u, 0, 0u},
        };
        for (unsigned i = 0u; i < sizeof(nodes) / sizeof(nodes[0]); ++i) {
            const node_spec_t *n = &nodes[i];
            pymergetic_rxf_intrinsic_core_make_t lspec;
            memset(&lspec, 0, sizeof(lspec));
            unsigned w = 0u;
            word_put(&lspec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, n->id);
            word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, n->id);
            word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, n->id);
            word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, n->parent);
            if (n->kind == 0) {
                uint64_t head = 0u;
                uint64_t count = 0u;
                if (n->id == 1u) {
                    head = 2u;
                    count = 1u;
                } else if (n->id == 2u) {
                    head = 3u;
                    count = 1u;
                } else if (n->id == 3u) {
                    head = 19u;
                    count = 1u;
                } else if (n->id == 19u) {
                    head = 21u;
                    count = 2u;
                }
                word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, head);
                word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, count);
            } else if (n->kind == 1) {
                word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, n->impl);
                word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u);
                word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, n->impl);
            } else {
                word_put(&lspec, &w, 3u, 0x40u, 0u);
                word_put(&lspec, &w, 3u, 0x80u, 0u);
                word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, n->id);
                word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, n->id);
                word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, n->impl);
                if (n->id == 5u) {
                    word_put(&lspec, &w, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH, 2u);
                } else if (n->id == 6u) {
                    word_put(&lspec, &w, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH, 4u);
                }
            }
            lspec.nwords = w;
            offs[n->id] = frontier;
            size_t name_len = (n->name != 0) ? strlen(n->name) : 0u;
            frontier = lay_spec(
                band, sizeof(band), frontier, &lspec,
                (name_len != 0u) ? (const uint8_t *)n->name : 0, name_len
            );
            if (frontier == 0u) {
                printf("%d failures\n", 1);
                return 1;
            }
        }
        /* the u16/u32 item ring */
        if (pymergetic_rxf_intrinsic_core_word_set(
                band + offs[21], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 22u
            )
            != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + offs[21], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 22u
               )
                != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + offs[22], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 21u
               )
                != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + offs[22], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 21u
               )
                != 0) {
            printf("%d failures\n", 1);
            return 1;
        }
    }

    /* the op cluster */
    frontier = wire_op_cluster(band, sizeof(band), frontier, offs);
    check(frontier != 0u, "the op cluster wires");

    check(
        pymergetic_rxf_intrinsic_bootstrap_setup(band, sizeof(band), frontier, 0x40000000u) == 0,
        "setup: the pairs build"
    );

    /* the lowering */
    pymergetic_rxf_intrinsic_flow_lowered_t made;
    int rc = pymergetic_rxf_intrinsic_flow_lower(
        band, sizeof(band), &frontier, 7u, (const uint8_t *)SUBSET, sizeof(SUBSET) - 1u, &made
    );
    check(rc == 0, "lower: the door answers");
    check_eq_u64(made.refuse, 0u, "lower: the subset lowers");
    if (made.refuse != 0u || rc != 0) {
        printf("%d failures\n", failures);
        return 1;
    }

    /* a Packet instance with length 100 — BELOW the MTU */
    uint64_t pkt_id = 0u;
    check(pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &pkt_id) == 0, "the instance mints");
    {
        pymergetic_rxf_intrinsic_core_make_t spec;
        memset(&spec, 0, sizeof(spec));
        unsigned w = 0u;
        word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, pkt_id);
        spec.nwords = w;
        uint8_t payload[16];
        memset(payload, 0, sizeof(payload));
        pymergetic_rxf_intrinsic_core_word_write(payload, 4u, 0x11111111u);
        pymergetic_rxf_intrinsic_core_word_write(payload + 4u, 4u, 0x22222222u);
        pymergetic_rxf_intrinsic_core_word_write(payload + 8u, 2u, 100u);
        spec.len.payload = payload;
        spec.len.payload_bytes = sizeof(payload);
        spec.len.payload_long = 1u;
        static uint8_t obj[8192];
        size_t obj_len = 0u;
        check(pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) == 0, "the instance measures");
        check(pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj)) == 0, "the instance writes");
        size_t pkt_off = 0u;
        check(
            pymergetic_rxf_intrinsic_band_write(
                band, sizeof(band), &frontier, obj, obj_len, &pkt_off
            )
                == 0,
            "the instance lays"
        );
    }
    check(
        pymergetic_rxf_intrinsic_bootstrap_setup(band, sizeof(band), frontier, 0x40000000u) == 0,
        "setup: the instance resolves"
    );

    /* length_of's Impl (the module's bag walk) */
    uint64_t fn_impl = 0u;
    {
        uint64_t cur = 0u;
        uint64_t count = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(
                band + offs[7], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &cur
            )
            != 0
            || pymergetic_rxf_intrinsic_core_word_get(
                   band + offs[7], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &count
               )
                != 0) {
            printf("FAIL: the module bag reads\n");
            ++failures;
        } else {
            uint64_t face_cur = 0u;
            int found = 0;
            for (uint64_t i = 0u; i < count && cur != 0u; ++i) {
                size_t coff = 0u;
                if (pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), cur, &coff) != 0) {
                    break;
                }
                uint8_t nbuf[64];
                int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                    band + coff, pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf)
                );
                if (got > 0 && strncmp((const char *)nbuf, "length_of", (size_t)got) == 0
                    && (size_t)got == strlen("length_of")) {
                    if (pymergetic_rxf_intrinsic_core_word_get(
                            band + coff, 4u,
                            PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, &face_cur
                        )
                        == 0) {
                        found = 1;
                    }
                    break;
                }
                if (pymergetic_rxf_intrinsic_core_word_get(
                        band + coff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur
                    )
                    != 0) {
                    break;
                }
            }
            check(found, "the length_of Face hangs under the module");
            fn_impl = face_cur;
        }
    }

    /* the param binding (a0 of the first call) */
    {
        size_t fn_impl_off = 0u;
        check(
            pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), fn_impl, &fn_impl_off) == 0,
            "the length_of Impl resolves"
        );
        pymergetic_rxf_intrinsic_core_layout_t lay;
        check(
            pymergetic_rxf_intrinsic_core_layout_read(band + fn_impl_off, &lay) == 0,
            "the length_of Impl reads"
        );
        const uint64_t *words = (const uint64_t *)(band + fn_impl_off + lay.payload_off);
        check(
            pymergetic_rxf_intrinsic_flow_value_word_write(band, sizeof(band), words[3], pkt_id)
                == 0,
            "the param binds the instance"
        );
    }

    /* RUN 1: the original word.gt — 100 > 1500 answers 0, the run
     * returns the length (NOT refused) */
    pymergetic_rxf_intrinsic_flow_ran_t ran1;
    check(
        pymergetic_rxf_intrinsic_flow_run_of(
            band, sizeof(band), fn_impl, 0, 0, 200u, 40u, &ran1
        )
            == 0,
        "run 1: the pure-band stream runs"
    );
    check(ran1.ended != 0, "run 1: the stream returns");
    check_eq_u64(ran1.last_word, 100u, "run 1: answers the length — not refused");

    /* THE RE-POINT: a NEW EDITION of word.gt — the inverted compare
     * (a < b) — lands beside the old Impl, the current moves. */
    {
        /* the door's Face through the tree */
        size_t gt_face_off = 0u;
        static const char GT_PATH[] = "pymergetic.rxf.intrinsic.op.word_gt";
        check(
            pymergetic_rxf_intrinsic_core_find(
                band, sizeof(band), (const uint8_t *)GT_PATH, sizeof(GT_PATH) - 1u, &gt_face_off
            )
                == 0,
            "find: the word_gt Face resolves"
        );
        uint64_t gt_face_id = 0u;
        uint64_t gt_old_impl = 0u;
        {
            size_t place = 0u;
            pymergetic_rxf_intrinsic_core_layout_t flay;
            check(
                pymergetic_rxf_intrinsic_core_layout_read(band + gt_face_off, &flay) == 0,
                "the word_gt Face reads"
            );
            check(
                pymergetic_rxf_intrinsic_core_word_place(
                    &flay, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &place
                )
                    == 0,
                "the Face's me place"
            );
            gt_face_id = pymergetic_rxf_intrinsic_core_word_read(band + gt_face_off + place, 8u);
            check(
                pymergetic_rxf_intrinsic_core_word_place(
                    &flay, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, &place
                )
                    == 0,
                "the Face's current place"
            );
            gt_old_impl = pymergetic_rxf_intrinsic_core_word_read(band + gt_face_off + place, 8u);
        }

        /* the inverted binary (a < b), emitted from its own text */
        static const char INV[] = "uint64_t f(uint64_t a, uint64_t b) { return a < b; }";
        pymergetic_rxf_intrinsic_compiler_function_t fn;
        pymergetic_rxf_intrinsic_compiler_emitted_t em;
        check(
            pymergetic_rxf_intrinsic_compiler_parse(
                (const uint8_t *)INV, sizeof(INV) - 1u, &fn
            )
                == 0,
            "parse: the inverted compare reads"
        );
        check(
            pymergetic_rxf_intrinsic_compiler_emit(PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64, &fn, 0, 0, 0, 0, 0, &em) == 0,
            "emit: the inverted compare lowers"
        );

        /* the new edition's Impl + Binary: laid with make (the
         * binary pair rides the pair list — edition.make's extra
         * words carry the words, the pairs need the raw bytes, so
         * the test lays the objects the writer's way) */
        uint64_t inv_impl_id = 0u;
        uint64_t inv_bin_id = 0u;
        check(
            pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &inv_impl_id) == 0
                && pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &inv_bin_id) == 0,
            "the edition ids mint"
        );
        /* the Binary */
        {
            pymergetic_rxf_intrinsic_core_make_t spec;
            memset(&spec, 0, sizeof(spec));
            unsigned w = 0u;
            word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, inv_bin_id);
            word_put(&spec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ARCH, 40u);
            word_put(&spec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY, 0u);
            word_put(&spec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, 0u);
            word_put(
                &spec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_EDITION_BIND, inv_impl_id
            );
            spec.nwords = w;
            spec.len.payload = em.code;
            spec.len.payload_bytes = em.code_len;
            spec.len.payload_long = 1u;
            frontier = lay_spec(band, sizeof(band), frontier, &spec, 0, 0u);
            check(frontier != 0u, "the inverted Binary lays");
        }
        /* the Impl: the ring words (edition.make's law: self-closed
         * until the ring insert — the current move is the proof's
         * move; the honest edition ring insert is edition.make's
         * business, the test lays the objects and moves current) */
        {
            pymergetic_rxf_intrinsic_core_make_t spec;
            memset(&spec, 0, sizeof(spec));
            unsigned w = 0u;
            word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, inv_impl_id);
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, gt_face_id);
            word_put(&spec, &w, 3u, 0x40u, 0u);
            word_put(&spec, &w, 3u, 0x80u, 0u);
            word_put(
                &spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, inv_impl_id
            );
            word_put(
                &spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, inv_impl_id
            );
            word_put(
                &spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, gt_face_id
            );
            word_put(&spec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, 1u);
            spec.nwords = w;
            static uint8_t pairs[16u];
            pymergetic_rxf_intrinsic_core_word_write(pairs, 8u, 40u);
            pymergetic_rxf_intrinsic_core_word_write(pairs + 8u, 8u, inv_bin_id);
            spec.pairs = pairs;
            spec.pairs_bytes = 16u;
            frontier = lay_spec(band, sizeof(band), frontier, &spec, 0, 0u);
            check(frontier != 0u, "the inverted Impl lays");
        }
        check(
            pymergetic_rxf_intrinsic_bootstrap_setup(band, sizeof(band), frontier, 0x40000000u)
                == 0,
            "setup: the edition resolves"
        );

        /* THE MOVE: current names the inverted edition */
        check(
            pymergetic_rxf_intrinsic_edition_move(band, sizeof(band), gt_face_id, inv_impl_id)
                == 0,
            "move: current swings to the inverted edition"
        );
        (void)gt_old_impl;

        /* RUN 2: the SAME lowered bytes — the inverted compare
         * answers 1 (100 < 1500), the branch refuses TooLong */
        pymergetic_rxf_intrinsic_flow_ran_t ran2;
        check(
            pymergetic_rxf_intrinsic_flow_run_of(
                band, sizeof(band), fn_impl, 0, 0, 200u, 40u, &ran2
            )
                == 0,
            "run 2: the same stream runs"
        );
        check(ran2.ended != 0, "run 2: the stream returns");
        /* the refuse word landed in the status object — the run's
         * last word names the refusal (TooLong's word) */
        check(
            ran2.last_word != 100u,
            "run 2: the re-pointed compare refuses — the SAME bytes answer differently"
        );
        check(ran2.last_word != 0u, "run 2: the refusal word is not 0");
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("op_repoint: all samples pass\n");
    return 0;
}
