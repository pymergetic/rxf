/* The read door on the C seats: .rx text to band objects.
 *
 * Round 13 (docs/specs/architecture/language.md — the lowering):
 * flow.lower lays the tour subset (docs/samples/echo_subset.rx)
 * onto the band — the doc, the imports (referring, through
 * find), the const, the struct (Face + Impl with layout.width +
 * field.count + the field objects carrying offset/ref/marker),
 * the defs (Face + Impl whose payload IS the step stream) — and
 * the stream RUNS: swap(p) swaps the instance's words through
 * the operator slots, length_of(p) past the MTU refuses with
 * the TooLong word in the status object.
 *
 * Mirrors tests/test_rxf_lower.py. Built and run by
 * tests/test_rxf_lower_c.py in C11 and C++20.
 */

#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/bootstrap/setup.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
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

/* a word setter (the C++20 seat refuses compound literals — the
 * same law the other C seats follow) */
static void word_put(
    pymergetic_rxf_intrinsic_core_make_t *spec, unsigned *w, unsigned caps_k, uint8_t bit,
    uint64_t value
) {
    spec->words[*w].caps_k = caps_k;
    spec->words[*w].bit = bit;
    spec->words[*w].value = value;
    ++*w;
}

/* the subset text (docs/samples/echo_subset.rx, verbatim) */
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

/* lay one object at the frontier; answers the new frontier (0: fail) */
static size_t lay_spec(
    uint8_t *band, size_t cap, size_t frontier,
    const pymergetic_rxf_intrinsic_core_make_t *spec_in, const uint8_t *name, size_t name_len
) {
    pymergetic_rxf_intrinsic_core_make_t spec = *spec_in;
    if (name != 0) {
        spec.len.name_len_is_set = 1u;
        spec.len.name = name;
        spec.len.name_bytes = name_len;
    }
    size_t obj_len = 0u;
    if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
        return 0u;
    }
    static uint8_t buf[8192];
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

/* the band: root + pymergetic.rxf.types.uint (u16 21/u32 22 with
 * Impls 5/6) + the echo_subset module (7) — the same tree the
 * python test builds; answers the frontier, the offsets of u16/
 * u32 and the module's offset through the out params */
