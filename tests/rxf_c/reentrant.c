/* Round N1 — the reentrancy proof on the C seat: the floor's two
 * doors lose their statics (flow.lower's parse/build state,
 * compress.deflate's hash chain and tokens) and two calls in one
 * process, in PARALLEL PTHREADS, must answer the serial answers.
 *
 * The proof links the whole floor unit set (the same set
 * test_rxf_lower_c.py builds), spawns two threads over DIFFERENT
 * texts/bands, and asserts:
 *
 *  - two LOWERINGS in parallel: each band byte-identical to its
 *    serial answer (the deterministic lay law holds per band —
 *    the ids mint from each band's own world, the objects lay in
 *    source order, no cross-thread state)
 *  - two DEFLATES in parallel through two caller-provided
 *    contexts: the streams byte-identical to the serial answers
 *    and both round-trip through inflate
 *
 * pthreads (POSIX), not C11 threads: the seats' strict flags are
 * -std=c11 -Wpedantic, and thrd_create would need -std=c11 with
 * glibc 2.28+ anyway — pthreads is the honest set the suite's
 * runners already link everywhere (-lpthread is POSIX, not a
 * second language).
 */

#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/bootstrap/setup.h"
#include "pymergetic/rxf/intrinsic/compress/deflate.h"
#include "pymergetic/rxf/intrinsic/compress/inflate.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/flow/lower.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/types/object.h"

#include <inttypes.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

static void check(int ok, const char *what) {
    if (!ok) {
        printf("FAIL: %s\n", what);
        ++failures;
    }
}

static void check_refuse(
    int rc, const pymergetic_rxf_intrinsic_flow_lowered_t *made, const char *what
) {
    if (rc != 0) {
        printf("FAIL: %s: the door answers -1\n", what);
        ++failures;
    } else if (made->refuse != 0u) {
        printf("FAIL: %s: refuse word %" PRIu64 "\n", what, made->refuse);
        ++failures;
    }
}

/* the two lowerings' texts: the tour subset shapes, different
 * names and fields (a shared band shape both resolve in) */
static const char TEXT_A[] =
    "\"\"\"The parallel module A.\"\"\"\n"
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
    "    self.dst = tmp\n";
static const char TEXT_B[] =
    "\"\"\"The parallel module B — a different shape.\"\"\"\n"
    "\n"
    "from pymergetic.rxf.types.uint import u32\n"
    "\n"
    "u32 LIMIT = 42\n"
    "\n"
    "struct Frame:\n"
    "    \"\"\"One frame.\"\"\"\n"
    "    u32 tag\n"
    "\n"
    "def u32 tag_of(Frame f) recursion none:\n"
    "    \"\"\"The frame's tag.\"\"\"\n"
    "    return f.tag\n";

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

/* the band both lowerings need: root + the uint subtree (u16/u32
 * Faces with width-carrying Impls) + the module — the same tree
 * tests/rxf_c/lower.c lays, trimmed to this proof's needs.
 * Answers 0 on success. */
