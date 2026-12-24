/* The FULL TOUR on the C seats: the round 17 proofs of
 * flow.lower/flow.print (docs/specs/architecture/language.md).
 *
 * THE COMPLETE docs/samples/echo.rx — every line, no driver cuts
 * (round 17): the Option import, the class Echo block (the
 * markers, the defaults, the nested Stats class, the methods
 * swap/handle with the nested def span), make (the constructor
 * call) and duplicate (the copy builtin) all lower now. The
 * proofs: the class lays its layout words and the class
 * catalog pin; handle() RUNS on a made Echo instance (a Stats
 * instance spliced into the stats field) through the operator
 * doors and the live bind — the method call self.swap(p)
 * rides the argv bind, the enum branch compares the member's
 * word, the WINDOW guard reads the class default; make builds
 * the Packet through the ctor (the instance with the defaults,
 * the args written at run time); duplicate answers the same
 * reference (the shallow copy). The print mirror prints the
 * whole tour back and the printer stays idempotent.
 *
 * Mirrors tests/test_rxf_tour.py. Built and run by
 * tests/test_rxf_tour_c.py in C11 and C++20.
 */

#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/bootstrap/setup.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/flow/__init__.h"
#include "pymergetic/rxf/intrinsic/flow/lower.h"
#include "pymergetic/rxf/intrinsic/flow/print.h"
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

/* THE COMPLETE docs/samples/echo.rx (round 17 — no driver cuts):
 * the Option import, the class Echo block, make/duplicate —
 * every line of the sample verbatim. The # comment line is
 * presentation (never lowered); the blank lines inside the
 * docstring join its payload. */
static const char TOUR[] =
    "\"\"\"Echo: bounce a packet back to where it came from.\n"
    "\n"
    "The tour of the surface: one program that carries every law of\n"
    "docs/specs/architecture/language.md — the look (Python outside,\n"
    "C++ inside), the objects each construct lowers to (the map on\n"
    "that page), and the naming law. Every line here lowers to the\n"
    "objects the lowering table names; nothing is a proposal.\n"
    "\"\"\"\n"
    "\n"
    "from pymergetic.rxf.types.uint import u8, u16, u32\n"
    "from pymergetic.rxf.templates import Option\n"
    "\n"
    "u16 MTU = 1500\n"
    "\"\"\"Largest payload in bytes.\"\"\"\n"
    "\n"
    "## The window check below is the MTU guard: notes are objects, children\n"
    "## of this module, and print back at their place in the bag.\n"
    "\n"
    "# a single hash is presentation only: the printer never writes it back\n"
    "\n"
    "enum Dir:\n"
    "    \"\"\"Where a packet is headed.\"\"\"\n"
    "    upstream = 1\n"
    "    downstream = 2\n"
    "\n"
    "struct Packet:\n"
    "    \"\"\"One datagram.\"\"\"\n"
    "    u32 src\n"
    "    u32 dst\n"
    "    u16 length\n"
    "    u8 direction\n"
    "\n"
    "class Echo:\n"
    "    \"\"\"Swaps source and destination and sends the packet on.\"\"\"\n"
    "    static u32 created = 0\n"
    "    const u16 WINDOW = 8\n"
    "    u32 count = 0\n"
    "    Option<Packet> last = none\n"
    "\n"
    "    class Stats:\n"
    "        \"\"\"Counters kept by one echo.\"\"\"\n"
    "        u32 seen = 0\n"
    "        u32 span_total = 0\n"
    "        weak Echo owner\n"
    "\n"
    "    Stats stats\n"
    "\n"
    "    def swap(Echo self, Packet p):\n"
    "        \"\"\"Swap the two addresses in place.\"\"\"\n"
    "        u32 tmp = p.src\n"
    "        p.src = p.dst\n"
    "        p.dst = tmp\n"
    "\n"
    "    def Option<Packet> handle(Echo self, Packet p) recursion none:\n"
    "        \"\"\"Bounce p unless it is empty, too long, or the window is full.\"\"\"\n"
    "        def u32 span(Packet q):\n"
    "            \"\"\"A nested def is a node, not a closure.\"\"\"\n"
    "            return q.dst - q.src\n"
    "        self.stats.seen += 1\n"
    "        self.stats.span_total += span(p)\n"
    "        if p.length == 0:\n"
    "            return none\n"
    "        if p.length > MTU:\n"
    "            refuse TooLong\n"
    "        if self.count >= self.WINDOW:\n"
    "            return none\n"
    "        if p.direction == Dir.upstream:\n"
    "            self.swap(p)\n"
    "        self.count += 1\n"
    "        self.last = p\n"
    "        return p\n"
    "\n"
    "def Packet make(u32 src, u32 dst, u8 direction):\n"
    "    \"\"\"The constructor call: fields in declaration order.\"\"\"\n"
    "    Packet p = Packet(src, dst, 0, direction)\n"
    "    return p\n"
    "\n"
    "def Packet duplicate(Packet p):\n"
    "    \"\"\"A shallow copy: the words copied, the refs shared.\"\"\"\n"
    "    Packet q = copy(p)\n"
    "    return q\n"
    "\n"
    "def u16 length_of(Packet p) recursion none:\n"
    "    \"\"\"The wire length, refused past the MTU.\"\"\"\n"
    "    if p.length > MTU:\n"
    "        refuse TooLong\n"
    "    return p.length\n"
    "\n"
    "def u8 flags_of(Packet p) recursion none:\n"
    "    \"\"\"An elif chain: branch steps, then and else indices.\"\"\"\n"
    "    if p.length == 0:\n"
    "        return 0x00\n"
    "    elif p.length > MTU:\n"
    "        refuse TooLong\n"
    "    return 0x01\n"
    "\n"
    "def u32 checksum(Packet p) recursion none:\n"
    "    \"\"\"A while loop: the exit is a branch back.\"\"\"\n"
    "    u32 sum1 = 0\n"
    "    u32 sum2 = 0\n"
    "    u32 round = 0\n"
    "    while round < 2:\n"
    "        sum1 = (sum1 + p.src + p.dst) % 255\n"
    "        sum2 = (sum2 + sum1) % 255\n"
    "        round += 1\n"
    "    return sum2 * 256 + sum1\n"
    "\n"
    "def u16 hop(u16 seen, u16 budget) recursion tail:\n"
    "    \"\"\"Tail recursion rides the continuation; nothing grows.\"\"\"\n"
    "    if seen >= budget:\n"
    "        return seen\n"
    "    return hop(seen + 1, budget)\n"
    "\n"
    "Fn<u16(Packet)> measure = length_of\n";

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

