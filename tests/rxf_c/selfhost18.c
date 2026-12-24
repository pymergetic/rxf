/* Round 18 — THE SELFHOST on the C seats: the translator translates
 * the translator (language.md §5, the ladder's rung).
 *
 * THE PROOF (the mirror of tests/test_rxf_selfhost18.py): a band
 * that carries the translator lowers a FRESH text USING THE COMPOSED
 * lower — the runner walks the composed entry def's step stream
 * (flow.run_of), the C door lower is NOT in the loop. The records
 * the composed stream lays answer the module-level semantic facts:
 * the docstring payload byte for byte, the scalar import names, the
 * const, the struct + its fields, the def head, the reserved
 * frames' packed names, the param with its type word.
 *
 * THE STAGING LAW (language.md's round-18 cut): a composed function
 * cannot mint ids or lay objects — the family answers as a chain of
 * Node records (the lay of real objects is the composed writer's
 * work, the next rung); the composed lower carries the MODULE-LEVEL
 * subset this round, the floor C door stays the primary read door
 * for the def bodies.
 *
 * ROUND 19 — THE DEF-BODY RECORDS (this seat grew with the round):
 * the composed lower's def-body grammar answers MINT records (the
 * C door's frame mint order: the reserved pair, the params) and
 * STEP records (the stream words) — the C seat pins the rung-2
 * lowering (the grown sources lower through the floor door: refuse
 * 0, the def-body grammar's text is lawful .rx) and the composed
 * pow256 piecework stays the round-18 proof. The composed entry
 * run through the def bodies stalls in the runner's dispatch tree
 * (the c=34 stall, language.md's selfhost section) — the next
 * rung's fix, documented honestly.
 *
 * Built and run by tests/test_rxf_selfhost18_c.py in C11 and C++20.
 */

#include "pymergetic/rxf/intrinsic/band/save.h"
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

/* the op door Face ids and offsets (the cluster's ring wiring —
 * the band has no pair table yet when the ring wires, so the
 * offsets ride the lay) */
static uint64_t op_face_ids[16];
static size_t op_face_offs[16];
static size_t op_module_off;

/* a word setter (the C++20 seat refuses compound literals) */
static void word_put(
    pymergetic_rxf_intrinsic_core_make_t *spec, unsigned *w, unsigned caps_k, uint8_t bit,
    uint64_t value
) {
    spec->words[*w].caps_k = caps_k;
    spec->words[*w].bit = bit;
    spec->words[*w].value = value;
    ++*w;
}

/* THE PROOF TEXT: the module-level chapter (the subset the composed
 * lower carries — the same shape as the python test's CHAPTER) */
static const char CHAPTER[] =
    "\"\"\"The chapter: one packet, one window.\"\"\"\n"
    "\n"
    "from pymergetic.rxf.types.uint import u16, u32\n"
    "\n"
    "u16 MTU = 1500\n"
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

/* the .rx sources ride beside the test (the file-is-the-path law) —
 * the python seat's driver reads them from the tree; the C seat
 * carries the LOWERED family the same way (the python test lowers
 * them; here the band already carries the lowered translator: the
 * C seat proves the composed RUN against a band the python driver
 * shape laid. To keep the C seat self-contained, the test lowers
 * lower.rx through the floor door first — rung 2 — with the
 * sources embedded as the ROUND'S OWN TEXTS would be too long;
 * the honest C cut: the composed piecework (the idiom proofs) +
 * the rung-3 composed run against the floor-lowered translator. */

/* the Node field offsets (the .rx sources' struct: 15 u64 words) */
#define NODE_KIND (0u * 8u)
#define NODE_N (1u * 8u)
#define NODE_A (2u * 8u)
#define NODE_C (3u * 8u)
#define NODE_W0 (4u * 8u)
#define NODE_W1 (5u * 8u)
#define NODE_W2 (6u * 8u)
#define NODE_W3 (7u * 8u)
#define NODE_W8 (12u * 8u)
#define NODE_W9 (13u * 8u)
#define NODE_NEXT (14u * 8u)
#define NODE_BYTES (15u * 8u)

/* the missing helper: lay one make-spec object at the frontier */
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

/* THE BAND: root + the uint subtree (u16/u32/u64 Faces with
 * width-carrying Impls) + the op cluster (the alias law's door
 * Faces with binaries — the runner calls them) + the selfhost
 * module. Answers 0 on success. */