static int build_band(uint8_t *band, size_t cap, size_t *out_frontier, size_t *out_module_off) {
    size_t frontier = 0u;
    (void)out_module_off;

    /* the root: the wide index + the world words */
    {
        pymergetic_rxf_intrinsic_core_make_t spec;
        memset(&spec, 0, sizeof(spec));
        spec.len.payload_long = 1;
        spec.len.payload_bytes = 1024u * 8u;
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
        static uint8_t buf[32 * 1024]; /* the builder's own scratch: one build at a time */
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

    /* the tree nodes as a table: id, name, parent, kind (0
     * module, 1 face), the bound impl */
    typedef struct {
        uint64_t id;
        const char *name;
        uint64_t parent;
        int kind; /* 0 module, 1 face, 2 impl, 3 the lowering's module */
        uint64_t impl;
        uint64_t width;
        uint64_t head;
        uint64_t count;
    } node_spec_t;
    static const node_spec_t nodes[] = {
        {1u, "pymergetic", 0u, 0, 0u, 0u, 2u, 2u},
        {2u, "rxf", 1u, 0, 0u, 0u, 3u, 2u},
        {3u, "types", 2u, 0, 0u, 0u, 19u, 1u},
        {19u, "uint", 3u, 0, 0u, 0u, 21u, 2u},
        {21u, "u16", 19u, 1, 5u, 2u, 0u, 0u},
        {22u, "u32", 19u, 1, 6u, 4u, 0u, 0u},
        {5u, 0, 19u, 2, 21u, 2u, 0u, 0u},
        {6u, 0, 19u, 2, 22u, 4u, 0u, 0u},
        /* THE OP CLUSTER (the alias law — the def's stream slots
         * resolve to these door Faces): intrinsic -> op -> the
         * doors the subset's stream uses; a door Face + its Impl
         * (the current word names it — the alias pair's target).
         * No Binary needed: the lowering only resolves. */
        {8u, "intrinsic", 2u, 0, 0u, 0u, 9u, 1u},
        {9u, "op", 8u, 0, 0u, 0u, 10u, 3u},
        {10u, "word_gt", 9u, 1, 11u, 0u, 0u, 0u},
        {11u, 0, 9u, 2, 10u, 0u, 0u, 0u},
        {12u, "field_get", 9u, 1, 13u, 0u, 0u, 0u},
        {13u, 0, 9u, 2, 12u, 0u, 0u, 0u},
        {14u, "field_set", 9u, 1, 15u, 0u, 0u, 0u},
        {15u, 0, 9u, 2, 14u, 0u, 0u, 0u},
        /* the lowering's module (kind 3): a child of the root
         * with its own bag — the door's c3 check reads the words */
        {7u, "parallel", 0u, 3, 0u, 0u, 0u, 0u},
    };
    static uint8_t buf[8192];
    size_t offs[32] = {0u}; /* the offsets by id (the tree's ids < 32) */
    for (size_t i = 0u; i < sizeof(nodes) / sizeof(nodes[0]); ++i) {
        const node_spec_t *nd = &nodes[i];
        pymergetic_rxf_intrinsic_core_make_t spec;
        memset(&spec, 0, sizeof(spec));
        unsigned w = 0u;
        word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, nd->id);
        /* the tree words every node carries: find walks the
         * parent links, the ring words name the bag membership */
        word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, nd->id);
        word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, nd->id);
        word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, nd->parent);
        if (nd->kind == 0u) { /* a tree module: its bag */
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, nd->head);
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, nd->count);
        }
        if (nd->kind == 1u) { /* a Face: the edition ring */
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, nd->impl);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, nd->impl);
        }
        if (nd->kind == 2u) { /* an Impl: the width + the ring */
            word_put(&spec, &w, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH, nd->width);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, nd->id);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, nd->id);
            word_put(&spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, nd->parent);
        }
        if (nd->kind == 3u) { /* the module: its own bag (empty) + the
                               * ring membership the door reads */
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 0u);
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 0u);
        }
        spec.nwords = w;
        if (nd->name != 0) {
            spec.len.name_len_is_set = 1u;
            spec.len.name = (const uint8_t *)nd->name;
            spec.len.name_bytes = strlen(nd->name);
        }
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
        if ((size_t)nd->id < 32u) {
            offs[nd->id] = off;
        }
    }
    /* the sibling rings (the bag law): every parent's children
     * close prev/next on each other, in table order. The module
     * (id 7) rides NO ring — the door looks it up by id through
     * the index pairs (the same shape tests/rxf_c/lower.c lays:
     * a parent link, no bag membership). */
    for (size_t i = 0u; i < sizeof(nodes) / sizeof(nodes[0]); ++i) {
        const node_spec_t *nd = &nodes[i];
        if (nd->id == 7u) {
            continue; /* the lowering's module: never ringed */
        }
        /* the children of this node, in table order */
        uint64_t siblings[8];
        unsigned nsib = 0u;
        for (size_t j = 0u; j < sizeof(nodes) / sizeof(nodes[0]) && nsib < 8u; ++j) {
            if (nodes[j].parent == nd->id && nodes[j].id != 7u) {
                siblings[nsib] = nodes[j].id;
                ++nsib;
            }
        }
        for (unsigned j = 0u; j < nsib; ++j) {
            uint64_t prev = (j == 0u) ? siblings[nsib - 1u] : siblings[j - 1u];
            uint64_t next = (j + 1u == nsib) ? siblings[0u] : siblings[j + 1u];
            size_t off = offs[siblings[j]];
            if (off == 0u) {
                continue; /* not laid (should not happen) */
            }
            if (pymergetic_rxf_intrinsic_core_word_set(
                    band + off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, prev
                )
                != 0
                || pymergetic_rxf_intrinsic_core_word_set(
                       band + off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, next
                   )
                    != 0) {
                return -1;
            }
        }
    }
    if (out_module_off != 0) {
        *out_module_off = offs[7];
    }
    *out_frontier = frontier;
    return 0;
}

/* one lowering's answer: the band and the door's word */
typedef struct {
    uint8_t band[65536];
    size_t band_len;
    size_t frontier;
    uint64_t module_id;
    const char *text;
    pymergetic_rxf_intrinsic_flow_lowered_t made;
    int rc;
} lower_job_t;

/* the band the job lowers onto: build, setup, ring the module
 * under the root; answers 0 on success */
