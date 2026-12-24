/* THE EXECUTABLE PAGE CACHE ON THE C SEAT (round P2B).
 *
 * The laws this unit pins (docs/specs/architecture/flow.md — the
 * pool and page laws; run.c's header comment — the premise):
 *
 * 1. THE PAGE LAW: an op-call-heavy run hits the cache — the
 *    first call on a Binary mmaps its page, every later call on
 *    the SAME Binary answers with ZERO further mmap (the wrap
 *    counter below sees the whole run: one page per DISTINCT
 *    door binary, not one per op call — the pre-P2B shape paid
 *    two syscalls per op).
 * 2. THE NO-LEAK LAW: the run's end munmaps every cached page —
 *    the counters balance exactly (the run's single release
 *    walk; nothing outlives the run).
 * 3. THE PIN LAW: code.use.count +1 before the jump, -1 after,
 *    every call — a cached page is not a held pin (the Binary's
 *    use.count rests at 0 between runs).
 * 4. THE ANSWER LAW: the cached run answers byte-identically
 *    (pow256 answers the same through the cache, run after run).
 *
 * Built and run by tests/test_rxf_op_page_cache_c.py in C11 and
 * C++20 with -Wl,--wrap=mmap -Wl,--wrap=munmap (the counters
 * live in this unit; the linker binds the floor's calls here).
 */

#include "pymergetic/rxf/intrinsic/band/save.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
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
#include <sys/types.h>

/* the wrap counters (the linker binds the floor's mmap/munmap to
 * these; the real calls go through the REAL symbols). extern
 * "C" keeps the wrapper names plain on the C++ seat too — the
 * linker's --wrap law speaks C symbols. */
#ifdef __cplusplus
extern "C" {
#endif

static unsigned long wrap_mmap_calls;
static unsigned long wrap_munmap_calls;
static int wrap_on;

void *__real_mmap(void *addr, size_t len, int prot, int flags, int fd, off_t off);
int __real_munmap(void *addr, size_t len);

void *__wrap_mmap(void *addr, size_t len, int prot, int flags, int fd, off_t off) {
    if (wrap_on != 0) {
        ++wrap_mmap_calls;
    }
    return __real_mmap(addr, len, prot, flags, fd, off);
}

int __wrap_munmap(void *addr, size_t len) {
    if (wrap_on != 0) {
        ++wrap_munmap_calls;
    }
    return __real_munmap(addr, len);
}

#ifdef __cplusplus
} /* extern "C" */
#endif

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

/* the pow256 fold: the same piecework shape the perf record
 * drives — a while loop whose every iteration rides three
 * operator doors (word.gt, word.mul, word.sub) through their
 * binaries */
static const char POW256[] =
    "from pymergetic.rxf.types.uint import u32\n"
    "\n"
    "def pow256(u32 i) recursion none:\n"
    "    u32 p = 1\n"
    "    while i > 0:\n"
    "        p = p * 256\n"
    "        i = i - 1\n"
    "    return p\n";

/* the band: root + the types tree + the op cluster with the three
 * door binaries the fold calls — the same wiring tests/rxf_c/
 * lower.c lays (trimmed to the doors this proof runs). Answers
 * the frontier and the module id the fold lowers into. */