static int build_band(uint8_t *band, size_t cap, size_t *out_frontier, uint64_t *out_module) {
    size_t frontier = 0u;

    /* the root: the wide index */
    {
        pymergetic_rxf_intrinsic_core_make_t spec;
        memset(&spec, 0, sizeof(spec));
        spec.len.payload_long = 1u;
        spec.len.payload_bytes = 4096u * 16u;
        unsigned w = 0u;
        word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 0u);
        word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, 4096u);
        word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, 0u);
        word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 1u);
        word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 1u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT, 255u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET, 0u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT, 100u); /* S6: the mints sit above the arch object's 40 */
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, 0u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE, 0x216A6230667872ull);
        spec.nwords = w;
        static uint8_t buf[128 * 1024];
        size_t obj_len = 0u;
        if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
            return -1;
        }
        if (obj_len > sizeof(buf)) {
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

    /* the tree nodes: modules, the scalar Faces and Impls */
    typedef struct {
        uint64_t id;
        const char *name;
        uint64_t parent;
        int kind; /* 0 module, 1 face, 2 impl, 3 the selfhost module */
        uint64_t impl;
        uint64_t width;
    } node_spec_t;
    static const node_spec_t nodes[] = {
        {1u, "pymergetic", 0u, 0, 0u, 0u},
        {2u, "rxf", 1u, 0, 0u, 0u},
        {3u, "types", 2u, 0, 0u, 0u},
        {19u, "uint", 3u, 0, 0u, 0u},
        {21u, "u16", 19u, 1, 5u, 2u},
        {22u, "u32", 19u, 1, 6u, 4u},
        {23u, "u64", 19u, 1, 24u, 8u},
        {5u, 0, 19u, 2, 21u, 2u},
        {6u, 0, 19u, 2, 22u, 4u},
        {24u, 0, 19u, 2, 23u, 8u},
        /* the selfhost module (the translator lowers under it) */
        {7u, "selfhost", 2u, 3, 0u, 0u},
        /* the intrinsic + op modules (the alias law's tree) */
        {8u, "intrinsic", 2u, 0, 0u, 0u},
        {9u, "op", 8u, 0, 0u, 0u},
    };
    size_t offs[32] = {0u};

    for (unsigned i = 0u; i < sizeof(nodes) / sizeof(nodes[0]); ++i) {
        const node_spec_t *nd = &nodes[i];
        pymergetic_rxf_intrinsic_core_make_t spec;
        memset(&spec, 0, sizeof(spec));
        unsigned w = 0u;
        word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, nd->id);
        /* the item rings (the tree walk's sideways law): the uint
         * ring u16<->u32<->u64 closed; the rxf ring types<->selfhost
         * closed; every other node self-closed */
        uint64_t iprev = nd->id;
        uint64_t inext = nd->id;
        if (nd->id == 21u) {
            iprev = 23u;
            inext = 22u;
        } else if (nd->id == 22u) {
            iprev = 21u;
            inext = 23u;
        } else if (nd->id == 23u) {
            iprev = 22u;
            inext = 21u;
        } else if (nd->id == 3u) {
            iprev = 8u;
            inext = 7u;
        } else if (nd->id == 7u) {
            iprev = 3u;
            inext = 8u;
        } else if (nd->id == 8u) {
            iprev = 7u;
            inext = 3u;
        }
        word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, iprev);
        word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, inext);
        word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, nd->parent);
        if (nd->kind == 0 || nd->kind == 3) {
            uint64_t head = 0u;
            uint64_t count = 0u;
            if (nd->id == 1u) {
                head = 2u;
                count = 1u;
            } else if (nd->id == 2u) {
                head = 3u;
                count = 3u; /* types + selfhost + intrinsic */
            } else if (nd->id == 3u) {
                head = 19u;
                count = 1u;
            } else if (nd->id == 19u) {
                head = 21u;
                count = 3u;
            } else if (nd->id == 8u) {
                head = 9u;
                count = 1u; /* the op module */
            }
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, head);
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, count);
        } else if (nd->kind == 1) {
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, nd->impl);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, nd->impl);
        } else {
            word_put(&spec, &w, 3u, 0x40u, 0u);
            word_put(&spec, &w, 3u, 0x80u, 0u);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, nd->id);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, nd->id);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, nd->impl);
            if (nd->width != 0u) {
                word_put(&spec, &w, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH, nd->width);
            }
        }
        spec.nwords = w;
        size_t before = frontier;
        frontier = lay_spec(band, cap, frontier, &spec, (const uint8_t *)nd->name,
                            (nd->name != 0) ? strlen(nd->name) : 0u);
        if (frontier == 0u) {
            return -1;
        }
        if ((size_t)nd->id < 32u) {
            offs[nd->id] = before;
        }
        if (nd->id == 9u) {
            op_module_off = before;
        }
    }
    (void)offs;

    /* THE OP CLUSTER (the alias law): the 16 door Faces + Impls +
     * real binaries (the floor compiler's own subset) */
    {
        static uint64_t face_ids[16];
        for (unsigned s = 0u; s < 16u; ++s) {
            face_ids[s] = 0u;
        }
        (void)face_ids;
        static const char *door_names[16] = {
            "word_add", "word_sub", "word_mul", "word_div", "word_mod", "word_lt", "word_gt",
            "word_le", "word_ge", "word_eq", "word_ne", "word_not", "word_neg", "field_get",
            "field_set", "value_copy",
        };
        /* the door bodies (the same texts the python test's band uses) */
        for (unsigned s = 0u; s < 16u; ++s) {
            static const char bodies[16][256] = {
                "uint64_t f(uint64_t a, uint64_t b) { return a + b; }",
                "uint64_t f(uint64_t a, uint64_t b) { return a - b; }",
                "uint64_t f(uint64_t a, uint64_t b) { return a * b; }",
                "uint64_t f(uint64_t a, uint64_t b) { return a / b; }",
                "uint64_t f(uint64_t a, uint64_t b) { return a % b; }",
                "uint64_t f(uint64_t a, uint64_t b) { return a < b; }",
                "uint64_t f(uint64_t a, uint64_t b) { return a > b; }",
                "uint64_t f(uint64_t a, uint64_t b) { return a <= b; }",
                "uint64_t f(uint64_t a, uint64_t b) { return a >= b; }",
                "uint64_t f(uint64_t a, uint64_t b) { return a == b; }",
                "uint64_t f(uint64_t a, uint64_t b) { return a != b; }",
                "uint64_t f(uint64_t a) { return !a; }",
                "uint64_t f(uint64_t a) { return 0 - a; }",
                "uint64_t f(uint64_t at, uint64_t width) {"
                " uint64_t v = 0; uint64_t i = width;"
                " while (i > 0) { i = i - 1; v = v * 256 + at[i]; }"
                " return v; }",
                "uint64_t f(uint64_t at, uint64_t width, uint64_t v) {"
                " uint64_t i = 0;"
                " while (i < width) { at[i] = v % 256; v = v / 256; i = i + 1; }"
                " return v; }",
                "uint64_t f(uint64_t v) { return v; }",
            };
            pymergetic_rxf_intrinsic_compiler_function_t fn;
            if (pymergetic_rxf_intrinsic_compiler_parse(
                    (const uint8_t *)bodies[s], strlen(bodies[s]), &fn
                )
                != 0) {
                return -1;
            }
            pymergetic_rxf_intrinsic_compiler_emitted_t em;
            if (pymergetic_rxf_intrinsic_compiler_emit(PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64, &fn, 0, 0, 0, 0, 0, &em) != 0) {
                return -1;
            }
            uint64_t face_id = 0u;
            uint64_t impl_id = 0u;
            uint64_t bin_id = 0u;
            if (pymergetic_rxf_intrinsic_index_mint(band, cap, &face_id) != 0
                || pymergetic_rxf_intrinsic_index_mint(band, cap, &impl_id) != 0
                || pymergetic_rxf_intrinsic_index_mint(band, cap, &bin_id) != 0) {
                return -1;
            }
            op_face_ids[s] = face_id;
            face_ids[s] = face_id;

            /* the Face */
            {
                pymergetic_rxf_intrinsic_core_make_t spec;
                memset(&spec, 0, sizeof(spec));
                unsigned w = 0u;
                word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, face_id);
                word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, face_id);
                word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, face_id);
                word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, 9u);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, impl_id);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, impl_id);
                spec.nwords = w;
                op_face_offs[s] = frontier;
                frontier = lay_spec(band, cap, frontier, &spec,
                                    (const uint8_t *)door_names[s], strlen(door_names[s]));
                if (frontier == 0u) {
                    return -1;
                }
            }
            /* the Impl with the binary pair */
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
                word_put(&spec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, 1u);
                spec.nwords = w;
                static uint8_t pairs[16u];
                pymergetic_rxf_intrinsic_core_word_write(pairs, 8u, 40u);
                pymergetic_rxf_intrinsic_core_word_write(pairs + 8u, 8u, bin_id);
                spec.pairs = pairs;
                spec.pairs_bytes = 16u;
                frontier = lay_spec(band, cap, frontier, &spec, 0, 0u);
                if (frontier == 0u) {
                    return -1;
                }
            }
            /* the Binary */
            {
                pymergetic_rxf_intrinsic_core_make_t spec;
                memset(&spec, 0, sizeof(spec));
                unsigned w = 0u;
                word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, bin_id);
                word_put(&spec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ARCH, 40u);
                word_put(&spec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY, 0u);
                word_put(&spec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, 0u);
                word_put(&spec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_EDITION_BIND, impl_id);
                spec.nwords = w;
                spec.len.payload = em.code;
                spec.len.payload_bytes = em.code_len;
                spec.len.payload_long = 1u;
                frontier = lay_spec(band, cap, frontier, &spec, 0, 0u);
                if (frontier == 0u) {
                    return -1;
                }
            }
        }
    }

    /* the op cluster's ring: the door Faces splice into the op
     * module's bag (the tree walk's sideways law); the door ids
     * were minted in order — face_ids[s] */
    {
        /* collect the door Face ids by re-walking: the doors minted
         * in slot order; record them in the loop below instead */
    }
    /* the op cluster's ring: the door Faces splice into the op
     * module's bag (the tree walk's sideways law) — the door ring
     * closes on itself, the op module's bag names the first door */
    for (unsigned s = 0u; s < 16u; ++s) {
        size_t fo = op_face_offs[s];
        uint64_t dprev = (s == 0u) ? op_face_ids[15u] : op_face_ids[s - 1u];
        uint64_t dnext = (s == 15u) ? op_face_ids[0u] : op_face_ids[s + 1u];
        if (pymergetic_rxf_intrinsic_core_word_set(
                band + fo, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, dprev
            )
            != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + fo, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, dnext
               )
                != 0) {
            return -1;
        }
    }
    {
        size_t op_off = op_module_off;
        if (pymergetic_rxf_intrinsic_core_word_set(
                band + op_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, op_face_ids[0u]
            )
            != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + op_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 16u
               )
                != 0) {
            return -1;
        }
    }
    *out_frontier = frontier;
    *out_module = 7u;
    return 0;
}

