/* pymergetic.rxf.intrinsic.flow.step — execute exactly one step
 * of a composed function's stream (flow.md — the proof door: "a
 * step at a time, every kind checkable").
 *
 * The runner vocabulary (flow.md): branch reads the condition
 * object and moves the pc; call binds and runs; jump moves;
 * return loads the continuation. This door executes ONE step
 * and answers the next pc — the same reason every door exists:
 * the band walks one object at a time. flow.run is this door in
 * a loop; proving the step is proving the loop's body.
 *
 * The call step's target resolution is round 12's business (the
 * live bind through version.face.current needs the tree walk);
 * THIS round's step door carries the resolved pieces: the callee
 * answer arrives as a word (the test's stand-in for a run
 * intrinsic), so the four kinds are provable without the whole
 * bind machinery underneath.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_H
#define PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_H

#include "pymergetic/rxf/intrinsic/flow/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the answer of one step */
typedef struct {
    size_t pc;        /* the next pc (in words); == end after return */
    int ended;        /* 1 when the step was a return (the stream ended) */
    uint64_t result;  /* CALL: the answer that landed in the result object */
} pymergetic_rxf_intrinsic_flow_stepped_t;

/* Execute one step of the stream at pc (a word index into the
 * Impl's payload):
 *   CALL:   the answer word (answer param) lands in the result
 *           object (the resolved callee's word — the bind is the
 *           caller's business this round); pc walks 4 + argc
 *   BRANCH: the condition object's payload word answers 0 or
 *           non-0; the pc becomes then_idx or else_idx
 *   JUMP:   the pc becomes idx
 *   RETURN: ended = 1; the pc names the stream end
 * steps is the stream (flow.step_words words); value_off answers
 * a value object's payload word place through the band walk.
 * Returns 0 on success; -1 on a malformed step or a missing
 * object. */
int pymergetic_rxf_intrinsic_flow_step(
    uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words, size_t pc,
    uint64_t answer, pymergetic_rxf_intrinsic_flow_stepped_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::flow {
using stepped_t = pymergetic_rxf_intrinsic_flow_stepped_t;

static inline int step(uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words,
                       size_t pc, uint64_t answer, stepped_t &out) {
    return pymergetic_rxf_intrinsic_flow_step(band, band_len, steps, steps_words, pc, answer,
                                              &out);
}
} /* namespace pymergetic::rxf::intrinsic::flow */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_H */
