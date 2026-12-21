/* pymergetic.rxf.intrinsic.flow.run — the runner loop (flow.md —
 * the runner): ONE intrinsic that walks a composed function's
 * step stream.
 *
 * Machine code can only call machine code; a composed function
 * has none — this door is the floor's answer. The loop is the
 * step door in a circle: bind is the caller's business this
 * round (the live bind needs the tree walk — round 12), so the
 * run walks a stream with a stand-in answer per call step (the
 * answer_fn door of the test).
 *
 * The continuation (flow.md): return ends the stream; the
 * park/resume of a composed callee is the continuation-object
 * law of the later flow rounds — this round's runner proves the
 * loop and the four kinds over a real stream on the band.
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

/* the answer of a run */
typedef struct {
    size_t steps_run;   /* how many steps executed */
    int ended;           /* 1 when the stream returned */
    uint64_t last_word;  /* the last result word that landed */
} pymergetic_rxf_intrinsic_flow_ran_t;

/* Run the stream from pc 0: every step executes (the call step's
 * answer comes from answer_for — the caller's stand-in for the
 * resolved callee this round), the pc walks until a return (or
 * the stream ends: an implicit return). A step cap (max_steps)
 * keeps a malformed stream from spinning forever. Returns 0 on
 * success; -1 on a malformed step, a missing object or the cap. */
int pymergetic_rxf_intrinsic_flow_run(
    uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words,
    uint64_t (*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx),
    void *ctx, size_t max_steps, pymergetic_rxf_intrinsic_flow_ran_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::flow {
using ran_t = pymergetic_rxf_intrinsic_flow_ran_t;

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