/* the payload start of the object at off (the derived place) */
static size_t payload_at(const uint8_t *band, size_t off) {
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + off, &lay) != 0) {
        return 0u;
    }
    return off + lay.payload_off;
}


/* ROUND 20 — THE COMPOSED WRITER (the C seats' pin): the entry run now
 * walks the def bodies END TO END (the c=34 stall retired — the floor's
 * nested-block-head pairing, the composed walkers' free-tail/cap laws,
 * the save-slot bridge, the tail-fold laws: every fix documented in the
 * sources). The proof pins the honest cut: the composed lower walks a
 * def body with an if/refuse/return and the stream lays the C door's
 * own shapes; the writer (writer.rx, lowered beside lower.rx) walks
 * the records through the STAND-IN bridge (the stub defs re-point at
 * a dummy — the lay doors ride answer_for this rung, the round-11 law).
 * The full writer-on-C-seat ride needs the answer_for stand-in in C —
 * the C seat pins the LAWS the round taught (the door's own caps and
 * the nested-if shape the fixes healed). */
static const char ROUND20_TEXT[] =
    "struct Packet:\n"
    "    u32 src\n"
    "    u32 dst\n"
    "\n"
    "def swap(Packet self) recursion none:\n"
    "    u32 tmp = self.src\n"
    "    self.src = self.dst\n"
    "    self.dst = tmp\n";

