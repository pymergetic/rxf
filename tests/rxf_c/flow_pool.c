/* THE CONTINUATION POOL ON THE C SEAT (round P2B).
 *
 * The laws this unit pins (docs/specs/architecture/flow.md — the
 * continuation and pool laws; run.c's header comment):
 *
 * 1. THE REUSE LAW: repeated composed calls ride the pool — the
 *    push at a composed call TAKES a pooled frame, the pop at the
 *    callee's RETURN GIVES it back; the next call takes the same
 *    storage again. A fold of composed calls answers correctly
 *    at both edges of the pool (the repeated take/give cycle) and
 *    the answers stay byte-identical to the pre-pool era (the
 *    same step counts the live-bind proofs pin).
 * 2. THE DEPTH CAP: a self-recursive composed function past
 *    FLOW_MAX_CONTINUATIONS refuses — the pool's take keeps the
 *    round-12 refusal word (the malformed-graph guard).
 * 3. THE NESTED CHAIN: a composed caller of a composed caller
 *    parks TWO frames, pops both in order — the pool's LIFO law.
 *
 * Built and run by tests/test_rxf_flow_pool_c.py in C11 and C++20
 * (the same seat law as flow_live.c).
 */

#include "pymergetic/rxf/intrinsic/band/save.h"
#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/edition/make.h"
#include "pymergetic/rxf/intrinsic/edition/move.h"
#include "pymergetic/rxf/intrinsic/flow/__init__.h"
#include "pymergetic/rxf/intrinsic/flow/compose.h"
#include "pymergetic/rxf/intrinsic/flow/run.h"
#include "pymergetic/rxf/intrinsic/flow/value.h"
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