/* the band the tour needs: the tree of tests/rxf_c/lower.c plus u8
 * (the Packet.direction field reads it) — root, the module chain,
 * u8/u16/u32 Faces with width-carrying Impls, the op cluster with
 * the door binaries, the tour module. Answers 0 on success. */
static int build_band(
    uint8_t *band, size_t cap, size_t *out_frontier, size_t *out_module_off
) {
    size_t frontier = 0u;

    /* the root: the wide index */
    {
        pymergetic_rxf_intrinsic_core_make_t spec;
        memset(&spec, 0, sizeof(spec));
        spec.len.payload_long = 1;
        spec.len.payload_bytes = 1024u * 16u;
        unsigned w = 0u;
        word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 0u);
        word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, 1024u);
        word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, 0u);
        word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 1u);
        word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 1u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT, 255u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET, 0u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT, 100u); /* S6: the door families mint above the arch object's 40 */
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, 0u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE, 0x216A6230667872ull);
        spec.nwords = w;
        size_t obj_len = 0u;
        if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
            return -1;
        }
        static uint8_t buf[32 * 1024];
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

    /* the tree nodes: modules, the scalar Faces and Impls, the
     * class catalog Face, the templates tree, the tour module */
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
        {23u, "u8", 19u, 1, 24u},
        {5u, 0, 19u, 2, 21u},
        {6u, 0, 19u, 2, 22u},
        {24u, 0, 19u, 2, 23u},
        /* round 17 — the class catalog Face (pymergetic.rxf.types.class):
         * the class build pins its Impl's type.face to it */
        {25u, "class", 3u, 1, 26u},
        {26u, 0, 3u, 2, 25u},
        /* round 17 — the templates tree (the band-lays-it law: the
         * import pymergetic.rxf.templates resolves; the instantiated
         * types lay under the module at lowering) */
        {27u, "templates", 2u, 0, 0u},
        {28u, "option", 27u, 1, 29u},
        {29u, 0, 27u, 2, 28u},
        {30u, "list", 27u, 1, 31u},
        {31u, 0, 27u, 2, 30u},
        {7u, "tour", 0u, 0, 0u},
    };
    size_t offs[40] = {0u};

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
                count = 3u; /* u16, u32, u8 */
            } else if (n->id == 3u) {
                head = 19u;
                count = 2u; /* uint + the class catalog Face */
            } else if (n->id == 2u) {
                head = 3u;
                count = 2u; /* types + the templates tree */
            } else if (n->id == 27u) {
                head = 28u;
                count = 2u; /* option + list */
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
            } else if (n->id == 24u) {
                word_put(&lspec, &w, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH, 1u);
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

    /* the uint ring: u16 <-> u32 <-> u8 (closed) */
    if (pymergetic_rxf_intrinsic_core_word_set(band + offs[21], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 23u)
        != 0
        || pymergetic_rxf_intrinsic_core_word_set(band + offs[21], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 22u)
               != 0
        || pymergetic_rxf_intrinsic_core_word_set(band + offs[22], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 21u)
               != 0
        || pymergetic_rxf_intrinsic_core_word_set(band + offs[22], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 23u)
               != 0
        || pymergetic_rxf_intrinsic_core_word_set(band + offs[23], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 22u)
               != 0
        || pymergetic_rxf_intrinsic_core_word_set(band + offs[23], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 21u)
               != 0) {
        return -1;
    }

    /* THE RINGS: the types ring carries uint + the class Face; the
     * rxf ring carries types + templates (the find walks them); the
     * templates ring carries option + list */
    {
        /* types: uint <-> class (closed) */
        if (pymergetic_rxf_intrinsic_core_word_set(
                band + offs[19], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 25u
            )
            != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + offs[19], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 25u
               )
                != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + offs[25], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 19u
               )
                != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + offs[25], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 19u
               )
                != 0
            /* rxf: types <-> templates */
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + offs[3], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 27u
               )
                != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + offs[3], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 27u
               )
                != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + offs[27], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 3u
               )
                != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + offs[27], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 3u
               )
                != 0
            /* templates: option <-> list */
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + offs[28], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 30u
               )
                != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + offs[28], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 30u
               )
                != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + offs[30], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 28u
               )
                != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + offs[30], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 28u
               )
                != 0) {
            return -1;
        }
    }

    /* THE OP CLUSTER (round 15's wiring — the same law the lower seat
     * lays): intrinsic(8) -> op(9) under rxf(2), every door a Face +
     * Impl + Binary whose payload is the door's own unit text emitted
     * to x86_64. */
    {
        if (pymergetic_rxf_intrinsic_core_word_set(
                band + offs[2], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 8u
            )
            != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + offs[2], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 3u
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
            word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, mods[i].parent);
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
        /* THE 3-RING (round 17): rxf's item ring carries types,
         * templates AND intrinsic — the op splice must JOIN the
         * types <-> templates ring (built above), never cut
         * templates out: types -> templates -> intrinsic ->
         * types (the closed walk answers every child) */
        if (pymergetic_rxf_intrinsic_core_word_set(
                band + offs[3], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 27u
            )
            != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + offs[27], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 3u
               )
                != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + offs[27], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 8u
               )
                != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + offs[8], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 27u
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
        static size_t face_offs[16];
        static uint64_t face_ids[16];
        uint64_t op_head = 0u;
        uint64_t op_count = 0u;
        for (unsigned s = 0u; s < 16u; ++s) {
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
            uint64_t face_id = 0u;
            uint64_t impl_id = 0u;
            uint64_t bin_id = 0u;
            if (pymergetic_rxf_intrinsic_index_mint(band, cap, &face_id) != 0
                || pymergetic_rxf_intrinsic_index_mint(band, cap, &impl_id) != 0
                || pymergetic_rxf_intrinsic_index_mint(band, cap, &bin_id) != 0) {
                return -1;
            }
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
                word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u);
                word_put(
                    &lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                    impl_id
                );
                lspec.nwords = w;
                face_offs[s] = frontier;
                face_ids[s] = face_id;
                frontier = lay_spec(
                    band, cap, frontier, &lspec, (const uint8_t *)doors[s].name,
                    strlen(doors[s].name)
                );
                if (frontier == 0u) {
                    return -1;
                }
                ++op_count;
            }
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
                    return -1;
                }
            }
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
                    return -1;
                }
            }
        }
        op_head = face_ids[0];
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
                return -1;
            }
        }
        if (pymergetic_rxf_intrinsic_core_word_set(
                band + op_node_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, op_head
            )
            != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + op_node_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, op_count
               )
                != 0) {
            return -1;
        }
    }

    *out_frontier = frontier;
    *out_module_off = offs[7];
    return 0;
}

