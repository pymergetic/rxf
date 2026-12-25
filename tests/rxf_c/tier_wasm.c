/* The tier's wasm32 body under node: the execution proof of the
 * third arch (round W3 — the trilogy closed).
 *
 * THE HARNESS (the wasm seat's own shape — the W2 cross-emit
 * rounds' node runner, the aarch64 twin's band law): this
 * driver runs ON THE HOST; it lowers the pow256 fold through
 * the floor door (flow.lower), binds the fold's parameter (i)
 * the way the runner does, forces the heat past the threshold
 * and fires the PROMOTION DRIVER for the wasm32 arch (flow.
 * promote, arch 42 — S6: the door resolves the id to its
 * object's NAME "wasm32"), then writes the proof's files:
 *
 *   mod.wasm     the Binary the promotion laid — its payload IS
 *                the wasm module (tier.c's wasm arm: the entry,
 *                place_of, the import table)
 *   band.bin     the band bytes, the parameter bound
 *   door_<s>.wasm  the op door bodies as wasm modules
 *                (emit.c's wasm32 arm — the same four door
 *                texts the aarch64 twin lays as x86_64
 *                placeholders: word.sub, word.mul, word.gt,
 *                value.copy; the SEAT chains them as the
 *                module's imports)
 *
 * The node driver (tests/test_rxf_tier_wasm.py) instantiates
 * the door modules first, then the promoted module with them as
 * its import object, seeds the band bytes into the module's
 * "mem" export at offset 0 and calls the export f with the five
 * entry words (band_off 0, band_len, impl_off, arch 42, ctx 0).
 * The answer must equal pow256(i) — the stream's own answer,
 * byte-identically to the interpreter's.
 *
 * THE CUTS the module arm carries (flow.md — The honest cuts):
 * a Face-id CALL target and the field doors refuse the emit;
 * the fold's stream carries none — the proof exercises the
 * word-door half whole: place_of, the import calls, the result
 * writes, the branch loop.
 */

#include "pymergetic/rxf/intrinsic/band/save.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/bootstrap/setup.h"
#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"
#include "pymergetic/rxf/intrinsic/compiler/tier.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/edition/make.h"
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
#include <stdlib.h>
#include <string.h>

/* the pow256 fold (test_rxf_perf's own shape) */
static const char POW256[] = "\"\"\"The fold: 256 raised to i.\"\"\"\n"
                             "\n"
                             "from pymergetic.rxf.types.uint import u32\n"
                             "\n"
                             "def pow256(u32 i) recursion none:\n"
                             "    \"\"\"256 raised to i - the byte-place weight.\"\"\"\n"
                             "    u32 p = 1\n"
                             "    while i > 0:\n"
                             "        p = p * 256\n"
                             "        i = i - 1\n"
                             "    return p\n";

static void word_put(pymergetic_rxf_intrinsic_core_make_t *spec, unsigned *w, unsigned caps_k,
                     uint8_t bit, uint64_t value) {
    spec->words[*w].caps_k = caps_k;
    spec->words[*w].bit = bit;
    spec->words[*w].value = value;
    ++*w;
}