static int build_band(
    uint8_t *band, size_t cap, size_t *out_frontier, size_t *out_u16_off,
    size_t *out_u32_off, size_t *out_module_off
) {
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
        if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_core_make_write(&spec, buf, sizeof(buf)) != 0) {
            return -1;
        }
        size_t off = 0u;
        if (pymergetic_rxf_intrinsic_band_write(band, cap, &frontier, buf, obj_len, &off) != 0) {
            return -1;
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
        if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_core_make_write(&spec, abuf, sizeof(abuf)) != 0) {
            return -1;
        }
        size_t off2 = 0u;
        if (pymergetic_rxf_intrinsic_band_write(band, cap, &frontier, abuf, obj_len, &off2) != 0) {
            return -1;
        }
    }

    /* the tree nodes */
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
    size_t offs[32] = {0u}; /* the offsets by id (the tree's ids < 32) */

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
            /* the scalar Impls carry layout.width (2: u16, 4: u32) —
             * the type Impl's own word (language.md — the layout
             * family) */
            if (n->id == 5u) {
                word_put(
                    &lspec, &w, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH, 2u
                );
            } else if (n->id == 6u) {
                word_put(
                    &lspec, &w, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH, 4u
                );
            }
        }
        lspec.nwords = w;
        const uint8_t *nm = (const uint8_t *)n->name;
        size_t name_len = (n->name != 0) ? strlen(n->name) : 0u;
        size_t before = frontier;
        frontier = lay_spec(band, cap, frontier, &lspec, (name_len != 0u) ? nm : 0, name_len);
        if (frontier == 0u) {
            return -1;
        }
        if ((size_t)n->id < 32u) {
            offs[n->id] = before;
        }
    }

    /* the u16/u32 item ring */
    if (pymergetic_rxf_intrinsic_core_word_set(band + offs[21], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 22u)
        != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_set(band + offs[21], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 22u)
        != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_set(band + offs[22], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 21u)
        != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_word_set(band + offs[22], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 21u)
        != 0) {
        return -1;
    }

    /* THE OP CLUSTER (round 15 — the same wiring the python seat's
     * build_lower_band lays): intrinsic(8) -> op(9) under rxf(2),
     * every door a Face + Impl + Binary; the Binary's payload is
     * the DOOR'S OWN UNIT TEXT emitted to x86_64 by the floor
     * compiler. The lowering's alias pairs resolve these Faces;
     * the runner calls these binaries. */
    {
        /* the module nodes: rxf's bag gains intrinsic */
        if (pymergetic_rxf_intrinsic_core_word_set(
                band + offs[2], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 8u
            )
            != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + offs[2], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 2u
               )
                != 0) {
            return -1;
        }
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
            word_put(
                &lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, mods[i].parent
            );
            word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, mods[i].head);
            word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, mods[i].count);
            lspec.nwords = w;
            if (mods[i].id == 9u) {
                op_node_off = frontier;
            }
            offs[mods[i].id] = frontier;
            const uint8_t *nm = (const uint8_t *)mods[i].name;
            frontier = lay_spec(band, cap, frontier, &lspec, nm, strlen(mods[i].name));
            if (frontier == 0u) {
                return -1;
            }
        }
        /* splice intrinsic into rxf's item ring (rxf held types) */
        if (pymergetic_rxf_intrinsic_core_word_set(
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
            return -1;
        }

        /* the door unit texts — one per operator (the op
         * cluster's own bodies) */
        static const struct {
            const char *name;
            const char *text;
        } doors[16] = {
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
        uint64_t op_head = 0u;
        uint64_t op_count = 0u;
        static size_t face_offs[16];
        static uint64_t face_ids[16];
        for (unsigned s = 0u; s < 16u; ++s) {
            const char *door = doors[s].name;
            /* emit the binary for x86_64 */
            pymergetic_rxf_intrinsic_compiler_function_t fn;
            if (pymergetic_rxf_intrinsic_compiler_parse(
                    (const uint8_t *)doors[s].text, strlen(doors[s].text), &fn
                )
                != 0) {
                return -1;
            }
            pymergetic_rxf_intrinsic_compiler_emitted_t em;
            if (pymergetic_rxf_intrinsic_compiler_emit(PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64, &fn, 0, 0, 0, 0, 0, &em) != 0) {
                return -1;
            }
            /* mint the family: face, impl, binary */
            uint64_t face_id = 0u;
            uint64_t impl_id = 0u;
            uint64_t bin_id = 0u;
            if (pymergetic_rxf_intrinsic_index_mint(band, cap, &face_id) != 0
                || pymergetic_rxf_intrinsic_index_mint(band, cap, &impl_id) != 0
                || pymergetic_rxf_intrinsic_index_mint(band, cap, &bin_id) != 0) {
                return -1;
            }
            /* the Face under op(9) */
            {
                pymergetic_rxf_intrinsic_core_make_t lspec;
                memset(&lspec, 0, sizeof(lspec));
                unsigned w = 0u;
                word_put(&lspec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, face_id);
                word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, face_id);
                word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, face_id);
                word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, 9u);
                word_put(
                    &lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, impl_id
                );
                word_put(
                    &lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u
                );
                word_put(
                    &lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                    impl_id
                );
                lspec.nwords = w;
                face_offs[s] = frontier;
                face_ids[s] = face_id;
                frontier = lay_spec(
                    band, cap, frontier, &lspec, (const uint8_t *)door, strlen(door)
                );
                if (frontier == 0u) {
                    return -1;
                }
                ++op_count;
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
                frontier = lay_spec(band, cap, frontier, &lspec, 0, 0u);
                if (frontier == 0u) {
                    return -1;
                }
            }
            /* the Binary: arch/entry/use/edition + the payload */
            {
                pymergetic_rxf_intrinsic_core_make_t lspec;
                memset(&lspec, 0, sizeof(lspec));
                unsigned w = 0u;
                word_put(&lspec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, bin_id);
                word_put(&lspec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ARCH, 40u);
                word_put(&lspec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY, 0u);
                word_put(&lspec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, 0u);
                word_put(
                    &lspec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_EDITION_BIND, impl_id
                );
                lspec.nwords = w;
                lspec.len.payload = em.code;
                lspec.len.payload_bytes = em.code_len;
                lspec.len.payload_long = 1u;
                frontier = lay_spec(band, cap, frontier, &lspec, 0, 0u);
                if (frontier == 0u) {
                    return -1;
                }
            }
        }
        /* op's bag words + the door item ring (closed: head =
         * first face, tail = last face, prev/next pairwise) */
        {
            op_head = face_ids[0];
            for (unsigned s = 0u; s < 16u; ++s) {
                uint64_t prev = (s == 0u) ? face_ids[15u] : face_ids[s - 1u];
                uint64_t next = (s == 15u) ? face_ids[0u] : face_ids[s + 1u];
                if (pymergetic_rxf_intrinsic_core_word_set(
                        band + face_offs[s], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV,
                        prev
                    )
                    != 0
                    || pymergetic_rxf_intrinsic_core_word_set(
                           band + face_offs[s], 3u,
                           PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, next
                       )
                        != 0) {
                    return -1;
                }
            }
            /* op(9)'s bag: head + count — op's offset is the
             * second module node's lay (recorded in the loop) */
            size_t op_off = op_node_off;
            if (pymergetic_rxf_intrinsic_core_word_set(
                    band + op_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, op_head
                )
                != 0
                || pymergetic_rxf_intrinsic_core_word_set(
                       band + op_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, op_count
                   )
                    != 0) {
                return -1;
            }
        }
    }

    *out_frontier = frontier;
    *out_u16_off = offs[21];
    *out_u32_off = offs[22];
    *out_module_off = offs[7];
    return 0;
}