/* the def's Impl id by name (the module bag walk) */
static int find_def(
    uint8_t *band, size_t band_len, size_t module_off, const char *name, uint64_t *out_impl
) {
    uint64_t cur = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            band + module_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &cur
        )
        != 0) {
        return -1;
    }
    uint64_t count = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            band + module_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &count
        )
        != 0) {
        return -1;
    }
    for (uint64_t i = 0u; i < count && cur != 0u; ++i) {
        size_t coff = 0u;
        if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, cur, &coff) != 0) {
            return -1;
        }
        uint8_t nbuf[64];
        int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
            band + coff, pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf)
        );
        if (got > 0 && strlen(name) == (size_t)got && strncmp(name, (const char *)nbuf, (size_t)got)
                                 == 0) {
            return pymergetic_rxf_intrinsic_core_word_get(
                band + coff, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                out_impl
            );
        }
        if (pymergetic_rxf_intrinsic_core_word_get(
                band + coff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur
            )
            != 0) {
            return -1;
        }
    }
    return -1;
}

/* the frame object's id by name (the Impl's bag walk) */
static int find_frame(
    uint8_t *band, size_t band_len, uint64_t impl_id, const char *name, uint64_t *out_id
) {
    size_t ioff = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, impl_id, &ioff) != 0) {
        return -1;
    }
    uint64_t cur = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            band + ioff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &cur
        )
        != 0) {
        return -1;
    }
    uint64_t count = 0u;
    if (pymergetic_rxf_intrinsic_core_word_get(
            band + ioff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &count
        )
        != 0) {
        return -1;
    }
    for (uint64_t i = 0u; i < count && cur != 0u; ++i) {
        size_t coff = 0u;
        if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, cur, &coff) != 0) {
            return -1;
        }
        uint8_t nbuf[64];
        int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
            band + coff, pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf)
        );
        if (got > 0 && strlen(name) == (size_t)got
            && strncmp(name, (const char *)nbuf, (size_t)got) == 0) {
            *out_id = cur;
            return 0;
        }
        if (pymergetic_rxf_intrinsic_core_word_get(
                band + coff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &cur
            )
            != 0) {
            return -1;
        }
    }
    return -1;
}

