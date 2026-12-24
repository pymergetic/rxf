/* The flow doors on the C seats: a program is a step stream.
 *
 * Round 11 (docs/specs/architecture/flow.md): value.make boxes a
 * u64, compose.make lays the Face + Impl, step executes one step,
 * run loops the stream. The proof mirrors the python seat: the
 * absolute-value program over value objects — the branch reads
 * the condition object's word, the call answers land in objects.
 * Built and run by tests/test_rxf_flow_c.py in C11 and C++20.
 */

#include "pymergetic/rxf/intrinsic/flow/compose.h"
#include "pymergetic/rxf/intrinsic/flow/run.h"
#include "pymergetic/rxf/intrinsic/flow/step.h"
#include "pymergetic/rxf/intrinsic/flow/value.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/band/save.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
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

/* the wide-index root: composition mints many objects */
static size_t build_root(uint8_t *band, size_t band_len) {
    pymergetic_rxf_intrinsic_core_make_t spec;
    memset(&spec, 0, sizeof(spec));
    spec.len.face_is_set = 1;
    spec.len.type_face = 12u;
    spec.len.payload_long = 1;
    spec.len.payload_bytes = 64u * 16u;
    unsigned w = 0u;
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 2u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME; mw.value = 0u; spec.words[w++] = mw; }
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 2u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE; mw.value = 64u; spec.words[w++] = mw; }
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 2u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT; mw.value = 0u; spec.words[w++] = mw; }
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 3u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD; mw.value = 1u; spec.words[w++] = mw; }
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 3u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT; mw.value = 1u; spec.words[w++] = mw; }
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 6u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT; mw.value = 255u; spec.words[w++] = mw; }
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 6u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET; mw.value = 0u; spec.words[w++] = mw; }
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 6u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT; mw.value = 7u; spec.words[w++] = mw; }
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 6u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE; mw.value = 0u; spec.words[w++] = mw; }
    { pymergetic_rxf_intrinsic_core_make_word_t mw; mw.caps_k = 6u; mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE; mw.value = 0x216A6230667872ull; spec.words[w++] = mw; }
    spec.nwords = w;
    spec.pairs = 0;
    spec.pairs_bytes = 0u;

    static uint8_t obj[2048]; /* the root with a wide table is 1k+ */
    size_t obj_len = 0u;
    if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
        return 0u;
    }
    if (obj_len > sizeof(obj)) {
        return 0u;
    }
    if (pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj)) != 0) {
        return 0u;
    }
    size_t front = 0u;
    size_t off = 0u;
    if (pymergetic_rxf_intrinsic_band_write(band, band_len, &front, obj, obj_len, &off) != 0) {
        return 0u;
    }
    return front;
}

/* the answer stand-in: resolves the argument id through the index
 * pairs and answers isneg/neg on the u64 (the bind is the caller's
 * business this round — flow.md's door list) */
typedef struct {
    uint8_t *band;
    size_t band_len;
} ctx_t;

static uint64_t answer_for(uint64_t target, const uint64_t *args, unsigned argc, void *ctx_v) {
    (void)argc;
    ctx_t *ctx = (ctx_t *)ctx_v;
    /* the argument id resolves through the index pairs the root's
     * table carries — this seat uses the walk (index.build's law
     * is the caller's): find the object with identity.me == id */
    uint64_t id = args[0];
    size_t at = 0u;
    uint64_t word = 0u;
    while (at < 1024u * 8u) { /* the band's walked length: the frontier answer is in ctx */
        pymergetic_rxf_intrinsic_core_layout_t lay;
        if (pymergetic_rxf_intrinsic_core_layout_read(ctx->band + at, &lay) != 0) {
            break;
        }
        if (lay.total_len == 0u) {
            break;
        }
        uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&lay.header, 2u);
        if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME) != 0u) {
            size_t place = 0u;
            if (pymergetic_rxf_intrinsic_core_word_place(
                    &lay, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &place
                )
                == 0) {
                uint64_t got = pymergetic_rxf_intrinsic_core_word_read(ctx->band + at + place, 8u);
                if (got == id) {
                    word = pymergetic_rxf_intrinsic_core_word_read(
                        ctx->band + at + lay.payload_off, 8u
                    );
                    break;
                }
            }
        }
        at += lay.total_len;
    }
    if (target == 100u) { /* isneg */
        return (word > 0x8000000000000000ull) ? 1u : 0u;
    }
    if (target == 101u) { /* neg */
        return 0ull - word;
    }
    return 0u;
}

