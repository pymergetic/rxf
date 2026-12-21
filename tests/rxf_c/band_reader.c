/* The band reader against the byte diagrams of the docs.
 *
 * Every vector here is a sample of the specs: the root with the
 * index pairs (docs/specs/architecture/object/addressing/
 * id-index.md — Alloc objects), the tree with its bag and item
 * rings (docs/specs/architecture/object/addressing/tree.md), the
 * name resolution pymergetic.rxf → id 2 → offset 224 (docs/specs/
 * architecture/object/addressing/index.md — From a path to the
 * bytes). Built and run by tests/test_rxf_band_reader.py in C11
 * and C++20.
 */

#include "pymergetic/rxf/intrinsic/band/__init__.h"
#include "pymergetic/rxf/intrinsic/band/open.h"
#include "pymergetic/rxf/intrinsic/band/walk.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/find.h"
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

static void check_eq_size(size_t got, size_t want, const char *what) {
    if (got != want) {
        printf("FAIL: %s: got %zu, want %zu\n", what, got, want);
        ++failures;
    }
}

/* ------------------------------------------------------------------ */
/* the band builder: a minimal host writer, the way the docs lay      */
/* objects out — gate, caps, prefix, words, payload, name, trash      */
/* ------------------------------------------------------------------ */

typedef struct {
    uint8_t *buf;
    size_t len;
    size_t cap;
} builder_t;

static void put(builder_t *b, uint8_t v) {
    b->buf[b->len++] = v;
}

static void put_pad8(builder_t *b) {
    while ((b->len & 7u) != 0u) {
        put(b, 0);
    }
}

static void put_word(builder_t *b, uint64_t v) {
    for (unsigned i = 0; i < 8u; ++i) {
        put(b, (uint8_t)(v >> (8 * i)));
    }
}

/* The root of id-index.md, scaled to this test: identity me/prev/
 * next, index size/count/prev/next, border weight, world offset/
 * size/mint/end, magic, and 4 pairs in the payload. The walk of
 * the doc: root 128 bytes is the doc's scale; here the prefix is
 * honest arithmetic — build it and let measure prove it. */
static size_t build_root(builder_t *b, uint64_t mint, const uint64_t *pairs, unsigned npairs) {
    size_t start = b->len;
    /* the header of header.md: [ gate ][ extension ][ caps1..caps3 ][ caps6 ]
     * gate: anchor + caps1 + caps2 + caps3 + ext */
    put(b, 0x01u | 0x04u | 0x08u | 0x10u | 0x80u);
    put(b, 0x04u);  /* ext: bit 2 — caps byte 6 exists */
    put(b, 0x21u);  /* caps1: type.face + body.payload.long (the pairs are the payload) */
    put(b, 0xF7u); /* caps2: identity me/prev/next + index size/count/prev/next */
    put(b, 0x03u);  /* caps3: bag.head + bag.count */
    put(b, 0xFFu); /* caps 6: border weight/reserve + world words + magic */
    put_word(b, 12u); /* type.face: id 12 (border) */
    put_word(b, 16u * (uint64_t)npairs); /* payload.long: the id→offset pairs */
    put_pad8(b);      /* the words start at a multiple of 8 */
    put_word(b, 0u);  /* identity.me: the root is 0 */
    put_word(b, 0u);  /* identity.prev */
    put_word(b, 0u);  /* identity.next */
    put_word(b, npairs); /* index.size */
    put_word(b, npairs); /* index.count */
    put_word(b, 0u);  /* index.prev */
    put_word(b, 0u);  /* index.next */
    put_word(b, 0u);  /* bag.head (filled below) */
    put_word(b, 0u);  /* bag.count (filled below) */
    put_word(b, 255u); /* border.weight */
    put_word(b, 0u);  /* border.reserve */
    put_word(b, 0x40000000ull); /* world.offset */
    put_word(b, 0u);  /* world.size (filled below) */
    put_word(b, mint); /* world.mint */
    put_word(b, 0u);  /* world.density */
    put_word(b, 0u);  /* world.end */
    put_word(b, PYMERGETIC_RXF_INTRINSIC_BAND_MAGIC); /* magic.value */
    for (unsigned i = 0; i < npairs; ++i) {
        put_word(b, pairs[2 * i]);     /* the id */
        put_word(b, pairs[2 * i + 1]); /* the offset */
    }
    return start;
}

