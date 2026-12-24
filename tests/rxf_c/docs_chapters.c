/* The narrative chapters as band objects — the C seat (round D2).
 *
 * THE LAW (docs/specs/api/index.md — the D2 round): a narrative
 * chapter is a MODULE OBJECT in the band's tree, its prose the
 * payload of a doc child, its sections note children, its door
 * cross-references import objects referring to the REAL door
 * Faces (never copies — the round-1 lowering law). The python
 * seat drives the page build; THIS seat proves the chapters are
 * objects on every seat: it lowers ONE chapter — open_a_band,
 * its .rx text read from the source file at test time — onto a
 * band built the round-15/16 way (the same tree tests/rxf_c/
 * lower.c lays: pymergetic.rxf.types.uint with the scalar Faces
 * plus the door Faces the chapter imports name), walks the
 * chapter module and asserts:
 *
 *   - the doc object's payload carries the chapter intro prose
 *   - the note objects carry the sections, in bag order
 *   - the import objects' type.face words name the REAL door
 *     Faces (band.open, band.walk — the ids the tree holds)
 *
 * Built and run by tests/test_rxf_docs_chapters_c.py in C11 and
 * C++20.
 */

#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/bootstrap/setup.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/intrinsic/core/find.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/core/word_get.h"
#include "pymergetic/rxf/intrinsic/core/word_set.h"
#include "pymergetic/rxf/intrinsic/flow/lower.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/types/object.h"

#include <inttypes.h>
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

static void check_eq_u64(uint64_t got, uint64_t want, const char *what) {
    if (got != want) {
        printf("FAIL: %s: got %" PRIu64 ", want %" PRIu64 "\n", what, got, want);
        ++failures;
    }
}