int main(void) {
    static uint8_t band[8192];
    memset(band, 0, sizeof(band));
    size_t frontier = build_root(band, sizeof(band));
    check(frontier != 0u, "the root lays");

    /* the value objects: n = 42, tmp = 0 */
    pymergetic_rxf_intrinsic_flow_value_made_t n;
    check(
        pymergetic_rxf_intrinsic_flow_value_make(band, sizeof(band), &frontier, 42u, &n) == 0,
        "value.make boxes 42"
    );
    pymergetic_rxf_intrinsic_flow_value_made_t tmp;
    check(
        pymergetic_rxf_intrinsic_flow_value_make(band, sizeof(band), &frontier, 0u, &tmp) == 0,
        "value.make boxes the tmp"
    );

    /* the save: the index pairs must name the values (the step
     * door resolves ids through the root's pair table) */
    check(
        pymergetic_rxf_intrinsic_band_save(band, sizeof(band), frontier) == 0,
        "save: the pair table builds"
    );

    /* the step door: the call stores, the branch moves */
    uint64_t steps[] = {
        0u, 100u, 1u, 0u, 0u,   /* placeholders patched below */
        1u, 0u, 9u, 14u,
        0u, 101u, 1u, 0u, 0u,
        3u,
    };
    steps[3] = n.id;
    steps[4] = tmp.id;
    steps[6] = tmp.id;
    steps[12] = n.id;
    steps[13] = tmp.id;

    pymergetic_rxf_intrinsic_flow_stepped_t one;
    ctx_t ctx = {band, sizeof(band)};
    (void)ctx;
    check(
        pymergetic_rxf_intrinsic_flow_step(
            band, sizeof(band), steps, 15u, 0u, 777u, &one
        )
            == 0,
        "step: the call executes"
    );
    check_eq_u64(one.pc, 5u, "step: the call walks 4 words + the argument");
    check_eq_u64(one.result, 777u, "step: the answer rides the result word");

    /* ROUND D6 — the step cache (the find_cached precedent): the
     * cached door answers the plain door's own verdicts, the cache
     * rides this frame (the thread law). */
    pymergetic_rxf_intrinsic_flow_step_cache_t scache;
    pymergetic_rxf_intrinsic_flow_step_cache_init(&scache);
    pymergetic_rxf_intrinsic_flow_stepped_t cached;
    check(
        pymergetic_rxf_intrinsic_flow_step_cached(
            band, sizeof(band), steps, 15u, 0u, 555u, &scache, &cached
        )
            == 0,
        "step_cached: the call executes"
    );
    check_eq_u64(cached.pc, 5u, "step_cached: the same pc");
    check_eq_u64(cached.result, 555u, "step_cached: the same result word");
    /* the second pass: the id is a cache hit — the answer repeats */
    check(
        pymergetic_rxf_intrinsic_flow_step_cached(
            band, sizeof(band), steps, 15u, 0u, 556u, &scache, &cached
        )
            == 0,
        "step_cached: the hit pass"
    );
    check_eq_u64(cached.result, 556u, "step_cached: the hit answers the fresh word");
    /* the branch through the cache: the cond object (tmp) reads
     * fresh at the remembered place — the CALL above wrote 556
     * into tmp, the branch takes the THEN path through the cache */
    check(
        pymergetic_rxf_intrinsic_flow_step_cached(
            band, sizeof(band), steps, 15u, 5u, 0u, &scache, &cached
        )
            == 0,
        "step_cached: the branch consults"
    );
    check_eq_u64(cached.pc, 9u, "step_cached: the branch sees the CALL's stored word (then)");
    /* THE FRESH-WORD LAW: write 0 into tmp through the band — the
     * cached place must see the new word and take the else path */
    {
        pymergetic_rxf_intrinsic_core_layout_t lay;
        size_t tmp_off = 0u;
        int found = 0;
        size_t at = 0u;
        while (at < 1024u * 8u) {
            if (pymergetic_rxf_intrinsic_core_layout_read(band + at, &lay) != 0) {
                break;
            }
            if (lay.total_len == 0u) {
                break;
            }
            uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&lay.header, 2u);
            if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME) != 0u) {
                size_t place = 0u;
                if (pymergetic_rxf_intrinsic_core_word_place(
                        &lay, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &place
                    )
                    == 0) {
                    uint64_t id = pymergetic_rxf_intrinsic_core_word_read(band + at + place, 8u);
                    if (id == tmp.id) {
                        tmp_off = at + lay.payload_off;
                        found = 1;
                        break;
                    }
                }
            }
            at += lay.total_len;
        }
        check(found, "step_cached: the tmp object resolves");
        if (found) {
            pymergetic_rxf_intrinsic_core_word_write(band + tmp_off, 8u, 0u);
            check(
                pymergetic_rxf_intrinsic_flow_step_cached(
                    band, sizeof(band), steps, 15u, 5u, 0u, &scache, &cached
                )
                    == 0,
                "step_cached: the branch consults again"
            );
            check_eq_u64(
                cached.pc, 14u, "step_cached: the cached place reads the fresh word (else path)"
            );
        }
    }
    /* the refusals agree: an unknown kind refuses both doors */
    uint64_t bad[] = {9u, 0u};
    check(
        pymergetic_rxf_intrinsic_flow_step_cached(
            band, sizeof(band), bad, 2u, 0u, 0u, &scache, &cached
        )
            == -1,
        "step_cached: an unknown kind refuses"
    );
    check(
        pymergetic_rxf_intrinsic_flow_step(
            band, sizeof(band), bad, 2u, 0u, 0u, &cached
        )
            == -1,
        "step: the plain door agrees"
    );

    /* the runner: the whole program, positive n */
    pymergetic_rxf_intrinsic_flow_ran_t ran;
    check(
        pymergetic_rxf_intrinsic_flow_run(
            band, sizeof(band), steps, 15u, answer_for, &ctx, 100u, &ran
        )
            == 0,
        "run: the stream runs"
    );
    check(ran.ended != 0, "run: the stream returns");
    check_eq_u64(ran.steps_run, 3u, "run: call, branch (else), return");

    /* the negative program: -5 */
    static uint8_t nb2[8192];
    memset(nb2, 0, sizeof(nb2));
    size_t nf = build_root(nb2, sizeof(nb2));
    pymergetic_rxf_intrinsic_flow_value_made_t nn;
    check(
        pymergetic_rxf_intrinsic_flow_value_make(nb2, sizeof(nb2), &nf, 0ull - 5u, &nn) == 0,
        "value.make boxes -5"
    );
    pymergetic_rxf_intrinsic_flow_value_made_t nt;
    check(
        pymergetic_rxf_intrinsic_flow_value_make(nb2, sizeof(nb2), &nf, 0u, &nt) == 0,
        "value.make boxes the neg tmp"
    );
    check(
        pymergetic_rxf_intrinsic_band_save(nb2, sizeof(nb2), nf) == 0,
        "save: the neg pair table builds"
    );
    uint64_t steps2[] = {
        0u, 100u, 1u, nn.id, nt.id,
        1u, nt.id, 9u, 14u,
        0u, 101u, 1u, nn.id, nt.id,
        3u,
    };
    ctx_t nctx = {nb2, sizeof(nb2)};
    pymergetic_rxf_intrinsic_flow_ran_t ran2;
    check(
        pymergetic_rxf_intrinsic_flow_run(
            nb2, sizeof(nb2), steps2, 15u, answer_for, &nctx, 100u, &ran2
        )
            == 0,
        "run: the neg stream runs"
    );
    check_eq_u64(ran2.steps_run, 4u, "run: call, branch (then), neg-call, return");
    /* the neg answer landed in the tmp object: read it through the walk */
    {
        size_t at = 0u;
        uint64_t got = 0u;
        while (at < nf) {
            pymergetic_rxf_intrinsic_core_layout_t lay;
            if (pymergetic_rxf_intrinsic_core_layout_read(nb2 + at, &lay) != 0) {
                break;
            }
            if (lay.total_len == 0u) {
                break;
            }
            uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&lay.header, 2u);
            if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME) != 0u) {
                size_t place = 0u;
                if (pymergetic_rxf_intrinsic_core_word_place(
                        &lay, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &place
                    )
                    == 0) {
                    uint64_t id = pymergetic_rxf_intrinsic_core_word_read(nb2 + at + place, 8u);
                    if (id == nt.id) {
                        got = pymergetic_rxf_intrinsic_core_word_read(
                            nb2 + at + lay.payload_off, 8u
                        );
                        break;
                    }
                }
            }
            at += lay.total_len;
        }
        check_eq_u64(got, 5u, "run: the neg call answers 5 for -5");
    }

    /* compose.make: the Face + Impl pair */
    uint64_t body[] = {3u}; /* return: the smallest honest body */
    pymergetic_rxf_intrinsic_flow_composed_t made;
    check(
        pymergetic_rxf_intrinsic_flow_compose_make(
            band, sizeof(band), &frontier, (const uint8_t *)"twice", 5u, body, 1u, &made
        )
            == 0,
        "compose: the function lays"
    );
    check(made.face_id != 0u && made.impl_id != 0u, "compose: both ids minted");

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("flow: all samples pass\n");
    return 0;
}
