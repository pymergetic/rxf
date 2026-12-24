/* The tier's aarch64 body under qemu: the execution proof of the
 * second arch (round T3).
 *
 * THE HARNESS (the aarch64 seat's own shape — aarch64_exec.c):
 * this driver runs ON THE HOST; it lowers the pow256 fold
 * through the floor door (flow.lower), binds the fold's
 * parameter (i) the way the runner does (the param frame's
 * value word), emits the composed Impl's step stream to
 * AARCH64 bytes (compiler/tier.h — the arch fork), then lays a
 * static ELF whose pages hold:
 *
 *   0x401000  the launcher: the five entry words baked into
 *             x0..x4 (band, band_len, impl_off, arch 41, ctx),
 *             bl into the body, exit(x0 & 0xFF) — the answer's
 *             low byte is the guest's exit code
 *   0x402000  the emitted body verbatim (the Binary's payload)
 *   0x403000  THE GUEST (one assembled blob, llvm-mc verified):
 *             THE BRIDGE (offset 0) — the alias-table law spelled
 *             in aarch64 words: the three doors the fold calls
 *             answered by hand (word.sub: a-b, word.mul: a*b,
 *             word.gt: a>b as 0/1), the argv/result words
 *             resolved through the band; THE LEAF (offset 0x9c)
 *             — offset_of(id) -> the id's payload-word place
 *             BAND-RELATIVE: the root's own pair table walked
 *             linearly (the saved-table law), the object's own
 *             payload_off field read byte by byte (the snippet
 *             law — the unaligned field never touches ldr);
 *             THE COND (offset 0x120) — the condition object's
 *             payload word, the one law run.c's tier_cond spells
 *   0x405000  THE BAND: the whole band bytes the host built
 *
 * THE ROOT'S OWN SHAPE the leaf bakes (the probe pinned it on
 * this driver's build_band): gate 0x9d, ext 0x04, caps 21 31 03
 * 9d — the pair table rides at +96 (after the ten words of the
 * caps-2/3/6 families), the pair count at +32 (the index.count
 * word, the third of the caps-2 family's words in bit order).
 * The leaf checks nothing else — the band this driver lays IS
 * the band the leaf walks (the same law aarch64_exec.c's data
 * page keeps: the driver and the guest agree by construction).
 *
 * THE PROOF: qemu-aarch64 runs the ELF; the exit code equals
 * pow256(i) & 0xFF — the stream's own answer, compared by
 * tests/test_rxf_tier_aarch64.py against both the arithmetic
 * and the interpreter's answer (flow.run_of on the host, the
 * stream path). The llvm-mc proof reads the body dump (the
 * third argument): every 4-byte word decodes.
 *
 * Mirrors the tier seat's aarch64 case (the LAY) — this is the
 * EXECUTION half.
 */

#include "pymergetic/rxf/intrinsic/band/save.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/bootstrap/setup.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"
#include "pymergetic/rxf/intrinsic/compiler/tier.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/flow/__init__.h"
#include "pymergetic/rxf/intrinsic/flow/lower.h"
#include "pymergetic/rxf/intrinsic/flow/run.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/intrinsic/index/next.h"
#include "pymergetic/rxf/types/object.h"

#include <elf.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* the fixed image law (the aarch64 seat's own shape) */
#define ELF_BASE    0x400000u
#define ENTRY_ADDR  0x401000u
#define BODY_AT     0x402000u
#define GUEST_AT    0x403000u
#define BAND_AT     0x405000u
#define BAND_ROOM   0x20000u /* 128 KiB — the band buffer's whole size, page-rounded */
#define IMAGE_SIZE  0x60000u

/* the guest blob's own offsets (the assembled layout) */
#define GUEST_BRIDGE_OFF 0u
#define GUEST_LEAF_OFF   0xC4u
#define GUEST_COND_OFF   0x388u
#define GUEST_BYTES      960u

/* the pow256 fold (test_rxf_perf's own shape) */
static const char POW256[] =
    "\"\"\"The fold: 256 raised to i.\"\"\"\n"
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