static int build_band(uint8_t *band, size_t cap, size_t *out_frontier, uint64_t *out_module_id) {
    size_t frontier = 0u;

    /* the root: a wide table (the fold's family mints ~40 ids) */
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
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT, 23u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, 0u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE, 0x216A6230667872ull);
        spec.nwords = w;
        static uint8_t buf[8192];
        size_t obj_len = 0u;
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

    /* the tree nodes: pymergetic.rxf.types.uint (u32 22/Impl 6)
     * and the module the fold lowers into (7) */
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
        {22u, "u32", 19u, 1, 6u},
        {6u, 0, 19u, 2, 22u},
        {7u, "fold", 0u, 0, 0u},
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
                head = 22u;
                count = 1u;
            }
            word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, head);
            word_put(&lspec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, count);
        } else if (n->kind == 1) {
            word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, n->impl);
            word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u);
            word_put(
                &lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, n->impl
            );
        } else {
            word_put(&lspec, &w, 3u, 0x40u, 0u);
            word_put(&lspec, &w, 3u, 0x80u, 0u);
            word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, n->id);
            word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, n->id);
            word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, n->impl);
            word_put(&lspec, &w, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH, 4u);
        }
        lspec.nwords = w;
        const uint8_t *nm = (const uint8_t *)n->name;
        size_t name_len = (n->name != 0) ? strlen(n->name) : 0u;
        offs[n->id] = frontier;
        frontier = lay_spec(band, cap, frontier, &lspec, (name_len != 0u) ? nm : 0, name_len);
        if (frontier == 0u) {
            return -1;
        }
    }

    /* THE OP CLUSTER: rxf's bag gains intrinsic(8) -> op(9); the
     * three doors the fold calls (word_gt, word_mul, word_sub)
     * with their emitted x86_64 binaries */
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
        /* the door unit texts — all sixteen, lower.c's own table
         * (the fold's alias pairs resolve exactly the doors its
         * stream uses; the cluster lays the whole family) */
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
        static uint64_t face_ids[16];
        static size_t face_offs[16]; /* recorded at lay time — the save
         * has not named the minted family yet */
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
            face_ids[s] = face_id;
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
                word_put(&lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u);
                word_put(
                    &lspec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT,
                    impl_id
                );
                lspec.nwords = w;
                const uint8_t *nm = (const uint8_t *)doors[s].name;
                face_offs[s] = frontier;
                frontier = lay_spec(band, cap, frontier, &lspec, nm, strlen(doors[s].name));
                if (frontier == 0u) {
                    return -1;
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
        /* the door item ring (closed over the sixteen) + op's bag */
        for (unsigned s = 0u; s < 16u; ++s) {
            uint64_t prev = (s == 0u) ? face_ids[15u] : face_ids[s - 1u];
            uint64_t next = (s == 15u) ? face_ids[0u] : face_ids[s + 1u];
            if (pymergetic_rxf_intrinsic_core_word_set(
                    band + face_offs[s], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, prev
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
        if (pymergetic_rxf_intrinsic_core_word_set(
                band + op_node_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, face_ids[0]
            )
            != 0
            || pymergetic_rxf_intrinsic_core_word_set(
                   band + op_node_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 16u
               )
                != 0) {
            return -1;
        }
    }

    *out_frontier = frontier;
    *out_module_id = 7u;
    return 0;
}

/* write the param frame's payload word (the argv bind by hand) */
static int bind_param(
    uint8_t *band, size_t cap, uint64_t impl_id, const char *name, uint64_t value
) {
    size_t impl_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, cap, impl_id, &impl_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(band + impl_off, &lay) != 0) {
        return -1;
    }
    uint64_t cur = 0u;
    uint64_t count = 0u;
    size_t place = 0u;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &lay, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &place
        )
        == 0) {
        cur = pymergetic_rxf_intrinsic_core_word_read(band + impl_off + place, 8u);
    }
    if (pymergetic_rxf_intrinsic_core_word_place(
            &lay, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &place
        )
        == 0) {
        count = pymergetic_rxf_intrinsic_core_word_read(band + impl_off + place, 8u);
    }
    for (uint64_t i = 0u; i < count && cur != 0u; ++i) {
        size_t foff = 0u;
        if (pymergetic_rxf_intrinsic_index_lookup(band, cap, cur, &foff) != 0) {
            return -1;
        }
        pymergetic_rxf_intrinsic_core_layout_t flay;
        if (pymergetic_rxf_intrinsic_core_layout_read(band + foff, &flay) != 0) {
            return -1;
        }
        uint8_t nbuf[16];
        int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
            band + foff, pymergetic_rxf_intrinsic_core_bytes_name, nbuf, sizeof(nbuf)
        );
        if (got > 0 && (size_t)got == strlen(name) && memcmp(nbuf, name, (size_t)got) == 0) {
            pymergetic_rxf_intrinsic_core_word_write(band + foff + flay.payload_off, 8u, value);
            return 0;
        }
        uint64_t nx = 0u;
        if (pymergetic_rxf_intrinsic_core_word_get(
                band + foff, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &nx
            )
            != 0) {
            return -1;
        }
        cur = nx;
    }
    return -1;
}