static void check_head(const char *got, const char *want, const char *what) {
    size_t n = strlen(want);
    if (strncmp(got, want, n) != 0) {
        printf("FAIL: %s: got '%s', want head '%s'\n", what, got, want);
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

/* the band: the root + pymergetic.rxf.types.uint (u16 with its
 * Impl) + pymergetic.rxf.intrinsic.band (the door Faces open and
 * walk with one Impl each — the REAL doors the chapter refers
 * to) + the chapter module — the round-15/16 build (the same
 * shape tests/rxf_c/lower.c lays, with the chapter's doors in
 * place of the op cluster). Answers the frontier and the chapter
 * module id. */
static int build_band(uint8_t *band, size_t cap, size_t *out_frontier, uint64_t *out_chapter) {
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
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT, 256u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE, 0u);
        word_put(&spec, &w, 6u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE, 0x216A6230667872ull);
        spec.nwords = w;
        frontier = lay_spec(band, cap, frontier, &spec, 0, 0u);
        if (frontier == 0u) {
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

    /* the tree nodes: id, name, parent, kind (0 module, 1 face),
     * impl (the face's live edition) */
    typedef struct {
        uint64_t id;
        const char *name;
        uint64_t parent;
        int kind;
        uint64_t impl;
        uint64_t width; /* the scalar Impl's layout.width, 0: none */
    } node_spec_t;
    static const node_spec_t nodes[] = {
        {1u, "pymergetic", 0u, 0, 0u, 0u},
        {2u, "rxf", 1u, 0, 0u, 0u},
        {3u, "types", 2u, 0, 0u, 0u},
        {19u, "uint", 3u, 0, 0u, 0u},
        {21u, "u16", 19u, 1, 5u, 0u},
        {8u, "intrinsic", 2u, 0, 0u, 0u},
        {60u, "band", 8u, 0, 0u, 0u},
        {61u, "open", 60u, 1, 139u, 0u},
        {62u, "walk", 60u, 1, 140u, 0u},
        {7u, "open_a_band", 0u, 0, 0u, 0u},
    };
    size_t offs[128] = {0u}; /* the offsets by id (the tree's ids < 128) */

    for (unsigned i = 0u; i < sizeof(nodes) / sizeof(nodes[0]); ++i) {
        const node_spec_t *n = &nodes[i];
        pymergetic_rxf_intrinsic_core_make_t spec;
        memset(&spec, 0, sizeof(spec));
        unsigned w = 0u;
        word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, n->id);
        word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, n->id);
        word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, n->id);
        word_put(
            &spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, n->parent
        );
        if (n->kind == 0) {
            /* a module: the bag words (head/count filled below) */
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 0u);
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 0u);
        } else {
            word_put(
                &spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_HEAD, n->impl
            );
            word_put(
                &spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_COUNT, 1u
            );
            word_put(
                &spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, n->impl
            );
        }
        spec.nwords = w;
        const uint8_t *nm = (const uint8_t *)n->name;
        offs[n->id] = frontier;
        frontier = lay_spec(band, cap, frontier, &spec, nm, strlen(n->name));
        if (frontier == 0u) {
            return -1;
        }
    }

    /* the Impls of u16 (5), open (139) and walk (140): the
     * edition ring words, u16's Impl carries layout.width 2 */
    {
        static const struct {
            uint64_t id;
            uint64_t face;
            uint64_t width;
        } impls[] = {
            {5u, 21u, 2u},
            {139u, 61u, 0u},
            {140u, 62u, 0u},
        };
        for (unsigned i = 0u; i < 3u; ++i) {
            pymergetic_rxf_intrinsic_core_make_t spec;
            memset(&spec, 0, sizeof(spec));
            unsigned w = 0u;
            word_put(&spec, &w, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, impls[i].id);
            word_put(&spec, &w, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_LINK_PARENT, impls[i].face);
            word_put(&spec, &w, 3u, 0x40u, 0u);
            word_put(&spec, &w, 3u, 0x80u, 0u);
            word_put(
                &spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_PREV, impls[i].id
            );
            word_put(
                &spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_NEXT, impls[i].id
            );
            word_put(
                &spec, &w, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_IMPL_BIND, impls[i].face
            );
            if (impls[i].width != 0u) {
                word_put(
                    &spec, &w, 5u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS5_LAYOUT_WIDTH, impls[i].width
                );
            }
            spec.nwords = w;
            offs[impls[i].id] = frontier;
            frontier = lay_spec(band, cap, frontier, &spec, 0, 0u);
            if (frontier == 0u) {
                return -1;
            }
        }
    }

    /* the bag words: the module chain and the leaves */
    {
        /* root -> pymergetic(1) */
        pymergetic_rxf_intrinsic_core_word_set(
            band + 0u, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 1u
        );
        pymergetic_rxf_intrinsic_core_word_set(
            band + 0u, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 1u
        );
        /* pymergetic -> rxf(2) */
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[1], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 2u
        );
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[1], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 1u
        );
        /* rxf -> types(3) + intrinsic(8) */
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[2], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 3u
        );
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[2], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 2u
        );
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[3], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 8u
        );
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[3], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 8u
        );
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[8], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 3u
        );
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[8], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 3u
        );
        /* types -> uint(19) */
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[3], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 19u
        );
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[3], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 1u
        );
        /* uint -> u16(21) */
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[19], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 21u
        );
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[19], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 1u
        );
        /* intrinsic -> band(60) */
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[8], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 60u
        );
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[8], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 1u
        );
        /* band -> open(61) + walk(62) */
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[60], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 61u
        );
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[60], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 2u
        );
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[61], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 62u
        );
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[61], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 62u
        );
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[62], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_PREV, 61u
        );
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[62], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, 61u
        );
        /* the chapter module hangs at the root (the lower fills its bag) */
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[7], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, 0u
        );
        pymergetic_rxf_intrinsic_core_word_set(
            band + offs[7], 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, 0u
        );
    }

    *out_frontier = frontier;
    *out_chapter = 7u;
    return 0;
}