static size_t lay_spec(uint8_t *band, size_t cap, size_t frontier,
                       const pymergetic_rxf_intrinsic_core_make_t *spec_in, const uint8_t *name,
                       size_t name_len) {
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

/* the door bodies as wasm modules — filled by build_band, read
 * by main (the four the fold calls) */
static pymergetic_rxf_intrinsic_compiler_emitted_t door_em[4];

/* the band the fold needs (the aarch64 twin's own shape, the
 * third arch object joined): root, the types.uint subtree, the
 * op cluster with the doors — answers the frontier and the
 * lowered pow256 Impl's id */
static int build_band(uint8_t *band, size_t cap, size_t *out_frontier, uint64_t *out_impl_id) {
    size_t frontier = 0u;

    /* the root */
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
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT,
                 100u); /* S6: the mints sit above the arch objects' 40 */
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, 0u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE, 0x216A6230667872ull);
        spec.nwords = w;
        size_t obj_len = 0u;
        /* the root's own room: the header + the ten words + the
         * 1024-pair table the payload names — 16480 bytes, so
         * the write buffer carries 17 KiB (the honest fit) */
        static uint8_t buf[17u * 1024u];
        if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0 ||
            obj_len > sizeof(buf) ||
            pymergetic_rxf_intrinsic_core_make_write(&spec, buf, sizeof(buf)) != 0) {
            return -1;
        }
        size_t off = 0u;
        if (pymergetic_rxf_intrinsic_band_write(band, cap, &frontier, buf, obj_len, &off) != 0) {
            return -1;
        }
    }
    /* ROUND S6 — THE EMIT READS THE NAME: the band carries the
     * named arch objects (the seed's words) — the promote and
     * the tier emit resolve each id to its object's NAME; this
     * proof's arch is the third one, 42 "wasm32" */
    {
        static const struct {
            uint64_t me;
            const char *name;
        } archs[3] = {
            {40u, "x86_64"},
            {41u, "aarch64"},
            {42u, "wasm32"},
        };
        for (unsigned ai = 0u; ai < 3u; ++ai) {
            pymergetic_rxf_intrinsic_core_make_t spec;
            memset(&spec, 0, sizeof(spec));
            spec.len.name_len_is_set = 1u;
            spec.len.name = (const uint8_t *)archs[ai].name;
            spec.len.name_bytes = strlen(archs[ai].name);
            unsigned w = 0u;
            word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, archs[ai].me);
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
            if (pymergetic_rxf_intrinsic_band_write(band, cap, &frontier, abuf, obj_len, &off2) !=
                0) {
                return -1;
            }
        }
    }

    /* the tree nodes (lower.c's own shape) */
    typedef struct {
        uint64_t id;
        const char *name;
        uint64_t parent;
        int kind; /* 0 module, 1 face, 2 impl */
        uint64_t impl;
    } node_spec_t;
    static const node_spec_t nodes[] = {
        {1u, "pymergetic", 0u, 0, 0u}, {2u, "rxf", 1u, 0, 0u},   {3u, "types", 2u, 0, 0u},
        {19u, "uint", 3u, 0, 0u},      {21u, "u16", 19u, 1, 5u}, {22u, "u32", 19u, 1, 6u},
        {5u, 0, 19u, 2, 21u},          {6u, 0, 19u, 2, 22u},     {7u, "pow_module", 0u, 0, 0u},
    };
    size_t offs[32] = {0u};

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
            word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                     n->impl);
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
    if (pymergetic_rxf_intrinsic_core_word_set(
            band + offs[21], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 22u) != 0 ||
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[21], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 22u) != 0 ||
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[22], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 21u) != 0 ||
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[22], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 21u) != 0) {
        return -1;
    }

    /* the op cluster (lower.c's own wiring): intrinsic(8) -> op(9),
     * every door a Face + Impl + Binary; on the WASM seat the
     * Binary's payload is the door body emitted as a WASM MODULE
     * (emit.c's wasm32 arm) — the SEAT chains the door modules
     * into the promoted body's import table */
    if (pymergetic_rxf_intrinsic_core_word_set(
            band + offs[2], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 8u) != 0 ||
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[2], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 2u) != 0) {
        return -1;
    }
    {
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
            const uint8_t *nm = (const uint8_t *)mods[i].name;
            if (mods[i].id == 8u) {
                offs[8u] = frontier; /* the splice below writes intrinsic's ring words */
            }
            if (mods[i].id == 9u) {
                offs[9u] = frontier; /* the bag update below names op's doors */
            }
            frontier = lay_spec(band, cap, frontier, &lspec, nm, strlen(mods[i].name));
            if (frontier == 0u) {
                return -1;
            }
        }
    }
    if (pymergetic_rxf_intrinsic_core_word_set(
            band + offs[3], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 8u) != 0 ||
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[8], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 3u) != 0 ||
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[8], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 3u) != 0 ||
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[3], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 8u) != 0) {
        return -1;
    }

    /* the doors (the four the fold calls: word.sub 1, word.mul 2,
     * word.gt 6, value.copy 15 — the same texts op_doors.c lays);
     * the door Faces splice into op's item ring and op's bag
     * names them (the find walk the lowering's alias resolution
     * rides) */
    static const struct {
        uint64_t slot;
        const char *name;
        const char *text;
    } doors[4] = {
        {1u, "word_sub", "uint64_t f(uint64_t a, uint64_t b) { return a - b; }"},
        {2u, "word_mul", "uint64_t f(uint64_t a, uint64_t b) { return a * b; }"},
        {6u, "word_gt", "uint64_t f(uint64_t a, uint64_t b) { return a > b; }"},
        {15u, "value_copy", "uint64_t f(uint64_t v) { return v; }"},
    };
    size_t door_face_offs[4] = {0u, 0u, 0u, 0u};
    uint64_t door_face_ids[4] = {0u, 0u, 0u, 0u};
    for (unsigned s = 0u; s < 4u; ++s) {
        pymergetic_rxf_intrinsic_compiler_function_t fn;
        if (pymergetic_rxf_intrinsic_compiler_parse((const uint8_t *)doors[s].text,
                                                    strlen(doors[s].text), &fn) != 0) {
            return -1;
        }
        if (pymergetic_rxf_intrinsic_compiler_emit(
                PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_WASM32, &fn, 0, 0, 0, 0, 0,
                &door_em[s]) != 0) {
            return -1; /* the door body as a wasm module — the seat's import */
        }
        uint64_t face_id = 0u;
        uint64_t impl_id = 0u;
        uint64_t bin_id = 0u;
        if (pymergetic_rxf_intrinsic_index_mint(band, cap, &face_id) != 0 ||
            pymergetic_rxf_intrinsic_index_mint(band, cap, &impl_id) != 0 ||
            pymergetic_rxf_intrinsic_index_mint(band, cap, &bin_id) != 0) {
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
            word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, impl_id);
            word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u);
            word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                     impl_id);
            lspec.nwords = w;
            door_face_offs[s] = frontier;
            door_face_ids[s] = face_id;
            frontier = lay_spec(band, cap, frontier, &lspec, (const uint8_t *)doors[s].name,
                                strlen(doors[s].name));
            if (frontier == 0u) {
                return -1;
            }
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
            pymergetic_rxf_intrinsic_core_word_write(pairs, 8u, 42u);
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
            word_put(&lspec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ARCH, 42u);
            word_put(&lspec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY, 0u);
            word_put(&lspec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, 0u);
            word_put(&lspec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_EDITION_BIND, impl_id);
            lspec.nwords = w;
            lspec.len.payload = door_em[s].code;
            lspec.len.payload_bytes = door_em[s].code_len;
            lspec.len.payload_long = 1u;
            frontier = lay_spec(band, cap, frontier, &lspec, 0, 0u);
            if (frontier == 0u) {
                return -1;
            }
        }
    }

    /* the door item ring + op's bag: the four Faces ring among
     * themselves (find walks op's children through the bag) */
    for (unsigned s = 0u; s < 4u; ++s) {
        unsigned prev = (s == 0u) ? 3u : s - 1u;
        unsigned next = (s == 3u) ? 0u : s + 1u;
        if (pymergetic_rxf_intrinsic_core_word_set(band + door_face_offs[s], 3u,
                                                   PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV,
                                                   door_face_ids[prev]) != 0 ||
            pymergetic_rxf_intrinsic_core_word_set(band + door_face_offs[s], 3u,
                                                   PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT,
                                                   door_face_ids[next]) != 0) {
            return -1;
        }
    }
    if (pymergetic_rxf_intrinsic_core_word_set(band + offs[9], 3u,
                                               PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD,
                                               door_face_ids[0u]) != 0 ||
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[9], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 4u) != 0) {
        return -1;
    }

    /* setup: the index pairs build (the root's table) */
    if (pymergetic_rxf_intrinsic_bootstrap_setup(band, cap, frontier, 0x40000000u) != 0) {
        return -1;
    }

    /* the lowering: the pow256 fold */
    pymergetic_rxf_intrinsic_flow_lowered_t made;
    int rc = pymergetic_rxf_intrinsic_flow_lower(band, cap, &frontier, 7u, (const uint8_t *)POW256,
                                                 sizeof(POW256) - 1u, &made);
    if (rc != 0 || made.refuse != 0u) {
        return -1;
    }
    /* re-save: the family's pairs join the root's OWN table (the
     * save's law — the root table grows whole; bootstrap_setup
     * would lay a SECOND table place_of does not walk) */
    if (pymergetic_rxf_intrinsic_band_save(band, cap, frontier) != 0) {
        return -1;
    }
    *out_frontier = frontier;
    *out_impl_id = made.first_fn_impl_id;
    return 0;
}