int main(void) {
    static uint8_t band[65536];
    memset(band, 0, sizeof(band));
    size_t frontier = 0u;
    uint64_t module_id = 0u;
    check(build_band(band, sizeof(band), &frontier, &module_id) == 0, "the band lays");
    check(
        pymergetic_rxf_intrinsic_band_save(band, sizeof(band), frontier) == 0,
        "the save names the doors"
    );

    /* THE LOWERING: pow256 lays onto the band through the floor door */
    pymergetic_rxf_intrinsic_flow_lowered_t made;
    memset(&made, 0, sizeof(made));
    int rc = pymergetic_rxf_intrinsic_flow_lower(
        band, sizeof(band), &frontier, module_id, (const uint8_t *)POW256, sizeof(POW256) - 1u,
        &made
    );
    check(rc == 0, "the fold lowers");
    check_eq_u64(made.refuse, 0u, "lower: refuse 0");
    if (rc != 0 || made.refuse != 0u) {
        printf("%d failures\n", failures);
        return 1;
    }
    check(
        pymergetic_rxf_intrinsic_band_save(band, sizeof(band), made.frontier) == 0,
        "the save names the fold"
    );

    /* THE ANSWER PIN, through the wrap counters: pow256(5) rides
     * the three door binaries per iteration — an op-call-heavy
     * run. The cache pays from the first repeat on. */
    pymergetic_rxf_intrinsic_flow_ran_t ran;
    memset(&ran, 0, sizeof(ran));
    check(bind_param(band, sizeof(band), made.first_fn_impl_id, "i", 5u) == 0, "the param binds");
    wrap_on = 1;
    wrap_mmap_calls = 0u;
    wrap_munmap_calls = 0u;
    check(
        pymergetic_rxf_intrinsic_flow_run_of(
            band, sizeof(band), made.first_fn_impl_id, 0, 0, 100000u, 40u, &ran
        )
            == 0,
        "the fold runs through the cache"
    );
    wrap_on = 0;
    check(ran.ended != 0, "the fold returns");
    check_eq_u64(ran.last_word, 256ull * 256u * 256u * 256u * 256u, "pow256(5) answers 256^5");

    /* THE PAGE LAW: one mmap per DISTINCT door binary (three:
     * word_gt, word_mul, word_sub) — the wrap sees the whole
     * run; the pre-P2B shape paid one PER OP CALL (15+ for five
     * iterations). The bound keeps a margin for a changed fold
     * while still refusing the per-op shape. */
    check(wrap_mmap_calls > 0u, "the run mmaps its door pages");
    check(wrap_mmap_calls <= 4u, "the page cache: one page per door binary");
    /* THE NO-LEAK LAW: every page died with the run */
    check(wrap_munmap_calls == wrap_mmap_calls, "the run's end releases every page");

    /* THE SECOND RUN: the same band, the same answers, the same
     * law (a fresh run context caches fresh pages; the answers
     * repeat byte-identically) */
    check(bind_param(band, sizeof(band), made.first_fn_impl_id, "i", 3u) == 0, "the param rebinds");
    wrap_on = 1;
    wrap_mmap_calls = 0u;
    wrap_munmap_calls = 0u;
    check(
        pymergetic_rxf_intrinsic_flow_run_of(
            band, sizeof(band), made.first_fn_impl_id, 0, 0, 100000u, 40u, &ran
        )
            == 0,
        "the second run finishes"
    );
    wrap_on = 0;
    check_eq_u64(
        ran.last_word, 256ull * 256u * 256u, "pow256(3) answers the same through a fresh cache"
    );
    check(wrap_mmap_calls <= 4u, "the second run rides its own cache");
    check(wrap_munmap_calls == wrap_mmap_calls, "the second run leaks nothing");

    /* THE PIN LAW: the word_mul Binary's use.count rests at 0
     * after the runs (the runner pinned +1 before every jump and
     * unpinned -1 on the way back — the cache never absorbed the
     * pin). The walk: op.word_mul -> Face -> current Impl -> the
     * binary pair -> the Binary -> use.count. */
    {
        size_t mul_off = 0u;
        check(
            pymergetic_rxf_intrinsic_core_find(
                band, sizeof(band), (const uint8_t *)"pymergetic.rxf.intrinsic.op.word_mul",
                sizeof("pymergetic.rxf.intrinsic.op.word_mul") - 1u, &mul_off
            )
                == 0,
            "the word_mul Face resolves through the tree"
        );
        pymergetic_rxf_intrinsic_core_layout_t face;
        check(
            pymergetic_rxf_intrinsic_core_layout_read(band + mul_off, &face) == 0,
            "the Face reads"
        );
        size_t place = 0u;
        check(
            pymergetic_rxf_intrinsic_core_word_place(
                &face, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, &place
            )
                == 0,
            "the current word places"
        );
        uint64_t impl_id = pymergetic_rxf_intrinsic_core_word_read(band + mul_off + place, 8u);
        size_t impl_off = 0u;
        check(
            pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), impl_id, &impl_off) == 0,
            "the Impl resolves"
        );
        pymergetic_rxf_intrinsic_core_layout_t impl;
        check(
            pymergetic_rxf_intrinsic_core_layout_read(band + impl_off, &impl) == 0,
            "the Impl reads"
        );
        check(
            pymergetic_rxf_intrinsic_core_word_place(
                &impl, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT, &place
            )
                == 0,
            "the binary count places"
        );
        uint64_t pairs_at = impl_off + impl.words_start + impl.words_len;
        check(
            pymergetic_rxf_intrinsic_core_word_read(band + pairs_at, 8u) == 40u,
            "the pair names x86_64"
        );
        uint64_t bid = pymergetic_rxf_intrinsic_core_word_read(band + pairs_at + 8u, 8u);
        size_t bin_off = 0u;
        check(
            pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), bid, &bin_off) == 0,
            "the Binary resolves"
        );
        pymergetic_rxf_intrinsic_core_layout_t bin;
        check(
            pymergetic_rxf_intrinsic_core_layout_read(band + bin_off, &bin) == 0,
            "the Binary reads"
        );
        check(
            pymergetic_rxf_intrinsic_core_word_place(
                &bin, 7u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT, &place
            )
                == 0,
            "the use count places"
        );
        uint64_t use = pymergetic_rxf_intrinsic_core_word_read(band + bin_off + place, 8u);
        check_eq_u64(use, 0u, "the pin law: use.count rests at 0 between runs");
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("op page cache: all samples pass\n");
    return 0;
}