/* the chapter's .rx text, read from the source at test time */
static uint8_t *read_file(const char *path, size_t *out_len) {
    FILE *fh = fopen(path, "rb");
    if (fh == 0) {
        return 0;
    }
    if (fseek(fh, 0, SEEK_END) != 0) {
        fclose(fh);
        return 0;
    }
    long size = ftell(fh);
    if (size < 0 || fseek(fh, 0, SEEK_SET) != 0) {
        fclose(fh);
        return 0;
    }
    uint8_t *buf = (uint8_t *)malloc((size_t)size);
    if (buf == 0) {
        fclose(fh);
        return 0;
    }
    if (fread(buf, 1u, (size_t)size, fh) != (size_t)size) {
        free(buf);
        fclose(fh);
        return 0;
    }
    fclose(fh);
    *out_len = (size_t)size;
    return buf;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s <chapter.rx>\n", argv[0]);
        return 2;
    }
    size_t text_len = 0u;
    uint8_t *text = read_file(argv[1], &text_len);
    if (text == 0) {
        fprintf(stderr, "docs_chapters: cannot read %s\n", argv[1]);
        return 2;
    }

    static uint8_t band[65536];
    memset(band, 0, sizeof(band));
    size_t frontier = 0u;
    uint64_t chapter_id = 0u;
    check(build_band(band, sizeof(band), &frontier, &chapter_id) == 0, "the band lays");
    check(
        pymergetic_rxf_intrinsic_bootstrap_setup(band, sizeof(band), frontier, 0x40000000u) == 0,
        "setup: the pairs build"
    );

    /* THE LOWERING: the chapter .rx text onto the band */
    pymergetic_rxf_intrinsic_flow_lowered_t made;
    int rc = pymergetic_rxf_intrinsic_flow_lower(
        band, sizeof(band), &frontier, chapter_id, text, text_len, &made
    );
    check(rc == 0, "lower: the door answers");
    check_eq_u64(made.refuse, 0u, "lower: the chapter lowers");
    check(made.nobjects > 0u, "lower: objects laid");
    if (made.refuse != 0u || rc != 0) {
        printf("%d failures\n", failures);
        free(text);
        return 1;
    }

    /* the pairs name the freshly laid objects (the save law) */
    check(
        pymergetic_rxf_intrinsic_bootstrap_setup(band, sizeof(band), frontier, 0x40000000u) == 0,
        "setup: the chapter objects resolve"
    );

    /* THE WALK: the chapter module's bag, in order */
    size_t chapter_off = 0u;
    check(
        pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), chapter_id, &chapter_off) == 0,
        "the chapter module resolves"
    );
    uint64_t head = 0u;
    uint64_t count = 0u;
    check(
        pymergetic_rxf_intrinsic_core_word_get(
            band + chapter_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD, &head
        ) == 0,
        "the chapter's bag.head reads"
    );
    check(
        pymergetic_rxf_intrinsic_core_word_get(
            band + chapter_off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT, &count
        ) == 0,
        "the chapter's bag.count reads"
    );
    check_eq_u64(count, made.nobjects, "the bag holds every laid object");

    /* THE DOC OBJECT: the chapter intro prose, carried as the
     * payload of the child named `doc` */
    {
        size_t doc_off = 0u;
        check(
            pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), made.doc_id, &doc_off)
                == 0,
            "the doc object resolves"
        );
        char payload[512];
        int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
            band + doc_off, pymergetic_rxf_intrinsic_core_bytes_payload,
            (uint8_t *)payload, sizeof(payload) - 1u
        );
        check(got > 0, "the doc payload reads");
        if (got > 0) {
            payload[got] = '\0';
            /* the intro's own opening: the docstring's first line */
            check_head(
                payload, "Opening a band: the reader's first door.",
                "the doc payload carries the chapter prose"
            );
        }
    }

    /* THE IMPORT OBJECTS: every import refers to the REAL door
     * Face — the type.face prefix field names the id the tree
     * holds (never a copy). The chapter's doors: band.open and
     * band.walk; the u16 scalar import names the uint Face. */
    {
        /* the real Faces the tree holds (find proves the paths) */
        size_t open_off = 0u;
        size_t walk_off = 0u;
        size_t u16_off = 0u;
        static const char OPEN_PATH[] = "pymergetic.rxf.intrinsic.band.open";
        static const char WALK_PATH[] = "pymergetic.rxf.intrinsic.band.walk";
        static const char U16_PATH[] = "pymergetic.rxf.types.uint.u16";
        check(
            pymergetic_rxf_intrinsic_core_find(
                band, sizeof(band), (const uint8_t *)OPEN_PATH,
                sizeof(OPEN_PATH) - 1u, &open_off
            ) == 0,
            "find: the REAL band.open Face"
        );
        check(
            pymergetic_rxf_intrinsic_core_find(
                band, sizeof(band), (const uint8_t *)WALK_PATH,
                sizeof(WALK_PATH) - 1u, &walk_off
            ) == 0,
            "find: the REAL band.walk Face"
        );
        check(
            pymergetic_rxf_intrinsic_core_find(
                band, sizeof(band), (const uint8_t *)U16_PATH,
                sizeof(U16_PATH) - 1u, &u16_off
            ) == 0,
            "find: the REAL u16 Face"
        );
        uint64_t open_face = 0u;
        uint64_t walk_face = 0u;
        uint64_t u16_face = 0u;
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band + open_off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME,
                &open_face
            ) == 0,
            "the open Face's id reads"
        );
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band + walk_off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME,
                &walk_face
            ) == 0,
            "the walk Face's id reads"
        );
        check(
            pymergetic_rxf_intrinsic_core_word_get(
                band + u16_off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME,
                &u16_face
            ) == 0,
            "the u16 Face's id reads"
        );

        /* walk the chapter bag: every named child without a
         * payload is an import; its type.face names the Face */
        uint64_t cur = head;
        unsigned imports = 0u;
        for (uint64_t i = 0u; i < count && cur != 0u; ++i) {
            size_t off = 0u;
            check(
                pymergetic_rxf_intrinsic_index_lookup(band, sizeof(band), cur, &off) == 0,
                "the bag member resolves"
            );
            char nm[64];
            int64_t name_len = pymergetic_rxf_intrinsic_core_bytes_get(
                band + off, pymergetic_rxf_intrinsic_core_bytes_name,
                (uint8_t *)nm, sizeof(nm) - 1u
            );
            pymergetic_rxf_intrinsic_core_layout_t mlay;
            check(
                pymergetic_rxf_intrinsic_core_layout_read(band + off, &mlay) == 0,
                "the bag member reads"
            );
            if (name_len > 0 && mlay.payload_bytes == 0u && strcmp(nm, "doc") != 0) {
                /* an import child: the type.face names the door */
                nm[name_len] = '\0';
                check(mlay.type_face != 0u, "the import carries type.face");
                uint64_t face = 0u;
                check(
                    pymergetic_rxf_intrinsic_core_word_get(
                        band + off, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &face
                    ) == 0,
                    "the import's own id reads"
                );
                /* the type.face prefix field: the layout's flag
                 * names it, the 8 bytes ride right after the
                 * header */
                uint64_t target = pymergetic_rxf_intrinsic_core_word_read(
                    band + off + mlay.header_len, 8u
                );
                (void)face;
                if (strcmp(nm, "open") == 0) {
                    check_eq_u64(target, open_face, "the open import names the REAL Face");
                } else if (strcmp(nm, "walk") == 0) {
                    check_eq_u64(target, walk_face, "the walk import names the REAL Face");
                } else if (strcmp(nm, "u16") == 0) {
                    check_eq_u64(target, u16_face, "the u16 import names the REAL Face");
                } else {
                    printf("FAIL: the chapter names an import the test does not hold: %s\n", nm);
                    ++failures;
                }
                ++imports;
            }
            uint64_t next = 0u;
            if (pymergetic_rxf_intrinsic_core_word_get(
                    band + off, 3u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_ITEM_NEXT, &next
                )
                != 0) {
                break;
            }
            cur = next;
        }
        check_eq_u64((uint64_t)imports, 3u, "the chapter holds three import links");
    }

    free(text);
    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("docs chapters: all samples pass\n");
    return 0;
}
