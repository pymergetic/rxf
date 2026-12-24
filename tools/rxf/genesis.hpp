/* rxf band genesis — the minimal band the rx group lowers onto.
 *
 * The same tree the C seat proves (tests/rxf_c/lower.c's
 * build_band, the op cluster of round 15): root (a 256-pair
 * index), pymergetic.rxf.types.uint with u16/u32 Faces + Impls,
 * the intrinsic.op cluster with the sixteen operator doors (a
 * Face + Impl + Binary each, the Binary the door's own unit text
 * emitted to x86_64 by the floor compiler), and the empty
 * `main` module the lowered text lands under. Saved (the pairs
 * follow the walk) — what `rxf rx compile` extends.
 *
 * The lay is table-driven (the node specs); the door texts are
 * the op cluster's own bodies, verbatim from the proven seat.
 */

#include "pymergetic/rxf/intrinsic/band/save.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/bootstrap/setup.h"
#include "pymergetic/rxf/intrinsic/compiler/__init__.h" /* function_t */
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/index/next.h"
#include "pymergetic/rxf/types/object.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace rxf_genesis {

using pymergetic::rxf::intrinsic::core::make_t;
using pymergetic::rxf::intrinsic::core::make_word_t;

/* a word setter (the C++20 seat refuses compound literals) */
inline void word_put(make_t *spec, size_t *w, unsigned caps_k, uint8_t bit, uint64_t value) {
    spec->words[*w].caps_k = caps_k;
    spec->words[*w].bit = bit;
    spec->words[*w].value = value;
    ++*w;
}

/* lay one object at the frontier; answers the new frontier (0: fail) */
inline size_t lay_spec(uint8_t *band, size_t cap, size_t frontier, const make_t *spec_in,
                       const uint8_t *name, size_t name_len) {
    make_t spec = *spec_in;
    if (name != nullptr) {
        spec.len.name_len_is_set = 1u;
        spec.len.name = name;
        spec.len.name_bytes = name_len;
    }
    size_t obj_len = 0;
    if (pymergetic::rxf::intrinsic::core::make_measure(spec, obj_len) != 0) {
        return 0;
    }
    std::vector<uint8_t> buf(obj_len, 0);
    if (pymergetic::rxf::intrinsic::core::make_write(spec, buf.data(), buf.size()) != 0) {
        return 0;
    }
    size_t off = 0;
    if (pymergetic::rxf::intrinsic::band::write(band, cap, frontier, buf.data(), obj_len, off)
        != 0) {
        return 0;
    }
    return frontier;
}

/* the sixteen operator doors — the op cluster's own unit texts
 * (tests/rxf_c/lower.c, verbatim) */
struct door_spec {
    const char *name;
    const char *text;
};
inline const door_spec DOORS[16] = {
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
    {"field_get",
     "uint64_t f(uint64_t at, uint64_t width) { uint64_t v = 0; uint64_t i = width;"
     " while (i > 0) { i = i - 1; v = v * 256 + at[i]; } return v; }"},
    {"field_set",
     "uint64_t f(uint64_t at, uint64_t width, uint64_t v) { uint64_t i = 0;"
     " while (i < width) { at[i] = v % 256; v = v / 256; i = i + 1; } return v; }"},
    {"value_copy", "uint64_t f(uint64_t v) { return v; }"},
};