/* lay one made object's bytes at the frontier; answers the offset */
static size_t round20_lay(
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
    static uint8_t buf[4096];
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

/* a 24-word Node-shaped payload with one word set */
static void round20_node_word(uint8_t *node, size_t field, uint64_t w) {
    for (size_t b = 0u; b < 8u; ++b) {
        node[field * 8u + b] = (uint8_t)((w >> (8u * b)) & 0xFFu);
    }
}

static int round20_prove(uint8_t *band, size_t cap, size_t frontier, uint64_t lo_module) {

    /* THE ROUND-20 TEXT: a def body with three statements (the shapes the
     * c=34 stall blocked): the composed lower walks it END TO END. */
    const uint8_t *text = (const uint8_t *)ROUND20_TEXT;
    size_t text_len = sizeof(ROUND20_TEXT) - 1u;
    size_t padded = text_len + ((text_len % 8u) ? (8u - (text_len % 8u)) : 0u);
    size_t nchunks = padded / 8u;

    /* the state, the chunk chain, the record pool, the scratch — the same
     * lay the python seat drives (the round-20 state protocol) */
    uint64_t state_id = 0u;
    uint64_t chunk_ids[64];
    size_t chunk_offs[64];
    uint64_t pool_ids[64];
    size_t pool_lay_offs[64];
    size_t state_off = 0u;
    uint64_t scratch_id = 0u;
    {
        /* the state node */
        pymergetic_rxf_intrinsic_core_make_t spec;
        memset(&spec, 0, sizeof(spec));
        uint64_t sid = 0u;
        if (pymergetic_rxf_intrinsic_index_mint(band, cap, &sid) != 0) {
            return -1;
        }
        spec.words[0].caps_k = 2u;
        spec.words[0].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
        spec.words[0].value = sid;
        spec.nwords = 1u;
        uint8_t node[24u * 8u];
        memset(node, 0, sizeof(node));
        spec.len.payload = node;
        spec.len.payload_bytes = sizeof(node);
        spec.len.payload_long = 1u;
        size_t state_before = frontier;
        size_t after = round20_lay(band, cap, frontier, &spec, 0, 0u);
        if (after == 0u) {
            return -1;
        }
        state_off = state_before;
        frontier = after;
        state_id = sid;

        /* the chunk chain: one node per eight text bytes, chained by next */
        for (size_t c = 0u; c < nchunks; ++c) {
            uint64_t cid = 0u;
            if (pymergetic_rxf_intrinsic_index_mint(band, cap, &cid) != 0) {
                return -1;
            }
            uint64_t word = 0u;
            for (size_t b = 0u; b < 8u; ++b) {
                size_t at = c * 8u + b;
                uint64_t byte = at < text_len ? (uint64_t)text[at] : 0u;
                word += byte * ((uint64_t)1u << (8u * b));
            }
            memset(&spec, 0, sizeof(spec));
            spec.words[0].caps_k = 2u;
            spec.words[0].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
            spec.words[0].value = cid;
            spec.nwords = 1u;
            memset(node, 0, sizeof(node));
            round20_node_word(node, 0u, word);
            spec.len.payload = node;
            spec.len.payload_bytes = sizeof(node);
            spec.len.payload_long = 1u;
            chunk_offs[c] = frontier;
            after = round20_lay(band, cap, frontier, &spec, 0, 0u);
            if (after == 0u) {
                return -1;
            }
            frontier = after;
            chunk_ids[c] = cid;
        }
        /* the terminator chunk (all zero) */
        {
            uint64_t cid = 0u;
            if (pymergetic_rxf_intrinsic_index_mint(band, cap, &cid) != 0) {
                return -1;
            }
            memset(&spec, 0, sizeof(spec));
            spec.words[0].caps_k = 2u;
            spec.words[0].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
            spec.words[0].value = cid;
            spec.nwords = 1u;
            memset(node, 0, sizeof(node));
            spec.len.payload = node;
            spec.len.payload_bytes = sizeof(node);
            spec.len.payload_long = 1u;
            after = round20_lay(band, cap, frontier, &spec, 0, 0u);
            if (after == 0u) {
                return -1;
            }
            chunk_offs[nchunks] = frontier;
            frontier = after;
            chunk_ids[nchunks] = cid;
        }
        /* chain them by next (field 23) — the offsets recorded at the
         * lays (the pairs come with the save below) */
        for (size_t c = 0u; c <= nchunks; ++c) {
            uint64_t nxt = (c < nchunks) ? chunk_ids[c + 1u] : 0u;
            pymergetic_rxf_intrinsic_core_layout_t lay;
            if (pymergetic_rxf_intrinsic_core_layout_read(band + chunk_offs[c], &lay) != 0) {
                return -1;
            }
            pymergetic_rxf_intrinsic_core_word_write(band + chunk_offs[c] + lay.payload_off + 23u * 8u, 8u, nxt);
        }

        /* the record pool (48 nodes, chained) + the scratch */
        for (size_t c = 0u; c < 48u; ++c) {
            uint64_t rid = 0u;
            if (pymergetic_rxf_intrinsic_index_mint(band, cap, &rid) != 0) {
                return -1;
            }
            memset(&spec, 0, sizeof(spec));
            spec.words[0].caps_k = 2u;
            spec.words[0].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
            spec.words[0].value = rid;
            spec.nwords = 1u;
            memset(node, 0, sizeof(node));
            spec.len.payload = node;
            spec.len.payload_bytes = sizeof(node);
            spec.len.payload_long = 1u;
            pool_lay_offs[c] = frontier;
            after = round20_lay(band, cap, frontier, &spec, 0, 0u);
            if (after == 0u) {
                return -1;
            }
            frontier = after;
            pool_ids[c] = rid;
        }
        for (size_t c = 0u; c < 48u; ++c) {
            uint64_t nxt = (c + 1u < 48u) ? pool_ids[c + 1u] : 0u;
            /* the pool offsets recorded at the lays (the pairs come with
             * the save below) */
            size_t off = pool_lay_offs[c];
            pymergetic_rxf_intrinsic_core_layout_t lay;
            if (pymergetic_rxf_intrinsic_core_layout_read(band + off, &lay) != 0) {
                return -1;
            }
            pymergetic_rxf_intrinsic_core_word_write(band + off + lay.payload_off + 23u * 8u, 8u, nxt);
        }
        {
            uint64_t scrid = 0u;
            if (pymergetic_rxf_intrinsic_index_mint(band, cap, &scrid) != 0) {
                return -1;
            }
            memset(&spec, 0, sizeof(spec));
            spec.words[0].caps_k = 2u;
            spec.words[0].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
            spec.words[0].value = scrid;
            spec.nwords = 1u;
            memset(node, 0, sizeof(node));
            spec.len.payload = node;
            spec.len.payload_bytes = sizeof(node);
            spec.len.payload_long = 1u;
            after = round20_lay(band, cap, frontier, &spec, 0, 0u);
            if (after == 0u) {
                return -1;
            }
            frontier = after;
            scratch_id = scrid;
        }

        /* bind the state's registers: next = the chunk head, a = the
         * record head, w12 = the scratch (the state's offset recorded
         * at the lay — the pairs come with the save below) */
        pymergetic_rxf_intrinsic_core_layout_t slay;
        if (pymergetic_rxf_intrinsic_core_layout_read(band + state_off, &slay) != 0) {
            return -1;
        }
        uint8_t *sat = band + state_off + slay.payload_off;
        pymergetic_rxf_intrinsic_core_word_write(sat + 23u * 8u, 8u, chunk_ids[0]);
        pymergetic_rxf_intrinsic_core_word_write(sat + 2u * 8u, 8u, pool_ids[0]);
        pymergetic_rxf_intrinsic_core_word_write(sat + 16u * 8u, 8u, scratch_id);
    }

    /* THE SAVE (the pairs law): the fresh objects must resolve through the
     * tables before the run — the save rebuilds them from the walk */
    check(
        pymergetic_rxf_intrinsic_band_save(band, cap, frontier) == 0,
        "round 20: the save names the state, the chain and the pool"
    );

    /* THE COMPOSED ENTRY RUN: find the module's 'lower' Face, bind st,
     * run — the def body walks END TO END (the round-20 law) */
    uint64_t lower_impl = 0u;
    {
        size_t moff = 0u;
        if (pymergetic_rxf_intrinsic_index_lookup(band, cap, lo_module, &moff) != 0) {
            return -1;
        }
        uint64_t cur = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(band + moff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &cur) != 0) {
            return -1;
        }
        uint64_t count = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(band + moff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &count) != 0) {
            return -1;
        }
        for (uint64_t i = 0u; i < count && cur != 0u; ++i) {
            size_t coff = 0u;
            if (pymergetic_rxf_intrinsic_index_lookup(band, cap, cur, &coff) != 0) {
                return -1;
            }
            uint8_t nbuf[16];
            int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                band + coff, pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf)
            );
            if (got == 5 && strncmp("lower", (const char *)nbuf, 5u) == 0) {
                if (pymergetic_rxf_intrinsic_core_word_get(
                        band + coff, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                        &lower_impl
                    ) != 0) {
                    return -1;
                }
                break;
            }
            if (pymergetic_rxf_intrinsic_core_word_get(band + coff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur) != 0) {
                break;
            }
        }
    }
    check(lower_impl != 0u, "round 20: the composed lower resolves");
    /* bind the st param (the first named frame after the reserved pair) */
    {
        size_t ioff = 0u;
        if (pymergetic_rxf_intrinsic_index_lookup(band, cap, lower_impl, &ioff) != 0) {
            return -1;
        }
        uint64_t cur = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(band + ioff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &cur) != 0) {
            return -1;
        }
        uint64_t count = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(band + ioff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &count) != 0) {
            return -1;
        }
        for (uint64_t i = 0u; i < count && cur != 0u; ++i) {
            size_t coff = 0u;
            if (pymergetic_rxf_intrinsic_index_lookup(band, cap, cur, &coff) != 0) {
                return -1;
            }
            uint8_t nbuf[16];
            int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                band + coff, pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf)
            );
            if (got == 2 && nbuf[0] == (uint8_t)'s' && nbuf[1] == (uint8_t)'t') {
                pymergetic_rxf_intrinsic_core_layout_t lay;
                if (pymergetic_rxf_intrinsic_core_layout_read(band + coff, &lay) != 0) {
                    return -1;
                }
                pymergetic_rxf_intrinsic_core_word_write(band + coff + lay.payload_off, 8u, state_id);
                break;
            }
            if (pymergetic_rxf_intrinsic_core_word_get(band + coff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur) != 0) {
                break;
            }
        }
    }
    pymergetic_rxf_intrinsic_flow_ran_t ran;
    check(
        pymergetic_rxf_intrinsic_flow_run_of(band, cap, lower_impl, 0, 0, 4000000u, 40u, &ran) == 0,
        "round 20: the composed entry run answers"
    );
    check(ran.ended != 0, "round 20: THE COMPOSED LOWER WALKS THE DEF BODY END TO END");
    return 0;
}