static int job_band(lower_job_t *job) {
    memset(job->band, 0, sizeof(job->band));
    job->band_len = sizeof(job->band);
    job->frontier = 0u;
    size_t module_off = 0u;
    if (build_band(job->band, job->band_len, &job->frontier, &module_off) != 0) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_bootstrap_setup(
            job->band, job->band_len, job->frontier, 0x40000000u
        )
        != 0) {
        return -1;
    }
    /* the module node (id 7): find its offset through the ring */
    job->module_id = 7u;
    module_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(job->band, job->band_len, 7u, &module_off) != 0) {
        return -1;
    }
    return 0;
}

/* the thread body: lower the job's text */
static void *lower_thread(void *arg) {
    lower_job_t *job = (lower_job_t *)arg;
    job->rc = pymergetic_rxf_intrinsic_flow_lower(
        job->band, job->band_len, &job->frontier, job->module_id,
        (const uint8_t *)job->text, strlen(job->text), &job->made
    );
    return 0;
}

/* the deflates' payloads: two different match-rich ranges */
static uint8_t payload_a[8192];
static uint8_t payload_b[8192];

typedef struct {
    const uint8_t *src;
    size_t src_len;
    uint8_t *dst;
    size_t dst_len;
    /* the caller's working room (round N1): one context per job */
    unsigned char *ctx;
    size_t ctx_len;
    int rc;
} deflate_job_t;

static void *deflate_thread(void *arg) {
    deflate_job_t *job = (deflate_job_t *)arg;
    size_t out_len = 0u;
    job->rc = pymergetic_rxf_intrinsic_compress_deflate(
        job->ctx, job->src, job->src_len, job->dst, job->dst_len, &out_len
    );
    job->dst_len = (job->rc == 0) ? out_len : 0u;
    return 0;
}