/* the band the fold needs (lower.c's own shape): root, the
 * types.uint subtree, the op cluster with the doors' binaries —
 * answers the frontier and the lowered pow256 Impl's id */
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
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT, 100u); /* S6: the mints sit above the arch object's 40 */
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, 0u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE, 0x216A6230667872ull);
        spec.nwords = w;
        size_t obj_len = 0u;
        /* the root's own room: the header + the ten words + the
         * 1024-pair table the payload names — 16480 bytes, so
         * the write buffer carries 17 KiB (the honest fit) */
        static uint8_t buf[17u * 1024u];
        if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0
            || obj_len > sizeof(buf)
            || pymergetic_rxf_intrinsic_core_make_write(&spec, buf, sizeof(buf)) != 0) {
            return -1;
        }
        size_t off = 0u;
        if (pymergetic_rxf_intrinsic_band_write(band, cap, &frontier, buf, obj_len, &off) != 0) {
            return -1;
        }
    }
    /* ROUND S6 — THE EMIT READS THE NAME: the band carries the
     * named arch objects (the seed's words) — the tier emit for
     * aarch64 resolves the id 41 to its object's NAME */
    {
        static const struct {
            uint64_t me;
            const char *name;
        } archs[2] = {
            {40u, "x86_64"},
            {41u, "aarch64"},
        };
        for (unsigned ai = 0u; ai < 2u; ++ai) {
            pymergetic_rxf_intrinsic_core_make_t spec;
            memset(&spec, 0, sizeof(spec));
            spec.len.name_len_is_set = 1u;
            spec.len.name = (const uint8_t *)archs[ai].name;
            spec.len.name_bytes = strlen(archs[ai].name);
            unsigned w = 0u;
            word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME,
                     archs[ai].me);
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
            if (pymergetic_rxf_intrinsic_band_write(band, cap, &frontier, abuf, obj_len,
                                                    &off2)
                != 0) {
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
        {1u, "pymergetic", 0u, 0, 0u},
        {2u, "rxf", 1u, 0, 0u},
        {3u, "types", 2u, 0, 0u},
        {19u, "uint", 3u, 0, 0u},
        {21u, "u16", 19u, 1, 5u},
        {22u, "u32", 19u, 1, 6u},
        {5u, 0, 19u, 2, 21u},
        {6u, 0, 19u, 2, 22u},
        {7u, "pow_module", 0u, 0, 0u},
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
    if (pymergetic_rxf_intrinsic_core_word_set(band + offs[21], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 22u) != 0
        || pymergetic_rxf_intrinsic_core_word_set(band + offs[21], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 22u) != 0
        || pymergetic_rxf_intrinsic_core_word_set(band + offs[22], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 21u) != 0
        || pymergetic_rxf_intrinsic_core_word_set(band + offs[22], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 21u) != 0) {
        return -1;
    }

    /* the op cluster (lower.c's own wiring): intrinsic(8) -> op(9),
     * every door a Face + Impl + Binary; the Binary's payload is
     * the door's own unit text emitted to x86_64 (a PLACEHOLDER
     * on the aarch64 guest — the bridge answers the door's law
     * by hand; the pair's SHAPE is what the fold's alias pairs
     * resolve) */
    if (pymergetic_rxf_intrinsic_core_word_set(band + offs[2], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 8u) != 0
        || pymergetic_rxf_intrinsic_core_word_set(band + offs[2], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 2u) != 0) {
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
    if (pymergetic_rxf_intrinsic_core_word_set(band + offs[3], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 8u) != 0
        || pymergetic_rxf_intrinsic_core_word_set(band + offs[8], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 3u) != 0
        || pymergetic_rxf_intrinsic_core_word_set(band + offs[8], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 3u) != 0
        || pymergetic_rxf_intrinsic_core_word_set(band + offs[3], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 8u) != 0) {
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
        if (pymergetic_rxf_intrinsic_compiler_parse(
                (const uint8_t *)doors[s].text, strlen(doors[s].text), &fn
            )
            != 0) {
            return -1;
        }
        pymergetic_rxf_intrinsic_compiler_emitted_t em;
        if (pymergetic_rxf_intrinsic_compiler_emit(PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64, &fn, 0, 0, 0, 0, 0, &em) != 0) {
            return -1; /* the placeholder bytes: the pair's shape, never run */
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
            word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, impl_id);
            word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u);
            word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, impl_id);
            lspec.nwords = w;
            door_face_offs[s] = frontier;
            door_face_ids[s] = face_id;
            frontier = lay_spec(
                band, cap, frontier, &lspec, (const uint8_t *)doors[s].name, strlen(doors[s].name)
            );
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

    /* the door item ring + op's bag: the four Faces ring among
     * themselves (find walks op's children through the bag) */
    for (unsigned s = 0u; s < 4u; ++s) {
        unsigned prev = (s == 0u) ? 3u : s - 1u;
        unsigned next = (s == 3u) ? 0u : s + 1u;
        if (pymergetic_rxf_intrinsic_core_word_set(
                band + door_face_offs[s], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV,
                door_face_ids[prev]
            )
            != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + door_face_offs[s], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT,
                   door_face_ids[next]
               )
                != 0) {
            return -1;
        }
    }
    if (pymergetic_rxf_intrinsic_core_word_set(band + offs[9], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, door_face_ids[0u]) != 0
        || pymergetic_rxf_intrinsic_core_word_set(band + offs[9], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 4u) != 0) {
        return -1;
    }

    /* setup: the index pairs build (the root's table) */
    if (pymergetic_rxf_intrinsic_bootstrap_setup(band, cap, frontier, 0x40000000u) != 0) {
        return -1;
    }

    /* the lowering: the pow256 fold */
    pymergetic_rxf_intrinsic_flow_lowered_t made;
    int rc = pymergetic_rxf_intrinsic_flow_lower(
        band, cap, &frontier, 7u, (const uint8_t *)POW256, sizeof(POW256) - 1u, &made
    );
    if (rc != 0 || made.refuse != 0u) {
        return -1;
    }
    /* re-save: the family's pairs join the root's OWN table (the
     * save's law — the root table grows whole; bootstrap_setup
     * would lay a SECOND table the guest leaf does not walk) */
    if (pymergetic_rxf_intrinsic_band_save(band, cap, frontier) != 0) {
        return -1;
    }
    *out_frontier = frontier;
    *out_impl_id = made.first_fn_impl_id;
    return 0;
}