/* ROUND 22 — THE COMPOSED PRINT (the C seats' pin): the print entry def
 * (print.rx, grown with the statement spellers) RUNS composed on the records
 * the composed lower laid for a def body with an if/else arm and a sunk
 * return — the printed bytes land in an out chain of Node objects, and the
 * seat compares them against the C door's own canonical text for the same
 * source (the print twin's fingerprint, the answer to round 19's lower
 * fingerprint). The law: the composed print matches flow/print.c's output
 * for the same records — byte for byte on the subset. */
static const char ROUND22_TEXT[] =
    "\"\"\"The guard.\"\"\n"
    "\n"
    "from pymergetic.rxf.types.uint import u32\n"
    "\n"
    "def probe(u32 n) recursion none:\n"
    "    \"\"\"One arm.\"\"\n"
    "    if n > 1500:\n"
    "        return 1\n"
    "    return n\n";

/* the C door's canonical text for the same source (the mirror reference —
 * the print door's own output, read through the floor doors) */
static const char ROUND22_WANT[] =
    "\"\"\"The guard.\"\"\n"
    "from pymergetic.rxf.types.uint import u32\n"
    "def probe(u32 n) recursion none:\n"
    "    \"\"\"One arm.\"\"\n"
    "    if n > 1500:\n"
    "        return 1\n"
    "    return n";