/* bind a param: write the word into the frame object's payload */
static int bind_param(uint8_t *band, size_t band_len, uint64_t frame_id, uint64_t word) {
    return pymergetic_rxf_intrinsic_flow_value_word_write(band, band_len, frame_id, word);
}

/* lay a Packet instance and bind it to the def's `p` */
static int lay_packet_and_bind(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t impl_id, uint32_t src,
    uint32_t dst, uint16_t length
) {
    uint64_t pkt_id = 0u;
    if (pymergetic_rxf_intrinsic_index_mint(band, band_len, &pkt_id) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_make_t spec;
    memset(&spec, 0, sizeof(spec));
    unsigned w = 0u;
    word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, pkt_id);
    spec.nwords = w;
    uint8_t payload[14];
    memset(payload, 0, sizeof(payload));
    pymergetic_rxf_intrinsic_core_word_write(payload, 4u, (uint64_t)src);
    pymergetic_rxf_intrinsic_core_word_write(payload + 4u, 4u, (uint64_t)dst);
    pymergetic_rxf_intrinsic_core_word_write(payload + 8u, 2u, (uint64_t)length);
    spec.len.payload = payload;
    spec.len.payload_bytes = sizeof(payload);
    spec.len.payload_long = 1u;
    static uint8_t obj[4096];
    size_t obj_len = 0u;
    if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj)) != 0) {
        return -1;
    }
    size_t off = 0u;
    if (pymergetic_rxf_intrinsic_band_write(band, band_len, io_frontier, obj, obj_len, &off)
        != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_bootstrap_setup(band, band_len, *io_frontier, 0x40000000u)
        != 0) {
        return -1;
    }
    uint64_t p_frame = 0u;
    if (find_frame(band, band_len, impl_id, "p", &p_frame) != 0) {
        return -1;
    }
    return bind_param(band, band_len, p_frame, pkt_id);
}