/* THE GUEST BLOB — one assembled image, llvm-mc verified (the
 * words below answer /tmp's own llvm-mc round trip at the round
 * this file was written; the law is aarch64_exec.c's bridge:
 * the bytes ARE the proof's bridge, hand-checked against the
 * disassembly). The layout the constants above name:
 *   +0x000 the bridge (the three doors, the argv/result law)
 *   +0x09c the leaf (offset_of: the root's pair walk, the
 *          object's payload_off field read byte by byte)
 *   +0x120 the cond (the condition object's payload word) */
static const uint8_t GUEST[GUEST_BYTES] = {
    0xFDu, 0x7Bu, 0xBAu, 0xA9u, 0xF4u, 0x57u, 0x01u, 0xA9u, 0xF6u, 0x5Fu, 0x02u, 0xA9u, 0xF8u, 0x67u, 0x03u, 0xA9u,
    0xFAu, 0x6Fu, 0x04u, 0xA9u, 0xF7u, 0x03u, 0x04u, 0xAAu, 0xF8u, 0x06u, 0x40u, 0xF9u, 0xF9u, 0x0Au, 0x40u, 0xF9u,
    0xECu, 0x0Eu, 0x40u, 0xF9u, 0x3Fu, 0x0Bu, 0x00u, 0xF1u, 0x6Bu, 0x00u, 0x00u, 0x54u, 0xF6u, 0x12u, 0x40u, 0xF9u,
    0x02u, 0x00u, 0x00u, 0x14u, 0x16u, 0x00u, 0x80u, 0xD2u, 0xEEu, 0x03u, 0x0Cu, 0xAAu, 0x22u, 0x00u, 0x00u, 0x94u,
    0x1Au, 0x68u, 0x6Fu, 0xF8u, 0xEEu, 0x03u, 0x16u, 0xAAu, 0x1Fu, 0x00u, 0x00u, 0x94u, 0x1Bu, 0x68u, 0x6Fu, 0xF8u,
    0x1Fu, 0x07u, 0x00u, 0xF1u, 0x20u, 0x01u, 0x00u, 0x54u, 0x1Fu, 0x0Bu, 0x00u, 0xF1u, 0x20u, 0x01u, 0x00u, 0x54u,
    0x1Fu, 0x1Bu, 0x00u, 0xF1u, 0x20u, 0x01u, 0x00u, 0x54u, 0x1Fu, 0x3Fu, 0x00u, 0xF1u, 0x40u, 0x01u, 0x00u, 0x54u,
    0x1Cu, 0x00u, 0x80u, 0xD2u, 0x09u, 0x00u, 0x00u, 0x14u, 0x5Cu, 0x03u, 0x1Bu, 0xCBu, 0x07u, 0x00u, 0x00u, 0x14u,
    0x5Cu, 0x7Fu, 0x1Bu, 0x9Bu, 0x05u, 0x00u, 0x00u, 0x14u, 0x5Fu, 0x03u, 0x1Bu, 0xEBu, 0xFCu, 0xD7u, 0x9Fu, 0x9Au,
    0x02u, 0x00u, 0x00u, 0x14u, 0xFCu, 0x03u, 0x1Au, 0xAAu, 0x2Cu, 0x0Fu, 0x00u, 0x91u, 0xEEu, 0x7Au, 0x6Cu, 0xF8u,
    0x09u, 0x00u, 0x00u, 0x94u, 0x1Cu, 0x68u, 0x2Fu, 0xF8u, 0xE0u, 0x03u, 0x1Cu, 0xAAu, 0xFAu, 0x6Fu, 0x44u, 0xA9u,
    0xF8u, 0x67u, 0x43u, 0xA9u, 0xF6u, 0x5Fu, 0x42u, 0xA9u, 0xF4u, 0x57u, 0x41u, 0xA9u, 0xFDu, 0x7Bu, 0xC6u, 0xA8u,
    0xC0u, 0x03u, 0x5Fu, 0xD6u, 0x10u, 0x0Cu, 0x8Au, 0xD2u, 0x10u, 0x08u, 0xA0u, 0xF2u, 0x0Au, 0x00u, 0x8Au, 0xD2u,
    0x0Au, 0x08u, 0xA0u, 0xF2u, 0x51u, 0x11u, 0x40u, 0xF9u, 0x0Fu, 0x00u, 0x80u, 0xD2u, 0x51u, 0x15u, 0x00u, 0xB4u,
    0x09u, 0x02u, 0x40u, 0xF9u, 0x3Fu, 0x01u, 0x0Eu, 0xEBu, 0x80u, 0x00u, 0x00u, 0x54u, 0x10u, 0x42u, 0x00u, 0x91u,
    0x31u, 0x06u, 0x00u, 0xD1u, 0xFAu, 0xFFu, 0xFFu, 0x17u, 0x0Fu, 0x06u, 0x40u, 0xF9u, 0x4Bu, 0x01u, 0x0Fu, 0x8Bu,
    0x6Du, 0x01u, 0x40u, 0x39u, 0x2Cu, 0x00u, 0x80u, 0xD2u, 0xBFu, 0x01u, 0x19u, 0x72u, 0x40u, 0x00u, 0x00u, 0x54u,
    0x8Cu, 0x05u, 0x00u, 0x91u, 0xE9u, 0x03u, 0x0Cu, 0xAAu, 0xBFu, 0x01u, 0x1Eu, 0x72u, 0x60u, 0x00u, 0x00u, 0x54u,
    0x62u, 0x69u, 0x69u, 0x38u, 0x29u, 0x05u, 0x00u, 0x91u, 0xBFu, 0x01u, 0x1Du, 0x72u, 0x60u, 0x00u, 0x00u, 0x54u,
    0x63u, 0x69u, 0x69u, 0x38u, 0x29u, 0x05u, 0x00u, 0x91u, 0xBFu, 0x01u, 0x1Cu, 0x72u, 0x40u, 0x00u, 0x00u, 0x54u,
    0x29u, 0x05u, 0x00u, 0x91u, 0xBFu, 0x01u, 0x1Bu, 0x72u, 0x40u, 0x00u, 0x00u, 0x54u, 0x29u, 0x05u, 0x00u, 0x91u,
    0xBFu, 0x01u, 0x1Au, 0x72u, 0x40u, 0x00u, 0x00u, 0x54u, 0x29u, 0x05u, 0x00u, 0x91u, 0xBFu, 0x01u, 0x19u, 0x72u,
    0x40u, 0x00u, 0x00u, 0x54u, 0x29u, 0x05u, 0x00u, 0x91u, 0x42u, 0x00u, 0x00u, 0x36u, 0x29u, 0x21u, 0x00u, 0x91u,
    0x42u, 0x00u, 0x08u, 0x36u, 0x29u, 0x21u, 0x00u, 0x91u, 0x42u, 0x00u, 0x10u, 0x36u, 0x29u, 0x05u, 0x00u, 0x91u,
    0x42u, 0x00u, 0x18u, 0x36u, 0x29u, 0x21u, 0x00u, 0x91u, 0x42u, 0x00u, 0x20u, 0x36u, 0x29u, 0x05u, 0x00u, 0x91u,
    0x42u, 0x00u, 0x28u, 0x36u, 0x29u, 0x21u, 0x00u, 0x91u, 0x42u, 0x00u, 0x30u, 0x36u, 0x29u, 0x05u, 0x00u, 0x91u,
    0x42u, 0x00u, 0x38u, 0x36u, 0x29u, 0x21u, 0x00u, 0x91u, 0x43u, 0x00u, 0x18u, 0x36u, 0x29u, 0x05u, 0x00u, 0x91u,
    0x28u, 0x00u, 0x80u, 0xD2u, 0x04u, 0x00u, 0x80u, 0x52u, 0x05u, 0x00u, 0x80u, 0x52u, 0x06u, 0x00u, 0x80u, 0x52u,
    0x07u, 0x00u, 0x80u, 0x52u, 0xBFu, 0x01u, 0x19u, 0x72u, 0x40u, 0x00u, 0x00u, 0x54u, 0x08u, 0x05u, 0x00u, 0x91u,
    0xBFu, 0x01u, 0x1Eu, 0x72u, 0x60u, 0x00u, 0x00u, 0x54u, 0x62u, 0x69u, 0x68u, 0x38u, 0x08u, 0x05u, 0x00u, 0x91u,
    0xBFu, 0x01u, 0x1Du, 0x72u, 0x60u, 0x00u, 0x00u, 0x54u, 0x63u, 0x69u, 0x68u, 0x38u, 0x08u, 0x05u, 0x00u, 0x91u,
    0xBFu, 0x01u, 0x1Cu, 0x72u, 0x60u, 0x00u, 0x00u, 0x54u, 0x64u, 0x69u, 0x68u, 0x38u, 0x08u, 0x05u, 0x00u, 0x91u,
    0xBFu, 0x01u, 0x1Bu, 0x72u, 0x60u, 0x00u, 0x00u, 0x54u, 0x65u, 0x69u, 0x68u, 0x38u, 0x08u, 0x05u, 0x00u, 0x91u,
    0xBFu, 0x01u, 0x1Au, 0x72u, 0x60u, 0x00u, 0x00u, 0x54u, 0x66u, 0x69u, 0x68u, 0x38u, 0x08u, 0x05u, 0x00u, 0x91u,
    0xBFu, 0x01u, 0x19u, 0x72u, 0x60u, 0x00u, 0x00u, 0x54u, 0x67u, 0x69u, 0x68u, 0x38u, 0x08u, 0x05u, 0x00u, 0x91u,
    0x14u, 0x00u, 0x80u, 0xD2u, 0x43u, 0x00u, 0x00u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x43u, 0x00u, 0x08u, 0x36u,
    0x94u, 0x06u, 0x00u, 0x91u, 0x43u, 0x00u, 0x10u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x43u, 0x00u, 0x20u, 0x36u,
    0x94u, 0x06u, 0x00u, 0x91u, 0x43u, 0x00u, 0x28u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x43u, 0x00u, 0x30u, 0x36u,
    0x94u, 0x06u, 0x00u, 0x91u, 0x43u, 0x00u, 0x38u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x44u, 0x00u, 0x00u, 0x36u,
    0x94u, 0x06u, 0x00u, 0x91u, 0x44u, 0x00u, 0x08u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x44u, 0x00u, 0x10u, 0x36u,
    0x94u, 0x06u, 0x00u, 0x91u, 0x44u, 0x00u, 0x18u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x44u, 0x00u, 0x20u, 0x36u,
    0x94u, 0x06u, 0x00u, 0x91u, 0x44u, 0x00u, 0x28u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x44u, 0x00u, 0x30u, 0x36u,
    0x94u, 0x06u, 0x00u, 0x91u, 0x44u, 0x00u, 0x38u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x45u, 0x00u, 0x00u, 0x36u,
    0x94u, 0x06u, 0x00u, 0x91u, 0x45u, 0x00u, 0x08u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x45u, 0x00u, 0x10u, 0x36u,
    0x94u, 0x06u, 0x00u, 0x91u, 0x45u, 0x00u, 0x18u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x45u, 0x00u, 0x20u, 0x36u,
    0x94u, 0x06u, 0x00u, 0x91u, 0x45u, 0x00u, 0x28u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x45u, 0x00u, 0x30u, 0x36u,
    0x94u, 0x06u, 0x00u, 0x91u, 0x45u, 0x00u, 0x38u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x46u, 0x00u, 0x00u, 0x36u,
    0x94u, 0x06u, 0x00u, 0x91u, 0x46u, 0x00u, 0x08u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x46u, 0x00u, 0x10u, 0x36u,
    0x94u, 0x06u, 0x00u, 0x91u, 0x46u, 0x00u, 0x18u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x46u, 0x00u, 0x20u, 0x36u,
    0x94u, 0x06u, 0x00u, 0x91u, 0x46u, 0x00u, 0x28u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x46u, 0x00u, 0x30u, 0x36u,
    0x94u, 0x06u, 0x00u, 0x91u, 0x46u, 0x00u, 0x38u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x47u, 0x00u, 0x00u, 0x36u,
    0x94u, 0x06u, 0x00u, 0x91u, 0x47u, 0x00u, 0x08u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x47u, 0x00u, 0x10u, 0x36u,
    0x94u, 0x06u, 0x00u, 0x91u, 0x47u, 0x00u, 0x18u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x47u, 0x00u, 0x20u, 0x36u,
    0x94u, 0x06u, 0x00u, 0x91u, 0x47u, 0x00u, 0x28u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x47u, 0x00u, 0x30u, 0x36u,
    0x94u, 0x06u, 0x00u, 0x91u, 0x47u, 0x00u, 0x38u, 0x36u, 0x94u, 0x06u, 0x00u, 0x91u, 0x74u, 0x00u, 0x00u, 0xB4u,
    0x29u, 0x1Du, 0x00u, 0x91u, 0x29u, 0xF1u, 0x7Du, 0x92u, 0x88u, 0xF2u, 0x7Du, 0xD3u, 0x29u, 0x01u, 0x08u, 0x8Bu,
    0xEFu, 0x01u, 0x09u, 0x8Bu, 0xC0u, 0x03u, 0x5Fu, 0xD6u, 0xFDu, 0x7Bu, 0xBAu, 0xA9u, 0xF4u, 0x57u, 0x01u, 0xA9u,
    0xF6u, 0x5Fu, 0x02u, 0xA9u, 0xF8u, 0x67u, 0x03u, 0xA9u, 0xFAu, 0x6Fu, 0x04u, 0xA9u, 0xEEu, 0x03u, 0x03u, 0xAAu,
    0x49u, 0xFFu, 0xFFu, 0x97u, 0x00u, 0x68u, 0x6Fu, 0xF8u, 0xFAu, 0x6Fu, 0x44u, 0xA9u, 0xF8u, 0x67u, 0x43u, 0xA9u,
    0xF6u, 0x5Fu, 0x42u, 0xA9u, 0xF4u, 0x57u, 0x41u, 0xA9u, 0xFDu, 0x7Bu, 0xC6u, 0xA8u, 0xC0u, 0x03u, 0x5Fu, 0xD6u,
};