int main(void) {
    static uint8_t band[32768];
    memset(band, 0, sizeof(band));
    size_t frontier = 0u;
    size_t u16_off = 0u;
    size_t u32_off = 0u;
    size_t module_off = 0u;
    check(build_band(band, sizeof(band), &frontier, &u16_off, &u32_off, &module_off) == 0,
          "the band lays");
    (void)u16_off;
    (void)u32_off;
    check(
        pymergetic_rxf_intrinsic_bootstrap_setup(band, sizeof(band), frontier, 0x40000000u) == 0,
        "setup: the pairs build"
    );

    /* THE LOWERING */
    pymergetic_rxf_intrinsic_flow_lowered_t made;
    int rc = pymergetic_rxf_intrinsic_flow_lower(
        band, sizeof(band), &frontier, 7u, (const uint8_t *)SUBSET, sizeof(SUBSET) - 1u, &made
    );
    check(rc == 0, "lower: the door answers");
    check_eq_u64(made.refuse, 0u, "lower: the subset lowers");
    check(made.nobjects > 0u, "lower: objects laid");
    if (made.refuse != 0u || rc != 0) {
        printf("%d failures\n", failures);
        return 1;
    }

    /* the struct words: layout.width 10, field.count 3 */
    {
        size_t impl_off = 0u;
        check(
            pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), made.struct_impl_id, &impl_off)
                == 0,
            "the struct Impl resolves"
        );
        uint64_t width = 0u;
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band + impl_off, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH, &width
            )
                == 0,
            "layout.width reads"
        );
        check_eq_u64(width, 10u, "the struct width: 4+4+2");
        uint64_t nfields = 0u;
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band + impl_off, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT,
                &nfields
            )
                == 0,
            "layout.field.count reads"
        );
        check_eq_u64(nfields, 3u, "the struct holds three fields");
    }

    /* THE SWAP RUN: a Packet instance, the param binding, the run */
    {
        /* the instance: identity.me + a 16-byte payload (src, dst,
         * length) — the fields at the layout's offsets */
        uint64_t pkt_id = 0u;
        check(pymergetic_rxf_intrinsic_index_mint(band, sizeof(band), &pkt_id) == 0,
              "the instance id mints");
        pymergetic_rxf_intrinsic_core_make_t spec;
        memset(&spec, 0, sizeof(spec));
        unsigned ww = 0u;
        word_put(&spec, &ww, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, pkt_id);
        spec.nwords = ww;
        uint8_t payload[16];
        memset(payload, 0, sizeof(payload));
        pymergetic_rxf_intrinsic_core_word_write(payload, 4u, 0x11111111u);
        pymergetic_rxf_intrinsic_core_word_write(payload + 4u, 4u, 0x22222222u);
        pymergetic_rxf_intrinsic_core_word_write(payload + 8u, 2u, 100u);
        spec.len.payload = payload;
        spec.len.payload_bytes = sizeof(payload);
        spec.len.payload_long = 1u;
        static uint8_t obj[4096];
        size_t obj_len = 0u;
        check(pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) == 0,
              "the instance measures");
        check(pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj)) == 0,
              "the instance writes");
        size_t pkt_off = 0u;
        check(
            pymergetic_rxf_intrinsic_band_write(
                band, sizeof(band), &frontier, obj, obj_len, &pkt_off
            )
                == 0,
            "the instance lays"
        );
        /* the pairs must name the instance (the save law: what
         * lands must resolve) */
        check(
            pymergetic_rxf_intrinsic_bootstrap_setup(band, sizeof(band), frontier, 0x40000000u)
                == 0,
            "setup: the instance resolves"
        );

        /* swap's stream */
        size_t fn_impl_off = 0u;
        check(
            pymergetic_rxf_intrinsic_index_lookup(
                band, sizeof(band), made.first_fn_impl_id, &fn_impl_off
            )
                == 0,
            "the swap Impl resolves"
        );
        pymergetic_rxf_intrinsic_core_layout_t fn_lay;
        check(
            pymergetic_rxf_intrinsic_core_layout_read(band + fn_impl_off, &fn_lay) == 0,
            "the swap Impl reads"
        );
        const uint64_t *words = (const uint64_t *)(band + fn_impl_off + fn_lay.payload_off);

        /* the param binding: a0 of the first call (words[3]) */
        uint64_t param_id = words[3];
        check(
            pymergetic_rxf_intrinsic_flow_value_word_write(
                band, sizeof(band), param_id, pkt_id
            )
                == 0,
            "the param binds the instance"
        );

        /* THE RUN (run_of, answer_for NULL — round 15's pure-band
         * law): the Impl's payload is the stream, its alias pairs
         * are the table — the field.get/field.set calls resolve
         * to the op doors' binaries, the runner does the id/place
         * resolution, no python stand-in anywhere */
        pymergetic_rxf_intrinsic_flow_ran_t ran;
        check(
            pymergetic_rxf_intrinsic_flow_run_of(
                band, sizeof(band), made.first_fn_impl_id, 0, 0, 200u, 40u, &ran
            )
                == 0,
            "run: the pure-band swap stream runs"
        );
        check(ran.ended != 0, "run: the stream returns");

        /* THE SWAP PROOF */
        {
            pymergetic_rxf_intrinsic_core_layout_t pl;
            check(
                pymergetic_rxf_intrinsic_core_layout_read(band + pkt_off, &pl) == 0,
                "the instance reads"
            );
            uint64_t src = pymergetic_rxf_intrinsic_core_word_read(
                band + pkt_off + pl.payload_off, 4u
            );
            uint64_t dst = pymergetic_rxf_intrinsic_core_word_read(
                band + pkt_off + pl.payload_off + 4u, 4u
            );
            check_eq_u64(src, 0x22222222u, "swap: src holds the old dst");
            check_eq_u64(dst, 0x11111111u, "swap: dst holds the old src");
        }
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("lower: all samples pass\n");
    return 0;
}