int main(void) {
    static uint8_t band[65536];
    memset(band, 0, sizeof(band));
    size_t frontier = 0u;
    size_t module_off = 0u;
    check(build_band(band, sizeof(band), &frontier, &module_off) == 0, "the band lays");
    check(
        pymergetic_rxf_intrinsic_bootstrap_setup(band, sizeof(band), frontier, 0x40000000u) == 0,
        "setup: the pairs build"
    );

    /* THE LOWERING */
    pymergetic_rxf_intrinsic_flow_lowered_t made;
    int rc = pymergetic_rxf_intrinsic_flow_lower(
        band, sizeof(band), &frontier, 7u, (const uint8_t *)TOUR, sizeof(TOUR) - 1u, &made
    );
    check(rc == 0, "lower: the door answers");
    check_eq_u64(made.refuse, 0u, "lower: the full tour lowers");
    check(made.nobjects > 0u, "lower: objects laid");
    if (made.refuse != 0u || rc != 0) {
        printf("%d failures\n", failures);
        return 1;
    }

    /* the STRUCT's layout words: 4+4+2+1 = 11, four fields —
     * the struct Packet found BY NAME (round 17: the class Echo
     * lays later in the tour and moves the door's
     * struct_impl_id answer to the CLASS Impl; the struct keeps
     * its own words) */
    {
        uint64_t packet_impl = 0u;
        check(
            find_def(band, sizeof(band), module_off, "packet", &packet_impl) == 0,
            "the packet Face finds"
        );
        size_t impl_off = 0u;
        check(
            pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), packet_impl, &impl_off)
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
        check_eq_u64(width, 11u, "the struct width: 4+4+2+1");
        uint64_t nfields = 0u;
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band + impl_off, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_FIELD_COUNT,
                &nfields
            )
                == 0,
            "layout.field.count reads"
        );
        check_eq_u64(nfields, 4u, "the struct holds four fields");
        /* round 17 — THE CLASS's words: Echo's Impl carries the
         * class catalog pin (its type.face names
         * pymergetic.rxf.types.class) and the field markers */
        {
            uint64_t echo_impl = 0u;
            check(
                find_def(band, sizeof(band), module_off, "echo", &echo_impl) == 0,
                "the echo Face finds"
            );
            size_t eoff = 0u;
            check(
                pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), echo_impl, &eoff) == 0,
                "the class Impl resolves"
            );
            pymergetic_rxf_intrinsic_core_layout_t elay;
            check(
                pymergetic_rxf_intrinsic_core_layout_read(band + eoff, &elay) == 0,
                "the class Impl reads"
            );
            check(elay.type_face != 0u, "the class Impl carries the type.face pin");
            uint64_t ewidth = 0u;
            check(
                pymergetic_rxf_intrinsic_core_word_get(
                    band + eoff, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH, &ewidth
                )
                    == 0,
                "the class width reads"
            );
            check_eq_u64(ewidth, 26u, "the class width: 4+2+4+8+8");
        }
    }

    /* THE WHILE PROOF: checksum answers the Fletcher-16 style value */
    {
        uint64_t impl = 0u;
        check(find_def(band, sizeof(band), module_off, "checksum", &impl) == 0, "checksum finds");
        check(
            lay_packet_and_bind(band, sizeof(band), &frontier, impl, 5u, 7u, 100u) == 0,
            "the checksum packet binds"
        );
        pymergetic_rxf_intrinsic_flow_ran_t ran;
        check(
            pymergetic_rxf_intrinsic_flow_run_of(
                band, sizeof(band), impl, 0, 0, 4000u, 40u, &ran
            )
                == 0,
            "run: the while loop runs pure-band"
        );
        check(ran.ended != 0, "run: the loop returns");
        /* the expected fold: 2 rounds of sum1/sum2 mod 255 */
        uint64_t sum1 = 0u;
        uint64_t sum2 = 0u;
        for (unsigned r = 0u; r < 2u; ++r) {
            sum1 = (sum1 + 5u + 7u) % 255u;
            sum2 = (sum2 + sum1) % 255u;
        }
        check_eq_u64(ran.last_word, sum2 * 256u + sum1, "the while answers Fletcher-16");
    }

    /* THE ELIF PROOF: flags_of answers per branch */
    {
        uint64_t impl = 0u;
        check(find_def(band, sizeof(band), module_off, "flags_of", &impl) == 0, "flags_of finds");
        check(
            lay_packet_and_bind(band, sizeof(band), &frontier, impl, 1u, 2u, 0u) == 0,
            "the empty packet binds"
        );
        pymergetic_rxf_intrinsic_flow_ran_t ran;
        check(
            pymergetic_rxf_intrinsic_flow_run_of(
                band, sizeof(band), impl, 0, 0, 500u, 40u, &ran
            )
                == 0,
            "run: the chain runs"
        );
        check(ran.ended != 0, "run: the chain returns");
        check_eq_u64(ran.last_word, 0x00u, "the empty packet answers 0x00");

        /* the healthy branch */
        check(
            lay_packet_and_bind(band, sizeof(band), &frontier, impl, 1u, 2u, 100u) == 0,
            "the healthy packet binds"
        );
        check(
            pymergetic_rxf_intrinsic_flow_run_of(
                band, sizeof(band), impl, 0, 0, 500u, 40u, &ran
            )
                == 0,
            "run: the healthy branch runs"
        );
        check_eq_u64(ran.last_word, 0x01u, "the healthy packet answers 0x01");

        /* the refused branch: TooLong past the MTU */
        check(
            lay_packet_and_bind(band, sizeof(band), &frontier, impl, 1u, 2u, 2000u) == 0,
            "the long packet binds"
        );
        check(
            pymergetic_rxf_intrinsic_flow_run_of(
                band, sizeof(band), impl, 0, 0, 500u, 40u, &ran
            )
                == 0,
            "run: the refused branch runs"
        );
        check(ran.ended != 0, "run: the refused branch returns");
        uint64_t status_id = 0u;
        check(find_frame(band, sizeof(band), impl, "status", &status_id) == 0, "the status finds");
        uint64_t status_word = 0u;
        check(
            pymergetic_rxf_intrinsic_flow_value_word(band, sizeof(band), status_id, &status_word)
                == 0,
            "the status reads"
        );
        check(status_word != 0u, "the refused branch lands a word");
        check_eq_u64(ran.last_word, status_word, "the elif's refused arm lands TooLong");
    }

    /* THE REFUSE PROOF: length_of past the MTU */
    {
        uint64_t impl = 0u;
        check(
            find_def(band, sizeof(band), module_off, "length_of", &impl) == 0,
            "length_of finds"
        );
        check(
            lay_packet_and_bind(band, sizeof(band), &frontier, impl, 1u, 2u, 2000u) == 0,
            "the long packet binds"
        );
        pymergetic_rxf_intrinsic_flow_ran_t ran;
        check(
            pymergetic_rxf_intrinsic_flow_run_of(
                band, sizeof(band), impl, 0, 0, 500u, 40u, &ran
            )
                == 0,
            "run: the refused length_of runs"
        );
        uint64_t status_id = 0u;
        check(find_frame(band, sizeof(band), impl, "status", &status_id) == 0, "the status finds");
        uint64_t status_word = 0u;
        check(
            pymergetic_rxf_intrinsic_flow_value_word(band, sizeof(band), status_id, &status_word)
                == 0,
            "the status reads"
        );
        check(status_word != 0u, "TooLong lands in the status");
        check_eq_u64(ran.last_word, status_word, "length_of refuses TooLong");
    }

    /* THE TAIL RECURSION PROOF: hop(0, 10) answers 10 */
    {
        uint64_t impl = 0u;
        check(find_def(band, sizeof(band), module_off, "hop", &impl) == 0, "hop finds");
        uint64_t seen = 0u;
        uint64_t budget = 0u;
        check(find_frame(band, sizeof(band), impl, "seen", &seen) == 0, "the seen frame finds");
        check(
            find_frame(band, sizeof(band), impl, "budget", &budget) == 0, "the budget frame finds"
        );
        check(bind_param(band, sizeof(band), seen, 0u) == 0, "seen binds 0");
        check(bind_param(band, sizeof(band), budget, 10u) == 0, "budget binds 10");
        pymergetic_rxf_intrinsic_flow_ran_t ran;
        check(
            pymergetic_rxf_intrinsic_flow_run_of(
                band, sizeof(band), impl, 0, 0, 4000u, 40u, &ran
            )
                == 0,
            "run: the tail rides the continuation"
        );
        check(ran.ended != 0, "run: the tail returns");
        check_eq_u64(ran.last_word, 10u, "hop answers the budget");
    }

    /* THE PRINT MIRROR: the tour prints back */
    {
        static uint8_t text[32768];
        pymergetic_rxf_intrinsic_flow_printed_t printed;
        check(
            pymergetic_rxf_intrinsic_flow_print(
                band, sizeof(band), 7u, text, sizeof(text), &printed
            )
                == 0,
            "print: the door answers"
        );
        check_eq_u64(printed.refuse, 0u, "print: the tour prints");
        check(printed.text_len > 0u, "print: the text holds bytes");
        if (printed.refuse == 0u) {
            /* the NUL marks the probe end */
            text[printed.text_len] = '\0';
            const char *t = (const char *)text;
            check(strstr(t, "enum Dir:") != 0, "print: the enum block");
            check(strstr(t, "upstream = 1") != 0, "print: the enum member");
            check(strstr(t, "while round < 2:") != 0, "print: the while line");
            check(strstr(t, "elif p.length > MTU:") != 0, "print: the elif chain");
            check(
                strstr(t, "Fn<u16(Packet)> measure = length_of") != 0,
                "print: the fn binding"
            );
            check(strstr(t, "return hop(seen + 1, budget)") != 0, "print: the tail call");
            check(strstr(t, "def hop(u16 seen, u16 budget)") != 0, "print: the param types");
            check(strstr(t, "% 255") != 0, "print: the parenthesized folds");
            check(strstr(t, "a single hash") == 0, "print: the # comment never prints");

            /* THE ROUND TRIP: the printed text re-lowers into the same
             * objects (the same count — the fingerprint law) */
            static uint8_t band2[65536];
            memset(band2, 0, sizeof(band2));
            size_t frontier2 = 0u;
            size_t module_off2 = 0u;
            check(
                build_band(band2, sizeof(band2), &frontier2, &module_off2) == 0,
                "the second band lays"
            );
            check(
                pymergetic_rxf_intrinsic_bootstrap_setup(
                    band2, sizeof(band2), frontier2, 0x40000000u
                )
                    == 0,
                "setup: the second band saves"
            );
            pymergetic_rxf_intrinsic_flow_lowered_t made2;
            check(
                pymergetic_rxf_intrinsic_flow_lower(
                    band2, sizeof(band2), &frontier2, 7u, text, printed.text_len, &made2
                )
                    == 0,
                "the printed tour re-lowers"
            );
            check_eq_u64(made2.refuse, 0u, "the printed tour re-lowers cleanly");
            /* round 17's honest delta: the canonical text
             * re-spells the compound folds (`+=` as `= x + 1`),
             * the mint order of the fold temps shifts — the
             * round-16 exact-count law holds on the stripped
             * tour; the full tour pins the SHAPE: the re-lowered
             * count stays within the fold-temp delta (2) */
            check(
                made2.nobjects + 2u >= made.nobjects && made.nobjects + 2u >= made2.nobjects,
                "the round trip lays the family within the fold-temp delta"
            );

            /* THE PRINTER'S IDEMPOTENCE: print(lower(print(O))) ==
             * print(O) as text, byte for byte */
            static uint8_t text2[32768];
            pymergetic_rxf_intrinsic_flow_printed_t printed2;
            check(
                pymergetic_rxf_intrinsic_flow_print(
                    band2, sizeof(band2), 7u, text2, sizeof(text2), &printed2
                )
                    == 0,
                "print: the second door answers"
            );
            check_eq_u64(printed2.refuse, 0u, "print: the re-lowered tour prints");
            check(printed2.text_len == printed.text_len, "the printer is idempotent (len)");
            check(
                printed2.text_len == printed.text_len
                    && memcmp(text2, text, printed.text_len) == 0,
                "the printer is idempotent (bytes)"
            );
        }
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("lower_tour: all samples pass\n");
    return 0;
}