/* one file out */
static int write_file(const char *path, const uint8_t *data, size_t len) {
    FILE *o = fopen(path, "wb");
    if (o == 0) {
        return -1;
    }
    if (len != 0u && fwrite(data, 1u, len, o) != len) {
        fclose(o);
        return -1;
    }
    fclose(o);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s <out-dir> <i>\n", argv[0]);
        return 2;
    }
    const char *dir = argv[1];
    uint64_t n = strtoull(argv[2], 0, 0);

    /* the band */
    static uint8_t band[128u * 1024u];
    memset(band, 0, sizeof(band));
    size_t frontier = 0u;
    uint64_t impl_id = 0u;
    if (build_band(band, sizeof(band), &frontier, &impl_id) != 0) {
        fprintf(stderr, "the band does not lay\n");
        return 1;
    }

    /* the bind: i = n — the fold's parameter frame (the same
     * walk the runner's argv bind spells: the first NAMED frame
     * under the stream Impl's bag; the reserved recursion/status
     * pair and the unnamed temps skip) */
    {
        size_t impl_off = 0u;
        if (pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), impl_id, &impl_off) != 0) {
            fprintf(stderr, "the stream Impl does not resolve\n");
            return 1;
        }
        pymergetic_rxf_intrinsic_core_layout_t impl;
        if (pymergetic_rxf_intrinsic_core_layout_read(band + impl_off, &impl) != 0) {
            fprintf(stderr, "the stream Impl does not read\n");
            return 1;
        }
        uint64_t fhead = 0u;
        uint64_t fcount = 0u;
        size_t place = 0u;
        if (pymergetic_rxf_intrinsic_core_word_place(
                &impl, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &place) == 0) {
            fhead = pymergetic_rxf_intrinsic_core_word_read(band + impl_off + place, 8u);
        }
        if (pymergetic_rxf_intrinsic_core_word_place(
                &impl, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &place) == 0) {
            fcount = pymergetic_rxf_intrinsic_core_word_read(band + impl_off + place, 8u);
        }
        int bound = 0;
        uint64_t fcur = fhead;
        for (uint64_t fi = 0u; fi < fcount && fcur != 0u; ++fi) {
            size_t foff = 0u;
            if (pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), fcur, &foff) != 0) {
                break;
            }
            pymergetic_rxf_intrinsic_core_layout_t flay;
            if (pymergetic_rxf_intrinsic_core_layout_read(band + foff, &flay) != 0) {
                break;
            }
            uint8_t nbuf[16];
            int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
                band + foff, pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf));
            if (got == 1 && nbuf[0] == (uint8_t)'i') {
                /* the param: write n (the value object's one word) */
                pymergetic_rxf_intrinsic_core_word_write(band + foff + flay.payload_off, 8u, n);
                bound = 1;
                break;
            }
            uint64_t nx = 0u;
            if (pymergetic_rxf_intrinsic_core_word_get(
                    band + foff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &nx) != 0) {
                break;
            }
            fcur = nx;
        }
        if (bound == 0) {
            fprintf(stderr, "the fold's parameter does not bind\n");
            return 1;
        }
    }

    /* the stream Impl's Face: the Impl's version.impl.bind */
    size_t impl_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), impl_id, &impl_off) != 0) {
        fprintf(stderr, "the stream Impl does not resolve\n");
        return 1;
    }
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + impl_off, &impl) != 0) {
        fprintf(stderr, "the stream Impl does not read\n");
        return 1;
    }
    size_t bplace = 0u;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &impl, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, &bplace) != 0) {
        fprintf(stderr, "the Impl names no Face\n");
        return 1;
    }
    uint64_t face_id = pymergetic_rxf_intrinsic_core_word_read(band + impl_off + bplace, 8u);

    /* THE HOT EDITION (the lowering lays no use.count — compose
     * .make does; the promote driver reads the word): the SAME
     * stream bytes and alias pairs as the lowered Impl, plus
     * the use.count word; current moves to it (the python seat's
     * own _pow256_band shape) */
    uint8_t stream_copy[8192];
    size_t stream_len = 0u;
    uint8_t alias_copy[16u * 16u];
    size_t alias_bytes = 0u;
    uint64_t nalias = 0u;
    {
        if (impl.payload_bytes > sizeof(stream_copy)) {
            fprintf(stderr, "the stream does not fit the copy\n");
            return 1;
        }
        memcpy(stream_copy, band + impl_off + impl.payload_off, impl.payload_bytes);
        stream_len = impl.payload_bytes;
        /* the alias pairs end at the payload start (bit-map.md —
         * the pairs ride after the last word, in bit order) */
        uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 7u);
        if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT) != 0u) {
            size_t aplace = 0u;
            if (pymergetic_rxf_intrinsic_core_word_place(
                    &impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT, &aplace) == 0) {
                nalias = pymergetic_rxf_intrinsic_core_word_read(band + impl_off + aplace, 8u);
            }
        }
        if (nalias > 16u || 16u * (size_t)nalias > sizeof(alias_copy)) {
            fprintf(stderr, "the alias table overflows the copy\n");
            return 1;
        }
        size_t alias_end = impl.payload_off;
        if (impl.pairs_len < 16u * (size_t)nalias) {
            fprintf(stderr, "the alias span walks backwards\n");
            return 1;
        }
        memcpy(alias_copy, band + impl_off + alias_end - 16u * (size_t)nalias,
               16u * (size_t)nalias);
        alias_bytes = 16u * (size_t)nalias;
    }
    uint64_t hot_impl = 0u;
    {
        uint64_t extra[6] = {
            7u, (uint64_t)PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_ALIAS_COUNT, nalias,
            7u, (uint64_t)PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT,   0u,
        };
        pymergetic_rxf_intrinsic_edition_made_t hot;
        if (pymergetic_rxf_intrinsic_edition_make(
                band, sizeof(band), &frontier, face_id, extra, 2u, stream_copy, stream_len,
                (nalias != 0u) ? alias_copy : 0, alias_bytes, &hot) != 0) {
            fprintf(stderr, "the hot edition does not lay\n");
            return 1;
        }
        hot_impl = hot.impl_id;
        if (pymergetic_rxf_intrinsic_edition_move(band, sizeof(band), face_id, hot_impl) != 0) {
            fprintf(stderr, "current does not move to the hot edition\n");
            return 1;
        }
        if (pymergetic_rxf_intrinsic_band_save(band, sizeof(band), frontier) != 0) {
            fprintf(stderr, "the save does not name the hot edition\n");
            return 1;
        }
    }

    /* THE HEAT: the hot edition's use.count crosses the threshold
     * (the same shape a thousand runs would make — the tests'
     * own fast path) */
    {
        size_t hot_off = 0u;
        if (pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), hot_impl, &hot_off) != 0) {
            fprintf(stderr, "the hot edition does not resolve\n");
            return 1;
        }
        if (pymergetic_rxf_intrinsic_core_word_set(
                band + hot_off, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, 1000u) != 0) {
            fprintf(stderr, "the heat does not set\n");
            return 1;
        }
    }

    /* THE PROMOTION: the driver fires for the wasm32 arch (S6:
     * the id 42 resolves to its object's NAME) */
    pymergetic_rxf_intrinsic_flow_promoted_t got;
    if (pymergetic_rxf_intrinsic_flow_promote(band, sizeof(band), &frontier, face_id, 42u, &got) !=
        0) {
        fprintf(stderr, "the wasm32 promote refuses\n");
        return 1;
    }
    if (pymergetic_rxf_intrinsic_band_save(band, sizeof(band), got.frontier) != 0) {
        fprintf(stderr, "the save names the promotion's objects\n");
        return 1;
    }

    /* the Binary's payload IS the module — read it off the band */
    pymergetic_rxf_intrinsic_core_layout_t bin;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + got.binary_off, &bin) != 0) {
        fprintf(stderr, "the Binary does not read\n");
        return 1;
    }
    const uint8_t *mod = band + got.binary_off + bin.payload_off;
    size_t mod_len = bin.payload_bytes;
    if (mod_len < 8u || mod[0] != 0x00u || mod[1] != 0x61u || mod[2] != 0x73u || mod[3] != 0x6Du) {
        fprintf(stderr, "the Binary's payload is not a wasm module\n");
        return 1;
    }
    /* THE ORIGIN: the Binary's code.edition.bind names the Impl the
     * bytes were emitted FROM (the hot edition) — the module's baked
     * RELATIVE offsets address its stream, so the SEAT enters the
     * body with the ORIGIN's band offset (the same law run.c's
     * native_enter spells for the native arms) */
    size_t origin_off = 0u;
    {
        uint8_t bc7 = pymergetic_rxf_intrinsic_core_caps_get(&bin.header, 7u);
        if ((bc7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_EDITION_BIND) == 0u ||
            pymergetic_rxf_intrinsic_core_word_place(
                &bin, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_EDITION_BIND, &bplace) != 0) {
            fprintf(stderr, "the Binary names no origin Impl\n");
            return 1;
        }
        uint64_t origin_id =
            pymergetic_rxf_intrinsic_core_word_read(band + got.binary_off + bplace, 8u);
        if (pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), origin_id, &origin_off) !=
            0) {
            fprintf(stderr, "the origin Impl does not resolve\n");
            return 1;
        }
        impl_off = origin_off;
    }

    /* the files */
    {
        char path[512];
        if (snprintf(path, sizeof(path), "%s/mod.wasm", dir) < 0) {
            return 1;
        }
        if (write_file(path, mod, mod_len) != 0) {
            fprintf(stderr, "the module does not write\n");
            return 1;
        }
        if (snprintf(path, sizeof(path), "%s/band.bin", dir) < 0) {
            return 1;
        }
        if (write_file(path, band, sizeof(band)) != 0) {
            fprintf(stderr, "the band does not write\n");
            return 1;
        }
        /* the door modules — the four bodies the fold calls */
        static const uint64_t door_slots[4] = {1u, 2u, 6u, 15u};
        for (unsigned s = 0u; s < 4u; ++s) {
            if (snprintf(path, sizeof(path), "%s/door_%" PRIu64 ".wasm", dir, door_slots[s]) < 0) {
                return 1;
            }
            if (write_file(path, door_em[s].code, door_em[s].code_len) != 0) {
                fprintf(stderr, "the door module does not write\n");
                return 1;
            }
        }
    }
    printf("impl_off %" PRIu64 " band_len %zu module %zu\n", (uint64_t)impl_off, sizeof(band),
           mod_len);
    return 0;
}