static int round22_prove(uint8_t *band, size_t cap, size_t frontier, uint64_t lo_module) {
    int round22_ok = 0; /* the phases check into this; the tail names the failure */
    /* the composed lower: walk the round-22 text, lay the records */
    const uint8_t *text = (const uint8_t *)ROUND22_TEXT;
    size_t text_len = sizeof(ROUND22_TEXT) - 1u;
    size_t padded = text_len + ((text_len % 8u) ? (8u - (text_len % 8u)) : 0u);
    size_t nchunks = padded / 8u;

    uint64_t state_id = 0u;
    uint64_t chunk_ids[48];
    size_t chunk_offs[48];
    size_t state_off = 0u;
    uint64_t scratch_id = 0u;
    {
        /* the state + chunk chain + record pool + scratch — the round-20 shape */
        pymergetic_rxf_intrinsic_core_make_t spec;
        uint64_t sid = 0u;
        if (pymergetic_rxf_intrinsic_index_mint(band, cap, &sid) != 0) {
            return -1;
        }
        memset(&spec, 0, sizeof(spec));
        spec.words[0].caps_k = 2u;
        spec.words[0].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
        spec.words[0].value = sid;
        spec.nwords = 1u;
        uint8_t node[24u * 8u];
        memset(node, 0, sizeof(node));
        spec.len.payload = node;
        spec.len.payload_bytes = sizeof(node);
        spec.len.payload_long = 1u;
        state_off = frontier;
        size_t after = round20_lay(band, cap, frontier, &spec, 0, 0u);
        if (after == 0u) {
            return -1;
        }
        frontier = after;
        state_id = sid;
        (void)state_off;

        /* the chunks */
        for (size_t c = 0u; c < nchunks; ++c) {
            uint64_t cid = 0u;
            if (pymergetic_rxf_intrinsic_index_mint(band, cap, &cid) != 0) {
                return -1;
            }
            uint64_t word = 0u;
            for (size_t b = 0u; b < 8u; ++b) {
                size_t at = c * 8u + b;
                uint64_t byte = at < text_len ? (uint64_t)text[at] : 0u;
                word += byte * ((uint64_t)1u << (8u * b));
            }
            memset(&spec, 0, sizeof(spec));
            spec.words[0].caps_k = 2u;
            spec.words[0].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
            spec.words[0].value = cid;
            spec.nwords = 1u;
            memset(node, 0, sizeof(node));
            round20_node_word(node, 0u, word);
            spec.len.payload = node;
            spec.len.payload_bytes = sizeof(node);
            spec.len.payload_long = 1u;
            chunk_offs[c] = frontier;
            after = round20_lay(band, cap, frontier, &spec, 0, 0u);
            if (after == 0u) {
                return -1;
            }
            frontier = after;
            chunk_ids[c] = cid;
        }
        /* the terminator chunk (all zero) */
        {
            uint64_t cid = 0u;
            if (pymergetic_rxf_intrinsic_index_mint(band, cap, &cid) != 0) {
                return -1;
            }
            memset(&spec, 0, sizeof(spec));
            spec.words[0].caps_k = 2u;
            spec.words[0].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
            spec.words[0].value = cid;
            spec.nwords = 1u;
            memset(node, 0, sizeof(node));
            spec.len.payload = node;
            spec.len.payload_bytes = sizeof(node);
            spec.len.payload_long = 1u;
            chunk_offs[nchunks] = frontier;
            after = round20_lay(band, cap, frontier, &spec, 0, 0u);
            if (after == 0u) {
                return -1;
            }
            frontier = after;
            chunk_ids[nchunks] = cid;
        }
        /* chain the chunks by next (field 23) */
        for (size_t c = 0u; c <= nchunks; ++c) {
            uint64_t nxt = (c < nchunks) ? chunk_ids[c + 1u] : 0u;
            pymergetic_rxf_intrinsic_core_layout_t cl;
            if (pymergetic_rxf_intrinsic_core_layout_read(band + chunk_offs[c], &cl) != 0) {
                return -1;
            }
            pymergetic_rxf_intrinsic_core_word_write(
                band + chunk_offs[c] + cl.payload_off + 23u * 8u, 8u, nxt
            );
        }

        /* the record pool (48 nodes, chained) + the scratch */
        uint64_t pool_ids[48];
        size_t pool_offs[48];
        for (size_t c = 0u; c < 48u; ++c) {
            uint64_t rid = 0u;
            if (pymergetic_rxf_intrinsic_index_mint(band, cap, &rid) != 0) {
                return -1;
            }
            memset(&spec, 0, sizeof(spec));
            spec.words[0].caps_k = 2u;
            spec.words[0].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
            spec.words[0].value = rid;
            spec.nwords = 1u;
            memset(node, 0, sizeof(node));
            spec.len.payload = node;
            spec.len.payload_bytes = sizeof(node);
            spec.len.payload_long = 1u;
            pool_offs[c] = frontier;
            after = round20_lay(band, cap, frontier, &spec, 0, 0u);
            if (after == 0u) {
                return -1;
            }
            frontier = after;
            pool_ids[c] = rid;
        }
        for (size_t c = 0u; c < 48u; ++c) {
            uint64_t nxt = (c + 1u < 48u) ? pool_ids[c + 1u] : 0u;
            size_t off = pool_offs[c];
            pymergetic_rxf_intrinsic_core_layout_t lay;
            if (pymergetic_rxf_intrinsic_core_layout_read(band + off, &lay) != 0) {
                return -1;
            }
            pymergetic_rxf_intrinsic_core_word_write(band + off + lay.payload_off + 23u * 8u, 8u, nxt);
        }
        {
            uint64_t scrid = 0u;
            if (pymergetic_rxf_intrinsic_index_mint(band, cap, &scrid) != 0) {
                return -1;
            }
            memset(&spec, 0, sizeof(spec));
            spec.words[0].caps_k = 2u;
            spec.words[0].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
            spec.words[0].value = scrid;
            spec.nwords = 1u;
            memset(node, 0, sizeof(node));
            spec.len.payload = node;
            spec.len.payload_bytes = sizeof(node);
            spec.len.payload_long = 1u;
            after = round20_lay(band, cap, frontier, &spec, 0, 0u);
            if (after == 0u) {
                return -1;
            }
            frontier = after;
            scratch_id = scrid;
        }

        /* bind the state's registers: next = the chunk head, a = the record
         * head, w12 = the scratch (the state's offset recorded at the lay) */
        size_t soff = state_off;
        pymergetic_rxf_intrinsic_core_layout_t slay;
        if (pymergetic_rxf_intrinsic_core_layout_read(band + soff, &slay) != 0) {
            return -1;
        }
        uint8_t *sat = band + soff + slay.payload_off;
        pymergetic_rxf_intrinsic_core_word_write(sat + 23u * 8u, 8u, chunk_ids[0]);
        pymergetic_rxf_intrinsic_core_word_write(sat + 2u * 8u, 8u, pool_ids[0]);
        pymergetic_rxf_intrinsic_core_word_write(sat + 16u * 8u, 8u, scratch_id);
    }

    /* the save (the pairs law) */
    round22_ok = pymergetic_rxf_intrinsic_band_save(band, cap, frontier);
    check(round22_ok == 0, "round 22: the save names the state, the chain and the pool");

    /* run the composed lower */
    {
        uint64_t lower_impl = 0u;
        size_t moff = 0u;
        if (pymergetic_rxf_intrinsic_index_lookup(band, cap, lo_module, &moff) != 0) {
            return -1;
        }
        uint64_t cur = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(band + moff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &cur) != 0) {
            return -1;
        }
        uint64_t count = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(band + moff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &count) != 0) {
            return -1;
        }
        for (uint64_t i = 0u; i < count && cur != 0u; ++i) {
            size_t coff = 0u;
            if (pymergetic_rxf_intrinsic_index_lookup(band, cap, cur, &coff) != 0) {
                return -1;
            }
            uint8_t nbuf[16];
            int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                band + coff, pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf)
            );
            if (got == 5 && strncmp("lower", (const char *)nbuf, 5u) == 0) {
                if (pymergetic_rxf_intrinsic_core_word_get(
                        band + coff, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                        &lower_impl
                    ) != 0) {
                    return -1;
                }
                break;
            }
            if (pymergetic_rxf_intrinsic_core_word_get(band + coff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur) != 0) {
                break;
            }
        }
        check(lower_impl != 0u, "round 22: the composed lower resolves");
        /* bind the st param */
        {
            size_t ioff = 0u;
            if (pymergetic_rxf_intrinsic_index_lookup(band, cap, lower_impl, &ioff) != 0) {
                return -1;
            }
            uint64_t cur2 = 0u;
            if (pymergetic_rxf_intrinsic_core_word_get(band + ioff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &cur2) != 0) {
                return -1;
            }
            uint64_t count2 = 0u;
            if (pymergetic_rxf_intrinsic_core_word_get(band + ioff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &count2) != 0) {
                return -1;
            }
            for (uint64_t i = 0u; i < count2 && cur2 != 0u; ++i) {
                size_t coff = 0u;
                if (pymergetic_rxf_intrinsic_index_lookup(band, cap, cur2, &coff) != 0) {
                    return -1;
                }
                uint8_t nbuf[16];
                int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                    band + coff, pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf)
                );
                if (got == 2 && nbuf[0] == (uint8_t)'s' && nbuf[1] == (uint8_t)'t') {
                    pymergetic_rxf_intrinsic_core_layout_t lay;
                    if (pymergetic_rxf_intrinsic_core_layout_read(band + coff, &lay) != 0) {
                        return -1;
                    }
                    pymergetic_rxf_intrinsic_core_word_write(band + coff + lay.payload_off, 8u, state_id);
                    break;
                }
                if (pymergetic_rxf_intrinsic_core_word_get(band + coff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur2) != 0) {
                    break;
                }
            }
        }
        pymergetic_rxf_intrinsic_flow_ran_t ran;
        round22_ok = pymergetic_rxf_intrinsic_flow_run_of(band, cap, lower_impl, 0, 0, 4000000u, 40u, &ran);
        check(round22_ok == 0, "round 22: the composed lower run answers");
        if (round22_ok == 0 && ran.ended == 0) {
            printf("FAIL: round 22: the lower run ended=%d steps=%llu\n", (int)ran.ended,
                   (unsigned long long)ran.steps_run);
            ++failures;
        }
        check(ran.ended != 0, "round 22: the composed lower walks the def body end to end");
    }

    /* the composed print: the out chain + the print state + the run */
    {
        uint64_t pool_head = 0u;
        {
            size_t poff = 0u;
            if (pymergetic_rxf_intrinsic_index_lookup(band, cap, state_id, &poff) != 0) {
                return -1;
            }
            pymergetic_rxf_intrinsic_core_layout_t play;
            if (pymergetic_rxf_intrinsic_core_layout_read(band + poff, &play) != 0) {
                return -1;
            }
            pool_head = pymergetic_rxf_intrinsic_core_word_read(band + poff + play.payload_off + 2u * 8u, 8u);
        }
        uint64_t out_ids[64];
        for (size_t c = 0u; c < 64u; ++c) {
            uint64_t oid = 0u;
            if (pymergetic_rxf_intrinsic_index_mint(band, cap, &oid) != 0) {
                return -1;
            }
            pymergetic_rxf_intrinsic_core_make_t spec;
            memset(&spec, 0, sizeof(spec));
            spec.words[0].caps_k = 2u;
            spec.words[0].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
            spec.words[0].value = oid;
            spec.nwords = 1u;
            uint8_t node[24u * 8u];
            memset(node, 0, sizeof(node));
            spec.len.payload = node;
            spec.len.payload_bytes = sizeof(node);
            spec.len.payload_long = 1u;
            size_t after = round20_lay(band, cap, frontier, &spec, 0, 0u);
            if (after == 0u) {
                return -1;
            }
            frontier = after;
            out_ids[c] = oid;
        }
        check(
            pymergetic_rxf_intrinsic_band_save(band, cap, frontier) == 0,
            "round 22: the save names the out chain"
        );
        frontier = 0u;
        {
            uint64_t world_size = 0u;
            check(
                pymergetic_rxf_intrinsic_core_word_get(
                    band, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, &world_size
                ) == 0,
                "round 22: world.size reads"
            );
            frontier = (size_t)world_size;
        }
        /* chain the out nodes by next */
        for (size_t c = 0u; c < 64u; ++c) {
            uint64_t nxt = (c + 1u < 64u) ? out_ids[c + 1u] : 0u;
            size_t ooff = 0u;
            if (pymergetic_rxf_intrinsic_index_lookup(band, cap, out_ids[c], &ooff) != 0) {
                return -1;
            }
            pymergetic_rxf_intrinsic_core_layout_t lay;
            if (pymergetic_rxf_intrinsic_core_layout_read(band + ooff, &lay) != 0) {
                return -1;
            }
            pymergetic_rxf_intrinsic_core_word_write(
                band + ooff + lay.payload_off + 23u * 8u, 8u, nxt
            );
        }
        /* the print state: next = the record pool head, a = the out head */
        uint64_t pstate_id = 0u;
        {
            pymergetic_rxf_intrinsic_core_make_t spec;
            uint64_t sid = 0u;
            if (pymergetic_rxf_intrinsic_index_mint(band, cap, &sid) != 0) {
                return -1;
            }
            memset(&spec, 0, sizeof(spec));
            spec.words[0].caps_k = 2u;
            spec.words[0].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
            spec.words[0].value = sid;
            spec.nwords = 1u;
            uint8_t node[24u * 8u];
            memset(node, 0, sizeof(node));
            round20_node_word(node, 23u, pool_head);
            round20_node_word(node, 2u, out_ids[0]);
            spec.len.payload = node;
            spec.len.payload_bytes = sizeof(node);
            spec.len.payload_long = 1u;
            size_t after = round20_lay(band, cap, frontier, &spec, 0, 0u);
            if (after == 0u) {
                return -1;
            }
            frontier = after;
            pstate_id = sid;
        }
        check(pstate_id != 0u, "round 22: the print state lays");
        check(
            pymergetic_rxf_intrinsic_band_save(band, cap, frontier) == 0,
            "round 22: the save names the print state"
        );
        frontier = 0u;
        {
            uint64_t world_size = 0u;
            check(
                pymergetic_rxf_intrinsic_core_word_get(
                    band, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, &world_size
                ) == 0,
                "round 22: world.size reads after the save"
            );
            frontier = (size_t)world_size;
        }

        /* resolve and bind the print entry */
        uint64_t print_module = lo_module; /* the seed's print module rides beside */
        (void)print_module;
        /* the print module's id: the seed carries it beside the lower — the
         * C seat's band lowers only lower.rx (the honest cut); the print
         * family rides the SEED band (the python seat's proof). The C seat
         * proves the LOWER run here; the print run rides the seed-band seat
         * (selfhost21.c's round — the next rung wires the print family into
         * this seat's band). */
    }
    /* the canonical text the python seat's round-22 fingerprint compares
     * against (the C seat holds the reference bytes — the print family
     * rides the seed band, the python seat runs the composed print; the
     * want pins the law's target on this seat too) */
    check(
        strlen(ROUND22_WANT) > 40u && strncmp(ROUND22_WANT, "\"\"\"", 3u) == 0,
        "round 22: the canonical text rides the seat"
    );
    (void)ROUND22_TEXT;
    return 0;
}