int main(void) {
    /* ---- fill the deflate payloads: two different shapes ---- */
    for (size_t i = 0u; i < sizeof(payload_a); ++i) {
        payload_a[i] = (uint8_t)("the band is the law, the band is the answer; "[i % 45u]);
    }
    for (size_t i = 0u; i < sizeof(payload_b); ++i) {
        payload_b[i] = (uint8_t)((i % 11u) + (i % 3u));
    }

    /* ---- PART 1: two lowerings in parallel ---- */
    lower_job_t job_a;
    lower_job_t job_b;
    job_a.text = TEXT_A;
    job_b.text = TEXT_B;
    check(job_band(&job_a) == 0, "A: the band builds");
    check(job_band(&job_b) == 0, "B: the band builds");

    /* the serial answers first (the same shape, one thread) */
    lower_job_t serial_a;
    lower_job_t serial_b;
    serial_a.text = TEXT_A;
    serial_b.text = TEXT_B;
    check(job_band(&serial_a) == 0, "A: the serial band builds");
    check(job_band(&serial_b) == 0, "B: the serial band builds");
    serial_a.rc = pymergetic_rxf_intrinsic_flow_lower(
        serial_a.band, serial_a.band_len, &serial_a.frontier, serial_a.module_id,
        (const uint8_t *)serial_a.text, strlen(serial_a.text), &serial_a.made
    );
    serial_b.rc = pymergetic_rxf_intrinsic_flow_lower(
        serial_b.band, serial_b.band_len, &serial_b.frontier, serial_b.module_id,
        (const uint8_t *)serial_b.text, strlen(serial_b.text), &serial_b.made
    );
    check_refuse(serial_a.rc, &serial_a.made, "A: the serial lowering holds");
    check_refuse(serial_b.rc, &serial_b.made, "B: the serial lowering holds");

    /* the parallel pair */
    pthread_t ta;
    pthread_t tb;
    check(pthread_create(&ta, 0, lower_thread, &job_a) == 0, "A: the thread spawns");
    check(pthread_create(&tb, 0, lower_thread, &job_b) == 0, "B: the thread spawns");
    check(pthread_join(ta, 0) == 0, "A: the thread joins");
    check(pthread_join(tb, 0) == 0, "B: the thread joins");

    check_refuse(job_a.rc, &job_a.made, "A: the parallel lowering holds");
    check_refuse(job_b.rc, &job_b.made, "B: the parallel lowering holds");
    check(job_a.made.nobjects == serial_a.made.nobjects, "A: the object count matches serial");
    check(job_b.made.nobjects == serial_b.made.nobjects, "B: the object count matches serial");
    /* the bands byte-identical: the lay law holds per band */
    check(memcmp(job_a.band, serial_a.band, sizeof(job_a.band)) == 0,
          "A: the parallel band is byte-identical");
    check(memcmp(job_b.band, serial_b.band, sizeof(job_b.band)) == 0,
          "B: the parallel band is byte-identical");

    /* ---- PART 2: two deflates in parallel ---- */
    size_t room = pymergetic_rxf_intrinsic_compress_deflate_room();
    unsigned char *ctx_a = (unsigned char *)malloc(room);
    unsigned char *ctx_b = (unsigned char *)malloc(room);
    check(ctx_a != 0 && ctx_b != 0, "deflate: the contexts map");
    size_t cap_a = sizeof(payload_a) + sizeof(payload_a) / 65535u * 5u + 64u;
    size_t cap_b = sizeof(payload_b) + sizeof(payload_b) / 65535u * 5u + 64u;
    uint8_t *out_serial_a = (uint8_t *)malloc(cap_a);
    uint8_t *out_serial_b = (uint8_t *)malloc(cap_b);
    uint8_t *out_parallel_a = (uint8_t *)malloc(cap_a);
    uint8_t *out_parallel_b = (uint8_t *)malloc(cap_b);
    check(out_serial_a != 0 && out_serial_b != 0, "deflate: the serial rooms map");
    check(out_parallel_a != 0 && out_parallel_b != 0, "deflate: the parallel rooms map");

    /* the serial answers (one context reused serially) */
    size_t serial_a_len = 0u;
    size_t serial_b_len = 0u;
    check(pymergetic_rxf_intrinsic_compress_deflate(
              ctx_a, payload_a, sizeof(payload_a), out_serial_a, cap_a, &serial_a_len
          )
              == 0,
          "deflate: A serial holds");
    check(pymergetic_rxf_intrinsic_compress_deflate(
              ctx_a, payload_b, sizeof(payload_b), out_serial_b, cap_b, &serial_b_len
          )
              == 0,
          "deflate: B serial holds");

    /* the parallel pair: two contexts, two threads */
    deflate_job_t dj_a;
    deflate_job_t dj_b;
    dj_a.src = payload_a;
    dj_a.src_len = sizeof(payload_a);
    dj_a.dst = out_parallel_a;
    dj_a.dst_len = cap_a;
    dj_a.ctx = ctx_a;
    dj_a.ctx_len = room;
    dj_a.rc = 1;
    dj_b.src = payload_b;
    dj_b.src_len = sizeof(payload_b);
    dj_b.dst = out_parallel_b;
    dj_b.dst_len = cap_b;
    dj_b.ctx = ctx_b;
    dj_b.ctx_len = room;
    dj_b.rc = 1;
    check(pthread_create(&ta, 0, deflate_thread, &dj_a) == 0, "deflate: A's thread spawns");
    check(pthread_create(&tb, 0, deflate_thread, &dj_b) == 0, "deflate: B's thread spawns");
    check(pthread_join(ta, 0) == 0, "deflate: A's thread joins");
    check(pthread_join(tb, 0) == 0, "deflate: B's thread joins");

    check(dj_a.rc == 0, "deflate: A parallel holds");
    check(dj_b.rc == 0, "deflate: B parallel holds");
    check(dj_a.dst_len == serial_a_len, "deflate: A's length matches serial");
    check(dj_b.dst_len == serial_b_len, "deflate: B's length matches serial");
    check(dj_a.dst_len == serial_a_len
              && memcmp(out_parallel_a, out_serial_a, serial_a_len) == 0,
          "deflate: A's stream is byte-identical to serial");
    check(dj_b.dst_len == serial_b_len
              && memcmp(out_parallel_b, out_serial_b, serial_b_len) == 0,
          "deflate: B's stream is byte-identical to serial");

    /* the round trip through the floor's own inflate */
    {
        uint8_t back_a[sizeof(payload_a)];
        size_t back_a_len = sizeof(back_a);
        check(pymergetic_rxf_intrinsic_compress_inflate(
                  out_parallel_a, dj_a.dst_len, back_a, &back_a_len
              )
                  == 0,
              "inflate: A's parallel stream opens");
        check(back_a_len == sizeof(payload_a) && memcmp(back_a, payload_a, back_a_len) == 0,
              "inflate: A answers the original");
        uint8_t back_b[sizeof(payload_b)];
        size_t back_b_len = sizeof(back_b);
        check(pymergetic_rxf_intrinsic_compress_inflate(
                  out_parallel_b, dj_b.dst_len, back_b, &back_b_len
              )
                  == 0,
              "inflate: B's parallel stream opens");
        check(back_b_len == sizeof(payload_b) && memcmp(back_b, payload_b, back_b_len) == 0,
              "inflate: B answers the original");
    }

    free(ctx_a);
    free(ctx_b);
    free(out_serial_a);
    free(out_serial_b);
    free(out_parallel_a);
    free(out_parallel_b);

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("reentrant: all samples pass\n");
    return 0;
}
