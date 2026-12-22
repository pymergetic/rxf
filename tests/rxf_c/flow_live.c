/* The live bind on the C seats: the call resolves through the band.
 *
 * Round 12 (docs/specs/architecture/flow.md — the bind law): a
 * call target that names a composed Face resolves live —
 * lookup -> version.face.current -> Impl -> the payload IS the
 * stream — and the callee runs in the SAME runner loop (the
 * continuation chain carries the caller's frame). The proof
 * mirrors tests/test_rxf_flow.py's live-bind tests: a caller's
 * call step names the callee Face, the callee answers through
 * its own stream, and a LATER EDITION (edition.make with the
 * stream payload + edition.move) answers DIFFERENTLY on the next
 * call — the stream bytes never change. Built and run by
 * tests/test_rxf_flow_live_c.py in C11 and C++20.
 */

#include "pymergetic/rxf/intrinsic/band/save.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/edition/make.h"
#include "pymergetic/rxf/intrinsic/edition/move.h"
#include "pymergetic/rxf/intrinsic/flow/__init__.h"
#include "pymergetic/rxf/intrinsic/flow/compose.h"
#include "pymergetic/rxf/intrinsic/flow/run.h"
#include "pymergetic/rxf/intrinsic/flow/step.h"
#include "pymergetic/rxf/intrinsic/flow/value.h"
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

    static uint8_t obj[2048];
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

/* a value object + the save (the index pairs must name it) */
static int make_value(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t v,
    pymergetic_rxf_intrinsic_flow_value_made_t *out
) {
    if (pymergetic_rxf_intrinsic_flow_value_make(band, band_len, io_frontier, v, out) != 0) {
        return -1;
    }
    return pymergetic_rxf_intrinsic_band_save(band, band_len, *io_frontier);
}

/* a composed function + the save */
static int compose(
    uint8_t *band, size_t band_len, size_t *io_frontier, const char *name,
    const uint64_t *steps, size_t steps_words,
    pymergetic_rxf_intrinsic_flow_composed_t *out
) {
    if (pymergetic_rxf_intrinsic_flow_compose_make(
            band, band_len, io_frontier, (const uint8_t *)name, strlen(name), steps, steps_words,
            out
        )
        != 0) {
        return -1;
    }
    return pymergetic_rxf_intrinsic_band_save(band, band_len, *io_frontier);
}

/* the stand-in: answers the slot targets (100: +1, 200: +1000) */
typedef struct {
    uint8_t *band;
    size_t band_len;
} ctx_t;

static uint64_t answer_for(uint64_t target, const uint64_t *args, unsigned argc, void *ctx_v) {
    (void)argc;
    ctx_t *ctx = (ctx_t *)ctx_v;
    /* the argument's word through the index pairs */
    uint64_t word = 0u;
    if (pymergetic_rxf_intrinsic_flow_value_word(ctx->band, ctx->band_len, args[0], &word) != 0) {
        return 0xDEADull;
    }
    if (target == 100u) {
        return word + 1u;
    }
    if (target == 200u) {
        return word + 1000u;
    }
    return 0u;
}