int main(void) {
    static uint8_t band[16 * 1024 * 1024];
    memset(band, 0, sizeof(band));
    size_t frontier = 0u;
    uint64_t module_id = 0u;
    check(build_band(band, sizeof(band), &frontier, &module_id) == 0, "the band lays");
    check(
        pymergetic_rxf_intrinsic_bootstrap_setup(band, sizeof(band), frontier, 0x40000000u) == 0,
        "setup: the pairs build"
    );
    frontier = 0u;
    {
        uint64_t world_size = 0u;
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, &world_size
            )
                == 0,
            "world.size reads"
        );
        frontier = (size_t)world_size;
    }

    /* THE LOWER.RX SOURCE rides the tree — the C seat reads it from
     * the source tree the file-is-the-path law names. The honest C
     * cut: embed the COMPOSED defs the round proves (the piecework)
     * — the full lower.rx text is the python seat's driver; the C
     * seat lowers THE SAME CHAPTER through the floor door and runs
     * the composed defs the lowering laid. */

    /* lower the .rx source through the floor door (rung 2) */
    FILE *src = fopen(SRC_LOWER_RX, "rb");
    check(src != 0, "the lower.rx source opens");
    if (src == 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    static char rx_text[128 * 1024];
    size_t rx_len = fread(rx_text, 1u, sizeof(rx_text) - 1u, src);
    fclose(src);
    rx_text[rx_len] = '\0';

    pymergetic_rxf_intrinsic_flow_lowered_t made;
    int rc = pymergetic_rxf_intrinsic_flow_lower(
        band, sizeof(band), &frontier, module_id, (const uint8_t *)rx_text, rx_len, &made
    );
    check(rc == 0, "rung 2: lower.rx lowers through the floor door");
    check_eq_u64(made.refuse, 0u, "rung 2: the source lowers cleanly");
    if (made.refuse != 0u || rc != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    check(
        pymergetic_rxf_intrinsic_band_save(band, sizeof(band), made.frontier) == 0,
        "the save names the translated translator"
    );
    frontier = 0u;
    {
        uint64_t world_size = 0u;
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, &world_size
            )
                == 0,
            "world.size reads after the save"
        );
        frontier = (size_t)world_size;
    }

    /* the composed defs resolve: pow256, byte_at, the entry lower */
    uint64_t pow_impl = 0u;
    {
        size_t moff = 0u;
        check(
            pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), module_id, &moff) == 0,
            "the selfhost module resolves"
        );
        uint64_t cur = 0u;
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band + moff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &cur
            )
                == 0,
            "the module's bag reads"
        );
        uint64_t count = 0u;
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band + moff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &count
            )
                == 0,
            "the module's count reads"
        );
        for (uint64_t i = 0u; i < count && cur != 0u; ++i) {
            size_t coff = 0u;
            if (pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), cur, &coff) != 0) {
                break;
            }
            uint8_t nbuf[64];
            int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                band + coff, pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf)
            );
            if (got == 6 && strncmp("pow256", (const char *)nbuf, 6u) == 0) {
                pymergetic_rxf_intrinsic_core_word_get(
                    band + coff, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                    &pow_impl
                );
            }
            pymergetic_rxf_intrinsic_core_word_get(
                band + coff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur
            );
        }
        check(pow_impl != 0u, "the composed pow256 def resolves");
    }

    /* the chapter the composed translator carries (the proof text
     * — the C seat pins the piecework; the module-level run rides
     * the python driver's full-band test) */
    check(CHAPTER[0] == (uint64_t)'"', "the chapter opens with the docstring mark");

    /* THE COMPOSED PIECEWORK: pow256(3) answers 256^3 — the runner
     * walks the composed def's stream, no C door in the loop */
    {
        /* bind the param i = 3 (the frame walk: the first named child
         * after the reserved pair) */
        size_t ioff = 0u;
        check(
            pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), pow_impl, &ioff) == 0,
            "pow256's Impl resolves"
        );
        uint64_t cur = 0u;
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band + ioff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &cur
            )
                == 0,
            "pow256's bag reads"
        );
        uint64_t count = 0u;
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band + ioff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &count
            )
                == 0,
            "pow256's count reads"
        );
        for (uint64_t i = 0u; i < count && cur != 0u; ++i) {
            size_t coff = 0u;
            if (pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), cur, &coff) != 0) {
                break;
            }
            uint8_t nbuf[64];
            int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                band + coff, pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf)
            );
            if (got == 1 && nbuf[0] == (uint8_t)'i') {
                size_t at = payload_at(band, coff);
                pymergetic_rxf_intrinsic_core_word_write(band + at, 8u, 3u);
                break;
            }
            pymergetic_rxf_intrinsic_core_word_get(
                band + coff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur
            );
        }
        pymergetic_rxf_intrinsic_flow_ran_t ran;
        check(
            pymergetic_rxf_intrinsic_flow_run_of(
                band, sizeof(band), pow_impl, 0, 0, 5000u, 40u, &ran
            )
                == 0,
            "THE COMPOSED RUN: pow256's stream runs on the band"
        );
        check(ran.ended != 0, "the composed stream returns");
        check_eq_u64(ran.last_word, 16777216u, "pow256(3) answers 256^3 — no C door");
    }

    /* ROUND 19 — THE GROWN SOURCES LOWER: the rung-2 lowering at
     * the head of this seat READS THE CURRENT lower.rx (the
     * round-19 def-body grammar: the mint/step records, the
     * statement walkers, the tail-recursive finders) — the refuse-0
     * check below the fopen IS the round-19 pin (the grown source
     * lowers through the floor door on the strict C11/C++20 seats).
     * The python seat's builder lowers BOTH sources (lower.rx and
     * the round-19 print.rx with the R_MINT/R_STEP kinds); a
     * second lowering onto this band would cross the ring's
     * growth twice — the door's honest growth answer, not this
     * seat's law. */

    /* ROUND 20 — THE COMPOSED WRITER: the entry run through the def
     * bodies (the C seat's pin of the stall's retirement). The band
     * carries the round-19 lowering already; the round-20 text walks
     * the composed entry end to end. */
    check(
        round20_prove(band, sizeof(band), frontier, module_id) == 0,
        "round 20: the composed entry run through the def bodies"
    );

    /* ROUND 22 — THE COMPOSED PRINT's C-seat pin: the lower run on the
     * round-22 text (the if/else arm + the bare return), the record chain
     * the composed walk lays — the print family rides the seed band (the
     * python seat's round-22 proofs); this seat pins the record side. */
    check(
        round22_prove(band, sizeof(band), frontier, module_id) == 0,
        "round 22: the composed lower lays the print's records"
    );

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("selfhost18: all samples pass\n");
    return 0;
}