/* build the genesis band into buf; answers the frontier (0: fail) */
inline size_t build(uint8_t *band, size_t cap) {
    size_t frontier = 0;

    /* the root: a wide table (256 pairs) — lowering mints many */
    {
        make_t spec;
        std::memset(&spec, 0, sizeof(spec));
        spec.len.payload_long = 1;
        spec.len.payload_bytes = 256u * 16u;
        size_t w = 0;
        word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, 0u);
        word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE, 256u);
        word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, 0u);
        word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 1u);
        word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 2u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT, 255u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET, 0u);
        /* S6: mint 100 — the door families mint above every laid
         * id (the named arch object's 40 included) */
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT, 100u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, 0u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE,
                 0x216A6230667872ull);
        spec.nwords = w;
        frontier = lay_spec(band, cap, frontier, &spec, nullptr, 0);
        if (frontier == 0u) {
            return 0;
        }
        /* ROUND S6 — THE EMIT READS THE NAME: the band carries the
         * named arch objects (the seed's words) — the setup's
         * self-build and the pack cross-emit resolve each id to
         * its object's NAME */
        {
            static const struct {
                uint64_t me;
                const char *name;
            } archs[2] = {
                {40u, "x86_64"},
                {41u, "aarch64"},
            };
            for (unsigned ai = 0u; ai < 2u; ++ai) {
                make_t as;
                std::memset(&as, 0, sizeof(as));
                as.len.name_len_is_set = 1u;
                as.len.name = (const uint8_t *)archs[ai].name;
                as.len.name_bytes = std::strlen(archs[ai].name);
                size_t aw = 0u;
                word_put(&as, &aw, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME,
                         archs[ai].me);
                as.nwords = aw;
                frontier = lay_spec(band, cap, frontier, &as, nullptr, 0);
                if (frontier == 0u) {
                    return 0;
                }
            }
        }
    }

    /* the tree nodes: modules, the uint Faces/Impls, the main module */
    struct node_spec {
        uint64_t id;
        const char *name;
        uint64_t parent;
        int kind; /* 0 module, 1 face, 2 impl */
        uint64_t impl;
        uint64_t width; /* the scalar Impls' layout.width */
    };
    const node_spec NODES[] = {
        {1u, "pymergetic", 0u, 0, 0u, 0u},
        {2u, "rxf", 1u, 0, 0u, 0u},
        {3u, "types", 2u, 0, 0u, 0u},
        {19u, "uint", 3u, 0, 0u, 0u},
        {21u, "u16", 19u, 1, 5u, 0u},
        {22u, "u32", 19u, 1, 6u, 0u},
        {5u, nullptr, 19u, 2, 21u, 2u},
        {6u, nullptr, 19u, 2, 22u, 4u},
        {7u, "main", 0u, 0, 0u, 0u},
    };
    std::vector<size_t> offs(32, 0);
    for (const node_spec &n : NODES) {
        make_t spec;
        std::memset(&spec, 0, sizeof(spec));
        size_t w = 0;
        word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, n.id);
        word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, n.id);
        word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, n.id);
        word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, n.parent);
        if (n.kind == 0) {
            uint64_t head = 0;
            uint64_t count = 0;
            if (n.id == 1u) {
                head = 2u;
                count = 1u;
            } else if (n.id == 2u) {
                head = 8u; /* rxf holds intrinsic (below) + types */
                count = 2u;
            } else if (n.id == 3u) {
                head = 19u;
                count = 1u;
            } else if (n.id == 19u) {
                head = 21u;
                count = 2u;
            }
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, head);
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, count);
        } else if (n.kind == 1) {
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, n.impl);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                     n.impl);
        } else {
            word_put(&spec, &w, 3u, 0x40u, 0u);
            word_put(&spec, &w, 3u, 0x80u, 0u);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, n.id);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, n.id);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, n.impl);
            if (n.width != 0u) {
                word_put(&spec, &w, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH, n.width);
            }
        }
        spec.nwords = w;
        const size_t before = frontier;
        frontier = lay_spec(band, cap, frontier, &spec, (const uint8_t *)n.name,
                            (n.name != nullptr) ? std::strlen(n.name) : 0u);
        if (frontier == 0u) {
            return 0;
        }
        if ((size_t)n.id < offs.size()) {
            offs[(size_t)n.id] = before;
        }
    }

    /* the main(7) item ring: main <-> pymergetic(1), the root's
     * second child (head stays 1, the ring closes 1 <-> 7) */
    if (pymergetic::rxf::intrinsic::core::word_set(
            band + offs[7], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 1u)
            != 0
        || pymergetic::rxf::intrinsic::core::word_set(
               band + offs[7], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 1u)
               != 0
        || pymergetic::rxf::intrinsic::core::word_set(
               band + offs[1], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 7u)
               != 0
        || pymergetic::rxf::intrinsic::core::word_set(
               band + offs[1], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 7u)
               != 0) {
        return 0;
    }

    /* the u16/u32 item ring */
    if (pymergetic::rxf::intrinsic::core::word_set(
            band + offs[21], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 22u)
            != 0
        || pymergetic::rxf::intrinsic::core::word_set(
               band + offs[21], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 22u)
               != 0
        || pymergetic::rxf::intrinsic::core::word_set(
               band + offs[22], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 21u)
               != 0
        || pymergetic::rxf::intrinsic::core::word_set(
               band + offs[22], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 21u)
               != 0) {
        return 0;
    }

    /* the op cluster: intrinsic(8) -> op(9) under rxf(2) */
    if (pymergetic::rxf::intrinsic::core::word_set(
            band + offs[2], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 8u)
            != 0
        || pymergetic::rxf::intrinsic::core::word_set(
               band + offs[2], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 2u)
               != 0) {
        return 0;
    }
    {
        struct mod_spec {
            uint64_t id;
            const char *name;
            uint64_t parent;
            uint64_t head;
            uint64_t count;
        };
        const mod_spec MODS[2] = {
            {8u, "intrinsic", 2u, 9u, 1u},
            {9u, "op", 8u, 0u, 0u},
        };
        size_t op_node_off = 0;
        for (const mod_spec &m : MODS) {
            make_t spec;
            std::memset(&spec, 0, sizeof(spec));
            size_t w = 0;
            word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, m.id);
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, m.id);
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, m.id);
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, m.parent);
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, m.head);
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, m.count);
            spec.nwords = w;
            if (m.id == 9u) {
                op_node_off = frontier;
            }
            offs[(size_t)m.id] = frontier;
            frontier = lay_spec(band, cap, frontier, &spec, (const uint8_t *)m.name,
                                std::strlen(m.name));
            if (frontier == 0u) {
                return 0;
            }
        }
        /* splice intrinsic into rxf's item ring (rxf held types) */
        if (pymergetic::rxf::intrinsic::core::word_set(
                band + offs[3], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 8u)
                != 0
            || pymergetic::rxf::intrinsic::core::word_set(
                   band + offs[8], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 3u)
                   != 0
            || pymergetic::rxf::intrinsic::core::word_set(
                   band + offs[8], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 3u)
                   != 0
            || pymergetic::rxf::intrinsic::core::word_set(
                   band + offs[3], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 8u)
                   != 0) {
            return 0;
        }

        /* the sixteen doors: a Face + Impl + Binary each */
        std::vector<size_t> face_offs(16, 0);
        std::vector<uint64_t> face_ids(16, 0);
        for (unsigned s = 0; s < 16u; ++s) {
            pymergetic::rxf::intrinsic::compiler::function_t fn;
            if (pymergetic::rxf::intrinsic::compiler::parse(
                    (const uint8_t *)DOORS[s].text, std::strlen(DOORS[s].text), fn)
                != 0) {
                return 0;
            }
            pymergetic::rxf::intrinsic::compiler::emitted_t em;
            if (pymergetic_rxf_intrinsic_compiler_emit(PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64, &fn, nullptr, nullptr, 0, nullptr,
                                                        0, &em)
                != 0) {
                return 0;
            }
            uint64_t face_id = 0;
            uint64_t impl_id = 0;
            uint64_t bin_id = 0;
            if (pymergetic::rxf::intrinsic::index::mint(band, cap, face_id) != 0
                || pymergetic::rxf::intrinsic::index::mint(band, cap, impl_id) != 0
                || pymergetic::rxf::intrinsic::index::mint(band, cap, bin_id) != 0) {
                return 0;
            }
            /* the Face under op(9) */
            {
                make_t spec;
                std::memset(&spec, 0, sizeof(spec));
                size_t w = 0;
                word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, face_id);
                word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, face_id);
                word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, face_id);
                word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, 9u);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD,
                         impl_id);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT,
                         1u);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                         impl_id);
                spec.nwords = w;
                face_offs[s] = frontier;
                face_ids[s] = face_id;
                frontier = lay_spec(band, cap, frontier, &spec, (const uint8_t *)DOORS[s].name,
                                    std::strlen(DOORS[s].name));
                if (frontier == 0u) {
                    return 0;
                }
            }
            /* the Impl: the binary pair after the words */
            {
                make_t spec;
                std::memset(&spec, 0, sizeof(spec));
                size_t w = 0;
                word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, impl_id);
                word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, face_id);
                word_put(&spec, &w, 3u, 0x40u, 0u);
                word_put(&spec, &w, 3u, 0x80u, 0u);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV,
                         impl_id);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT,
                         impl_id);
                word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND,
                         face_id);
                word_put(&spec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, 1u);
                spec.nwords = w;
                uint8_t pairs[16];
                pymergetic::rxf::intrinsic::core::word_write(pairs, 8u, 40u);
                pymergetic::rxf::intrinsic::core::word_write(pairs + 8u, 8u, bin_id);
                spec.pairs = pairs;
                spec.pairs_bytes = 16u;
                frontier = lay_spec(band, cap, frontier, &spec, nullptr, 0);
                if (frontier == 0u) {
                    return 0;
                }
            }
            /* the Binary: arch/entry/use/edition + the payload */
            {
                make_t spec;
                std::memset(&spec, 0, sizeof(spec));
                size_t w = 0;
                word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, bin_id);
                word_put(&spec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ARCH, 40u);
                word_put(&spec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY, 0u);
                word_put(&spec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, 0u);
                word_put(&spec, &w, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_EDITION_BIND, impl_id);
                spec.nwords = w;
                spec.len.payload = em.code;
                spec.len.payload_bytes = em.code_len;
                spec.len.payload_long = 1u;
                frontier = lay_spec(band, cap, frontier, &spec, nullptr, 0);
                if (frontier == 0u) {
                    return 0;
                }
            }
        }
        /* op's bag words + the door item ring (closed) */
        for (unsigned s = 0; s < 16u; ++s) {
            const uint64_t prev = (s == 0u) ? face_ids[15u] : face_ids[s - 1u];
            const uint64_t next = (s == 15u) ? face_ids[0u] : face_ids[s + 1u];
            if (pymergetic::rxf::intrinsic::core::word_set(
                    band + face_offs[s], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, prev)
                    != 0
                || pymergetic::rxf::intrinsic::core::word_set(
                       band + face_offs[s], 3u,
                       PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, next)
                       != 0) {
                return 0;
            }
        }
        if (pymergetic::rxf::intrinsic::core::word_set(
                band + op_node_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, face_ids[0])
                != 0
            || pymergetic::rxf::intrinsic::core::word_set(
                   band + op_node_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 16u)
                   != 0) {
            return 0;
        }
    }

    /* freeze: world words + the pairs */
    if (pymergetic::rxf::intrinsic::bootstrap::setup(band, cap, frontier, 0x40000000u) != 0) {
        return 0;
    }
    if (pymergetic::rxf::intrinsic::band::save(band, cap, frontier) != 0) {
        return 0;
    }
    return frontier;
}

} /* namespace rxf_genesis */
