/* pymergetic.rxf.intrinsic.flow.run — the runner loop (flow.md —
 * the runner): ONE intrinsic that walks a composed function's
 * step stream.
 *
 * Machine code can only call machine code; a composed function
 * has none — this door is the floor's answer. The loop is the
 * step door in a circle.
 *
 * THE BIND LAW (code.md — Run; flow.md — The bind law: one step
 * kind, two resolutions). Round 12 keeps the answer_for
 * parameter UNCHANGED and resolves the LIVE BIND FIRST, inside
 * the runner: a call target that resolves as a composed Face
 * (lookup -> version.face.current -> Impl -> payload IS the
 * stream) runs THROUGH the band, in the SAME runner call
 * (flow.md: "no nesting of runners"); a target that does not
 * resolve live falls to answer_for — the caller's stand-in for
 * the intrinsic slot path (round 11's bridge law, unchanged:
 * the tests' python answers, the later operator doors' slots).
 * The DECISION (the brief's fork, one way picked): a caller
 * that mixes composed callees and slot calls passes the
 * stand-in for the slots; answer_for NULL names a pure
 * composition (every target resolves live or the run
 * refuses). This keeps every existing test green and gives
 * round C's lowering ONE runner for both binds.
 *
 * THE CONTINUATION (flow.md — Continuation: composition parks,
 * it does not recurse): a composed callee does not grow a
 * machine frame per call. THIS round keeps the continuation
 * chain in the runner's own frame: a fixed array of frames
 * (caller stream, pc after the call, result id), pushed at a
 * composed call, popped at the return step. The law's letter
 * — "the frame of the callee is a continuation object, not a
 * machine frame" — names the parkable shape a later round
 * lays on the band; the C array is that chain's storage this
 * round, one entry per composed call, refused when the depth
 * passes FLOW_MAX_CONTINUATIONS (the honest cap: a composed
 * graph declaring `recursion none` never reaches it).
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_FLOW_RUN_H
#define PYMERGETIC_RXF_INTRINSIC_FLOW_RUN_H

#include "pymergetic/rxf/intrinsic/flow/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the depth cap of the continuation chain: a composed function
 * declaring `recursion none` (language.md) never grows past a
 * few frames; the cap refuses a malformed or runaway graph —
 * the same law as max_steps. */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_MAX_CONTINUATIONS 32u

/* the answer of a run */
typedef struct {
    size_t steps_run;   /* how many steps executed */
    int ended;           /* 1 when the stream returned */
    uint64_t last_word;  /* the last result word that landed */
} pymergetic_rxf_intrinsic_flow_ran_t;

/* Run the stream from pc 0. The bind order (the law above): a
 * call target that resolves as a composed Face runs THROUGH the
 * band (the continuation chain carries the caller's frame); a
 * target that does not resolve live falls to answer_for — the
 * caller's stand-in for the slot path. answer_for NULL names a
 * pure composition: an unresolved target refuses the run.
 * A step cap (max_steps) keeps a malformed stream from spinning
 * forever. Returns 0 on success; -1 on a malformed step, a
 * missing object, the cap or the continuation depth. */
int pymergetic_rxf_intrinsic_flow_run(
    uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words,
    uint64_t (*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx),
    void *ctx, size_t max_steps, pymergetic_rxf_intrinsic_flow_ran_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::flow {
using ran_t = pymergetic_rxf_intrinsic_flow_ran_t;

inline constexpr size_t max_continuations = PYMERGETIC_RXF_INTRINSIC_FLOW_MAX_CONTINUATIONS;

static inline int run(uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words,
                      uint64_t (*answer_for)(uint64_t, const uint64_t *, unsigned, void *),
                      void *ctx, size_t max_steps, ran_t &out) {
    return pymergetic_rxf_intrinsic_flow_run(
        band, band_len, steps, steps_words, answer_for, ctx, max_steps, &out
    );
}
} /* namespace pymergetic::rxf::intrinsic::flow */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_FLOW_RUN_H */