/* the wide-index root (flow_live.c's shape) */
static size_t build_root(uint8_t *band, size_t band_len) {
    pymergetic_rxf_intrinsic_core_make_t spec;
    memset(&spec, 0, sizeof(spec));
    spec.len.face_is_set = 1;
    spec.len.type_face = 12u;
    spec.len.payload_long = 1;
    spec.len.payload_bytes = 64u * 16u;
    unsigned w = 0u;
    {
        pymergetic_rxf_intrinsic_core_make_word_t mw;
        mw.caps_k = 2u;
        mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
        mw.value = 0u;
        spec.words[w++] = mw;
    }
    {
        pymergetic_rxf_intrinsic_core_make_word_t mw;
        mw.caps_k = 2u;
        mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_SIZE;
        mw.value = 64u;
        spec.words[w++] = mw;
    }
    {
        pymergetic_rxf_intrinsic_core_make_word_t mw;
        mw.caps_k = 2u;
        mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT;
        mw.value = 0u;
        spec.words[w++] = mw;
    }
    {
        pymergetic_rxf_intrinsic_core_make_word_t mw;
        mw.caps_k = 3u;
        mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_HEAD;
        mw.value = 1u;
        spec.words[w++] = mw;
    }
    {
        pymergetic_rxf_intrinsic_core_make_word_t mw;
        mw.caps_k = 3u;
        mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS3_BAG_COUNT;
        mw.value = 1u;
        spec.words[w++] = mw;
    }
    {
        pymergetic_rxf_intrinsic_core_make_word_t mw;
        mw.caps_k = 6u;
        mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_BORDER_WEIGHT;
        mw.value = 255u;
        spec.words[w++] = mw;
    }
    {
        pymergetic_rxf_intrinsic_core_make_word_t mw;
        mw.caps_k = 6u;
        mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_OFFSET;
        mw.value = 0u;
        spec.words[w++] = mw;
    }
    {
        pymergetic_rxf_intrinsic_core_make_word_t mw;
        mw.caps_k = 6u;
        mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_MINT;
        mw.value = 7u;
        spec.words[w++] = mw;
    }
    {
        pymergetic_rxf_intrinsic_core_make_word_t mw;
        mw.caps_k = 6u;
        mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_WORLD_SIZE;
        mw.value = 0u;
        spec.words[w++] = mw;
    }
    {
        pymergetic_rxf_intrinsic_core_make_word_t mw;
        mw.caps_k = 6u;
        mw.bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS6_MAGIC_VALUE;
        mw.value = 0x216A6230667872ull;
        spec.words[w++] = mw;
    }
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

static int make_value(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t v,
    pymergetic_rxf_intrinsic_flow_value_made_t *out
) {
    if (pymergetic_rxf_intrinsic_flow_value_make(band, band_len, io_frontier, v, out) != 0) {
        return -1;
    }
    return pymergetic_rxf_intrinsic_band_save(band, band_len, *io_frontier);
}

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

/* the stand-in: answers the slot targets (100: +1) */
typedef struct {
    uint8_t *band;
    size_t band_len;
} ctx_t;

static uint64_t answer_for(uint64_t target, const uint64_t *args, unsigned argc, void *ctx_v) {
    (void)argc;
    ctx_t *ctx = (ctx_t *)ctx_v;
    uint64_t word = 0u;
    if (pymergetic_rxf_intrinsic_flow_value_word(ctx->band, ctx->band_len, args[0], &word) != 0) {
        return 0xDEADull;
    }
    if (target == 100u) {
        return word + 1u;
    }
    return 0u;
}

int main(void) {
    static uint8_t band[16384];
    memset(band, 0, sizeof(band));
    size_t frontier = build_root(band, sizeof(band));
    check(frontier != 0u, "the root lays");

    /* the argument and the answer objects */
    pymergetic_rxf_intrinsic_flow_value_made_t n;
    check(make_value(band, sizeof(band), &frontier, 7u, &n) == 0, "value.make boxes 7");
    pymergetic_rxf_intrinsic_flow_value_made_t result;
    check(make_value(band, sizeof(band), &frontier, 0u, &result) == 0, "the result box lays");

    /* THE CALLEE "bump": one slot call (100: +1), then RETURN.
     * THE REUSE FOLD drives it repeatedly: every call parks a
     * frame, every return pops it — the pool hands the same
     * storage to the next call. The stream: CALL(100, n) ->
     * tmp; RETURN. */
    pymergetic_rxf_intrinsic_flow_value_made_t tmp;
    check(make_value(band, sizeof(band), &frontier, 0u, &tmp) == 0, "the tmp box lays");
    uint64_t callee_steps[] = {
        0u, 100u, 1u, 0u, 0u, /* placeholders patched below */
        3u,
    };
    callee_steps[3] = n.id;
    callee_steps[4] = tmp.id;
    pymergetic_rxf_intrinsic_flow_composed_t callee;
    check(
        compose(band, sizeof(band), &frontier, "bump", callee_steps, 6u, &callee) == 0,
        "compose: the callee lays"
    );

    /* THE CALLER "drive": calls bump N times in a row — each call
     * step parks a pooled frame, each RETURN pops it, and the
     * NEXT call takes the same frame again. Six calls in one
     * stream drive the take/give cycle through the pool. */
    uint64_t caller_steps[6u * 5u + 1u];
    size_t at = 0u;
    for (unsigned i = 0u; i < 6u; ++i) {
        caller_steps[at++] = 0u; /* CALL */
        caller_steps[at++] = callee.face_id;
        caller_steps[at++] = 1u; /* argc */
        caller_steps[at++] = n.id;
        caller_steps[at++] = result.id;
    }
    caller_steps[at++] = 3u; /* RETURN */
    pymergetic_rxf_intrinsic_flow_composed_t caller;
    check(
        compose(band, sizeof(band), &frontier, "drive", caller_steps, at, &caller) == 0,
        "compose: the caller lays"
    );

    ctx_t ctx = {band, sizeof(band)};
    pymergetic_rxf_intrinsic_flow_ran_t ran;

    /* THE REUSE LAW + THE ANSWER LAW: the six-call fold runs —
     * every call parks on the pool's REUSED storage (the first
     * call takes frames[0], the pops give it back, the later
     * calls take it again), the last answer lands (7+1 = 8 — the
     * result object holds the LAST callee's answer, the same word
     * the single-call proof pins) and the step count stays the
     * honest 19 (6 caller CALLs + 6 callee streams of CALL+RETURN
     * + the final RETURN). */
    check(
        pymergetic_rxf_intrinsic_flow_run(
            band, sizeof(band), caller_steps, at, answer_for, &ctx, 1000u, &ran
        )
            == 0,
        "run: the reuse fold finishes"
    );
    check(ran.ended != 0, "run: the fold's stream returns");
    check_eq_u64(ran.steps_run, 19u, "run: 19 steps through seven streams");
    {
        uint64_t got = 0u;
        check(
            pymergetic_rxf_intrinsic_flow_value_word(band, sizeof(band), result.id, &got) == 0,
            "the result object resolves"
        );
        check_eq_u64(got, 8u, "run: the last callee answers n+1");
    }

    /* THE SECOND RUN: the same stream again — the pool's cycle
     * repeats from an empty pool; the answers repeat byte-
     * identically (nothing moved) */
    check(
        pymergetic_rxf_intrinsic_flow_run(
            band, sizeof(band), caller_steps, at, answer_for, &ctx, 1000u, &ran
        )
            == 0,
        "run: the second fold finishes"
    );
    check_eq_u64(ran.steps_run, 19u, "run: the second fold counts the same steps");
    {
        uint64_t got = 0u;
        check(
            pymergetic_rxf_intrinsic_flow_value_word(band, sizeof(band), result.id, &got) == 0,
            "the result object resolves again"
        );
        check_eq_u64(got, 8u, "run: the second fold answers the same");
    }

    /* THE NESTED CHAIN (LIFO): a composed callee of a composed
     * callee — two frames parked, popped in reverse order. The
     * inner callee doubles through the slot stand-in (100: +1
     * twice = +2), the middle callee holds the nested call, the
     * caller drives it. */
    {
        pymergetic_rxf_intrinsic_flow_value_made_t t2;
        check(make_value(band, sizeof(band), &frontier, 0u, &t2) == 0, "the second tmp lays");
        uint64_t inner_steps[6u];
        inner_steps[0] = 0u;
        inner_steps[1] = 100u;
        inner_steps[2] = 1u;
        inner_steps[3] = n.id;
        inner_steps[4] = t2.id;
        inner_steps[5] = 3u;
        pymergetic_rxf_intrinsic_flow_composed_t inner;
        check(
            compose(band, sizeof(band), &frontier, "inner", inner_steps, 6u, &inner) == 0,
            "compose: the inner callee lays"
        );
        uint64_t mid_steps[6u];
        mid_steps[0] = 0u;
        mid_steps[1] = inner.face_id;
        mid_steps[2] = 1u;
        mid_steps[3] = n.id;
        mid_steps[4] = t2.id; /* the inner's answer lands in t2 */
        mid_steps[5] = 3u;
        pymergetic_rxf_intrinsic_flow_composed_t mid;
        check(
            compose(band, sizeof(band), &frontier, "mid", mid_steps, 6u, &mid) == 0,
            "compose: the middle callee lays"
        );
        uint64_t outer_steps[6u];
        outer_steps[0] = 0u;
        outer_steps[1] = mid.face_id;
        outer_steps[2] = 1u;
        outer_steps[3] = n.id;
        outer_steps[4] = result.id;
        outer_steps[5] = 3u;
        pymergetic_rxf_intrinsic_flow_composed_t outer;
        check(
            compose(band, sizeof(band), &frontier, "outer", outer_steps, 6u, &outer) == 0,
            "compose: the outer caller lays"
        );
        check(
            pymergetic_rxf_intrinsic_flow_run(
                band, sizeof(band), outer_steps, 6u, answer_for, &ctx, 1000u, &ran
            )
                == 0,
            "run: the nested chain finishes"
        );
        check_eq_u64(ran.steps_run, 6u, "run: 6 steps through three streams");
        {
            uint64_t got = 0u;
            check(
                pymergetic_rxf_intrinsic_flow_value_word(
                    band, sizeof(band), result.id, &got
                )
                    == 0,
                "the chain's result resolves"
            );
            check_eq_u64(got, 8u, "run: the nested chain answers n+1");
        }
    }

    /* THE DEPTH CAP: a self-recursive composed function past
     * FLOW_MAX_CONTINUATIONS refuses — the pool's take keeps the
     * round-12 refusal word. The callee's only step calls its own
     * Face (the same shape test_rxf_flow's cap proof drives on
     * the python seat): compose lays edition A (RETURN only),
     * edition.make lays the recursive body beside it, the move
     * makes it current. */
    {
        pymergetic_rxf_intrinsic_flow_value_made_t sink;
        check(make_value(band, sizeof(band), &frontier, 0u, &sink) == 0, "the sink lays");
        uint64_t seed_steps[1] = {3u};
        pymergetic_rxf_intrinsic_flow_composed_t ouro;
        check(
            compose(band, sizeof(band), &frontier, "ouroboros_seed", seed_steps, 1u, &ouro)
                == 0,
            "compose: the seed edition lays"
        );
        uint64_t self_steps[5];
        self_steps[0] = 0u; /* CALL its own Face */
        self_steps[1] = ouro.face_id;
        self_steps[2] = 0u; /* argc */
        self_steps[3] = sink.id;
        self_steps[4] = 3u;
        pymergetic_rxf_intrinsic_edition_made_t made2;
        check(
            pymergetic_rxf_intrinsic_edition_make(
                band, sizeof(band), &frontier, ouro.face_id, 0, 0u,
                (const uint8_t *)self_steps, sizeof(self_steps), 0, 0u, &made2
            )
                == 0,
            "edition: the recursive body lays"
        );
        check(
            pymergetic_rxf_intrinsic_band_save(band, sizeof(band), frontier) == 0,
            "save: the pairs name the edition"
        );
        check(
            pymergetic_rxf_intrinsic_edition_move(
                band, sizeof(band), ouro.face_id, made2.impl_id
            )
                == 0,
            "move: current swings to the recursive edition"
        );
        check(
            pymergetic_rxf_intrinsic_flow_run(
                band, sizeof(band), self_steps, 5u, 0, 0, 100000u, &ran
            )
                != 0,
            "run: the runaway chain past the cap refuses"
        );
    }

    if (failures != 0) {
        printf("%d failures\n", failures);
        return 1;
    }
    printf("flow pool: all samples pass\n");
    return 0;
}