/* A named module node: identity me/prev/next/name_len, tree
 * bag+item+link, a name. */
static size_t build_node(builder_t *b, uint64_t me, uint64_t prev, uint64_t next, uint64_t parent,
                          uint64_t head, uint64_t count, uint64_t item_prev, uint64_t item_next,
                          const char *name) {
    size_t start = b->len;
    size_t name_len = strlen(name);
    /* gate: anchor + caps2 + caps3 */
    put(b, 0x01u | 0x08u | 0x10u);
    put(b, 0x0Fu); /* caps2: me + prev + next + name_len */
    put(b, 0x1Fu); /* caps3: bag head/count + item prev/next + link parent */
    put(b, (uint8_t)name_len); /* name_len in the prefix */
    put_pad8(b);
    put_word(b, me);
    put_word(b, prev);
    put_word(b, next);
    put_word(b, head);
    put_word(b, count);
    put_word(b, item_prev);
    put_word(b, item_next);
    put_word(b, parent);
    for (size_t i = 0; i < name_len; ++i) {
        put(b, (uint8_t)name[i]);
    }
    put_pad8(b);
    return start;
}

int main(void) {
    /* ---- build the band of index.md: root, pymergetic, rxf ----
     * Two passes, the way the stage-3 writer will work: pass 1 lays
     * the children to learn their sizes, pass 2 writes the root with
     * the true offsets. The root stands at 0 (id-index.md). */
    builder_t bb;
    static uint8_t buf[4096];
    bb.buf = buf;
    bb.len = 0;
    bb.cap = sizeof(buf);

    /* pass 1: the children alone, to learn their sizes */
    builder_t probe;
    static uint8_t probe_buf[4096];
    probe.buf = probe_buf;
    probe.len = 0;
    probe.cap = sizeof(probe_buf);
    /* the root's item ring holds pymergetic alone (self ring);
     * rxf hangs under pymergetic — tree.md: one ring per bag */
    build_node(&probe, 1u, 0u, 2u, 0u, 2u, 1u, 1u, 1u, "pymergetic");
    size_t node1_size = probe.len;
    build_node(&probe, 2u, 1u, 0u, 1u, 0u, 0u, 2u, 2u, "rxf"); /* its size closes the probe */

    /* pass 2: the root with the true offsets, then the children */
    uint64_t pairs[6] = {
        1u, 0u, /* offset filled below */
        2u, 0u,
        0u, 0u};
    build_root(&bb, 3u, pairs, 2);
    size_t off_pymergetic = bb.len;
    size_t off_rxf = off_pymergetic + node1_size;

    /* the children land behind the root */
    build_node(&bb, 1u, 0u, 2u, 0u, 2u, 1u, 1u, 1u, "pymergetic");
    build_node(&bb, 2u, 1u, 0u, 1u, 0u, 0u, 2u, 2u, "rxf");

    /* fix the root's words now that everything stands: the pairs,
     * the bag words, world.size — each at its derived place */
    {
        pymergetic_rxf_intrinsic_core_layout_t lay;
        pymergetic_rxf_intrinsic_core_layout_read(buf, &lay);
        size_t place;
        /* pair 0 → off_pymergetic, pair 1 → off_rxf */
        pymergetic_rxf_intrinsic_core_word_write(
            pymergetic_rxf_intrinsic_core_ptr_add_mut(buf, lay.payload_off + 8u), 8u,
            (uint64_t)off_pymergetic
        );
        pymergetic_rxf_intrinsic_core_word_write(
            pymergetic_rxf_intrinsic_core_ptr_add_mut(buf, lay.payload_off + 24u), 8u,
            (uint64_t)off_rxf
        );
        /* bag.head = 1 (pymergetic), bag.count = 2 */
        pymergetic_rxf_intrinsic_core_word_place(
            &lay, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &place
        );
        pymergetic_rxf_intrinsic_core_word_write(
            pymergetic_rxf_intrinsic_core_ptr_add_mut(buf, place), 8u, 1u
        );
        pymergetic_rxf_intrinsic_core_word_place(
            &lay, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &place
        );
        pymergetic_rxf_intrinsic_core_word_write(
            pymergetic_rxf_intrinsic_core_ptr_add_mut(buf, place), 8u, 2u
        );
        /* world.size: the band's own length */
        pymergetic_rxf_intrinsic_core_word_place(
            &lay, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, &place
        );
        pymergetic_rxf_intrinsic_core_word_write(
            pymergetic_rxf_intrinsic_core_ptr_add_mut(buf, place), 8u, (uint64_t)bb.len
        );
    }

    /* ---- open ---- */
    pymergetic_rxf_intrinsic_band_opened_t opened;
    check(
        pymergetic_rxf_intrinsic_band_open(buf, bb.len, &opened) == 0,
        "open: the band opens"
    );
    check_eq_u64(opened.world_offset, 0x40000000ull, "open: world.offset");
    check_eq_u64(opened.world_mint, 3u, "open: world.mint");
    check_eq_u64(opened.border_weight, 255u, "open: the root's border weight");

    /* refused: a band whose root has no stamp */
    {
        uint8_t no_magic[64] = {0};
        no_magic[0] = 0x05; /* gate: caps 1 only */
        no_magic[1] = 0x11;
        no_magic[2] = 23;
        pymergetic_rxf_intrinsic_band_opened_t refused;
        check(
            pymergetic_rxf_intrinsic_band_open(no_magic, sizeof(no_magic), &refused) == -1,
            "open: no stamp, refused"
        );
    }

    /* refused: the wrong stamp */
    {
        uint8_t bad[64];
        memcpy(bad, buf, 64);
        pymergetic_rxf_intrinsic_core_layout_t lay;
        pymergetic_rxf_intrinsic_core_layout_read(bad, &lay);
        size_t place;
        pymergetic_rxf_intrinsic_core_word_place(
            &lay, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE, &place
        );
        pymergetic_rxf_intrinsic_core_word_write(
            pymergetic_rxf_intrinsic_core_ptr_add_mut(bad, place), 8u, 0xdeadbeefull
        );
        pymergetic_rxf_intrinsic_band_opened_t refused;
        check(
            pymergetic_rxf_intrinsic_band_open(bad, bb.len, &refused) == -1,
            "open: the wrong stamp is refused"
        );
    }

    /* ---- walk ---- */
    {
        pymergetic_rxf_intrinsic_band_walk_t cursor = {0, bb.len};
        pymergetic_rxf_intrinsic_band_step_t step;
        unsigned n = 0;
        size_t offs[8];
        int rc;
        while ((rc = pymergetic_rxf_intrinsic_band_walk(buf, bb.len, &cursor, &step)) == 1) {
            offs[n++] = step.off;
            if (n >= 8u) {
                break;
            }
        }
        check(rc == 0, "walk: the walk ends at the frontier");
        check_eq_size((size_t)n, 3u, "walk: three objects");
        check_eq_size(offs[0], 0u, "walk: the root first");
        check_eq_size(offs[1], off_pymergetic, "walk: pymergetic second");
        check_eq_size(offs[2], off_rxf, "walk: rxf third");
    }

    /* ---- find ---- */
    {
        size_t off = 0;
        check(
            pymergetic_rxf_intrinsic_core_find(buf, bb.len, (const uint8_t *)"pymergetic", 10, &off) == 0,
            "find: pymergetic"
        );
        check_eq_size(off, off_pymergetic, "find: pymergetic's offset");
        check(
            pymergetic_rxf_intrinsic_core_find(buf, bb.len, (const uint8_t *)"pymergetic.rxf", 14, &off) == 0,
            "find: pymergetic.rxf"
        );
        check_eq_size(off, off_rxf, "find: rxf's offset");
        check(
            pymergetic_rxf_intrinsic_core_find(buf, bb.len, (const uint8_t *)"rxf", 3, &off) == -1,
            "find: rxf alone does not hang at the root"
        );
        check(
            pymergetic_rxf_intrinsic_core_find(buf, bb.len, (const uint8_t *)"pymergetic.nope", 15, &off) == -1,
            "find: a name without a match"
        );
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("band reader: all samples pass\n");
    return 0;
}