/* movz/movk the full 64-bit word — the FOUR parts the way
 * emit.c's a64_mov_imm spells (the launcher bakes real band
 * addresses; every part matters) */
static void put32(uint8_t *at, uint32_t insn) {
    at[0] = (uint8_t)insn;
    at[1] = (uint8_t)(insn >> 8);
    at[2] = (uint8_t)(insn >> 16);
    at[3] = (uint8_t)(insn >> 24);
}

static void emit_mov64(uint8_t **p, unsigned rd, uint64_t v) {
    put32(*p, 0xD2800000u | (((uint32_t)(v & 0xFFFFu)) << 5) | (uint32_t)rd);
    *p += 4u;
    for (uint32_t hw = 1u; hw < 4u; ++hw) {
        uint32_t part = (uint32_t)((v >> (16u * hw)) & 0xFFFFu);
        put32(*p, 0xF2800000u | (part << 5) | (hw << 21) | (uint32_t)rd);
        *p += 4u;
    }
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s <out.elf> <i> [body.bin]\n", argv[0]);
        return 2;
    }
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
                &impl, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &place
            )
            == 0) {
            fhead = pymergetic_rxf_intrinsic_core_word_read(band + impl_off + place, 8u);
        }
        if (pymergetic_rxf_intrinsic_core_word_place(
                &impl, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &place
            )
            == 0) {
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
                band + foff, pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf)
            );
            if (got == 1 && nbuf[0] == (uint8_t)'i') {
                /* the param: write n (the value object's one word) */
                pymergetic_rxf_intrinsic_core_word_write(
                    band + foff + flay.payload_off, 8u, n
                );
                bound = 1;
                break;
            }
            uint64_t nx = 0u;
            if (pymergetic_rxf_intrinsic_core_word_get(
                    band + foff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &nx
                )
                != 0) {
                break;
            }
            fcur = nx;
        }
        if (bound == 0) {
            fprintf(stderr, "the fold's parameter does not bind\n");
            return 1;
        }
    }

    /* THE EMIT: the stream -> aarch64 bytes (the arch fork); the
     * bridge/cond addresses are the guest's own pages */
    size_t impl_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), impl_id, &impl_off) != 0) {
        fprintf(stderr, "the stream Impl does not resolve\n");
        return 1;
    }
    pymergetic_rxf_intrinsic_compiler_tier_emitted_t em;
    if (pymergetic_rxf_intrinsic_compiler_tier_emit_arch(
            band, sizeof(band), impl_off, 41u,
            (pymergetic_rxf_intrinsic_compiler_tier_bridge_t)(uintptr_t)(GUEST_AT
                                                                        + GUEST_BRIDGE_OFF),
            (pymergetic_rxf_intrinsic_compiler_tier_cond_t)(uintptr_t)(GUEST_AT
                                                                        + GUEST_COND_OFF),
            &em
        )
        != 0) {
        fprintf(stderr, "the aarch64 emit refuses\n");
        return 1;
    }
    if (em.code_len + 64u > 0x1000u) {
        fprintf(stderr, "the body does not fit its page\n");
        return 1;
    }
    if ((em.code_len & 3u) != 0u) {
        fprintf(stderr, "the aarch64 body is not word-aligned\n");
        return 1;
    }
    /* the optional raw-body dump (the llvm-mc proof reads it) */
    if (argc > 3 && argv[3][0] != 0) {
        FILE *b = fopen(argv[3], "wb");
        if (b == 0) {
            fprintf(stderr, "the body dump does not open\n");
            return 1;
        }
        fwrite(em.code, 1, em.code_len, b);
        fclose(b);
    }

    /* THE IMAGE */
    uint8_t *img = (uint8_t *)calloc(1, IMAGE_SIZE);
    if (img == 0) {
        return 1;
    }

    /* the ELF header (aarch64_exec.c's own shape) */
    Elf64_Ehdr *eh = (Elf64_Ehdr *)img;
    eh->e_ident[EI_MAG0] = 0x7Fu;
    eh->e_ident[EI_MAG1] = 'E';
    eh->e_ident[EI_MAG2] = 'L';
    eh->e_ident[EI_MAG3] = 'F';
    eh->e_ident[EI_CLASS] = ELFCLASS64;
    eh->e_ident[EI_DATA] = ELFDATA2LSB;
    eh->e_ident[EI_VERSION] = 1;
    eh->e_ident[EI_OSABI] = 3;
    eh->e_type = ET_EXEC;
    eh->e_machine = EM_AARCH64;
    eh->e_version = 1;
    eh->e_entry = ENTRY_ADDR;
    eh->e_phoff = sizeof(Elf64_Ehdr);
    eh->e_ehsize = sizeof(Elf64_Ehdr);
    eh->e_phentsize = sizeof(Elf64_Phdr);
    eh->e_phnum = 1;
    Elf64_Phdr *ph = (Elf64_Phdr *)(img + sizeof(Elf64_Ehdr));
    ph->p_type = PT_LOAD;
    ph->p_flags = PF_R | PF_W | PF_X;
    ph->p_offset = 0;
    ph->p_vaddr = ELF_BASE;
    ph->p_paddr = ELF_BASE;
    ph->p_filesz = BAND_AT - ELF_BASE + BAND_ROOM;
    ph->p_memsz = BAND_AT - ELF_BASE + BAND_ROOM;
    ph->p_align = 0x1000u;

    /* the launcher: the five entry words (five movz/movk quads =
     * 80 bytes), the bl into the body, the answer's low byte to
     * the exit code */
    {
        uint8_t *p = img + (ENTRY_ADDR - ELF_BASE);
        emit_mov64(&p, 0u, BAND_AT);                 /* x0 = band */
        emit_mov64(&p, 1u, (uint64_t)sizeof(band));  /* x1 = band_len */
        emit_mov64(&p, 2u, impl_off);                /* x2 = impl_off */
        emit_mov64(&p, 3u, 41u);                     /* x3 = arch_id */
        emit_mov64(&p, 4u, 0u);                      /* x4 = ctx (none) */
        /* bl BODY_AT: imm26 = (BODY_AT - (ENTRY_ADDR + 80)) / 4 */
        {
            int64_t delta = (int64_t)BODY_AT - (int64_t)(ENTRY_ADDR + 80u);
            put32(p, 0x94000000u | ((uint32_t)((delta / 4) & 0x3FFFFFFu)));
            p += 4u;
        }
        /* and x0, x0, #0xFF — the exit code carries the low byte
         * (the bitmask-immediate encoding llvm-mc verified:
         * and x0, x0, #0xff = 0x92401C00) */
        put32(p, 0x92401C00u);
        p += 4u;
        put32(p, 0xD2800BA8u); /* mov x8, #93 (exit) */
        p += 4u;
        put32(p, 0xD4000001u); /* svc #0 */
    }

    /* the body: the emitted bytes verbatim */
    memcpy(img + (BODY_AT - ELF_BASE), em.code, em.code_len);

    /* the guest: the bridge, the leaf, the cond */
    memcpy(img + (GUEST_AT - ELF_BASE), GUEST, GUEST_BYTES);

    /* the band page */
    memcpy(img + (BAND_AT - ELF_BASE), band, sizeof(band));

    FILE *o = fopen(argv[1], "wb");
    if (o == 0) {
        free(img);
        return 1;
    }
    fwrite(img, 1, IMAGE_SIZE, o);
    fclose(o);
    free(img);
    printf("wrote %s: body %zu bytes, band %zu bytes\n", argv[1], em.code_len, sizeof(band));
    return 0;
}