int main(void) {
    static uint8_t band[8192];
    memset(band, 0, sizeof(band));
    size_t frontier = build_root(band, sizeof(band));
    check(frontier != 0u, "the root lays");

    /* the argument and the answer objects */
    pymergetic_rxf_intrinsic_flow_value_made_t n;
    check(make_value(band, sizeof(band), &frontier, 7u, &n) == 0, "value.make boxes 7");
    pymergetic_rxf_intrinsic_flow_value_made_t result;
    check(make_value(band, sizeof(band), &frontier, 0u, &result) == 0, "the result box lays");

    /* THE CALLEE, edition A: a slot call answered by the stand-in */
    uint64_t callee_a[] = {
        0u, 100u, 1u, 0u, 0u, /* placeholders patched below */
        3u,
    };
    callee_a[3] = n.id;
    callee_a[4] = result.id;
    pymergetic_rxf_intrinsic_flow_composed_t callee;
    check(
        compose(band, sizeof(band), &frontier, "bump", callee_a, 6u, &callee) == 0,
        "compose: the callee lays"
    );

    /* THE CALLER: the call step names the CALLEE'S FACE id */
    uint64_t caller_steps[] = {
        0u, callee.face_id, 1u, 0u, 0u,
        3u,
    };
    caller_steps[3] = n.id;
    caller_steps[4] = result.id;
    pymergetic_rxf_intrinsic_flow_composed_t caller;
    check(
        compose(band, sizeof(band), &frontier, "caller", caller_steps, 6u, &caller) == 0,
        "compose: the caller lays"
    );

    ctx_t ctx = {band, sizeof(band)};
    pymergetic_rxf_intrinsic_flow_ran_t ran;

    /* RUN 1: the live bind reaches edition A — the caller's call
     * switches to the callee's stream, the callee's slot call
     * answers through the stand-in, RETURN lands the word */
    check(
        pymergetic_rxf_intrinsic_flow_run(
            band, sizeof(band), caller_steps, 6u, answer_for, &ctx, 100u, &ran
        )
            == 0,
        "run: the live bind finishes"
    );
    check(ran.ended != 0, "run: the caller's stream returns");
    check_eq_u64(ran.steps_run, 4u, "run: 4 steps through two streams");
    {
        uint64_t got = 0u;
        check(
            pymergetic_rxf_intrinsic_flow_value_word(band, sizeof(band), result.id, &got) == 0,
            "the result object resolves"
        );
        check_eq_u64(got, 8u, "run: edition A answers n+1");
    }

    /* THE LATER EDITION: edition.make lays a second Impl whose
     * payload IS edition B's stream (the composed law); the move
     * swings current. The caller's bytes DID NOT CHANGE. */
    uint64_t callee_b[] = {
        0u, 200u, 1u, n.id, result.id,
        3u,
    };
    pymergetic_rxf_intrinsic_edition_made_t made2;
    check(
        pymergetic_rxf_intrinsic_edition_make(
            band, sizeof(band), &frontier, callee.face_id, 0, 0u,
            (const uint8_t *)callee_b, sizeof(callee_b), &made2
        )
            == 0,
        "edition: the second Impl lays with the stream payload"
    );
    check(pymergetic_rxf_intrinsic_band_save(band, sizeof(band), frontier) == 0,
          "save: the pairs name the new Impl");
    check(
        pymergetic_rxf_intrinsic_edition_move(band, sizeof(band), callee.face_id, made2.impl_id)
            == 0,
        "move: current swings to edition B"
    );

    /* RUN 2: the SAME caller bytes answer through the new edition */
    check(
        pymergetic_rxf_intrinsic_flow_run(
            band, sizeof(band), caller_steps, 6u, answer_for, &ctx, 100u, &ran
        )
            == 0,
        "run: the second run finishes"
    );
    check(ran.ended != 0, "run: the second stream returns");
    {
        uint64_t got = 0u;
        check(
            pymergetic_rxf_intrinsic_flow_value_word(band, sizeof(band), result.id, &got) == 0,
            "the result object resolves"
        );
        check_eq_u64(got, 1007u, "run: edition B answers n+1000 — the bind follows");
    }
    check_eq_u64(caller_steps[1], callee.face_id, "the stream bytes never changed");

    /* the refusal: a dangling target with no stand-in refuses */
    {
        uint64_t dangling[] = {0u, 9999u, 0u, result.id, 3u};
        check(
            pymergetic_rxf_intrinsic_flow_run(
                band, sizeof(band), dangling, 5u, 0, 0, 10u, &ran
            )
                != 0,
            "run: the dangling target refuses (no bind resolves)"
        );
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("flow live: all samples pass\n");
    return 0;
}
