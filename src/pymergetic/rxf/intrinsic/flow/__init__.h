/* The C face of the package pymergetic.rxf.intrinsic.flow
 * (docs/specs/architecture/module-layout.md): the composed-
 * function runner of docs/specs/architecture/flow.md. One door
 * per file; this header holds the shared step law.
 *
 * THE STEP STREAM (flow.md): a composed function's body is the
 * payload of its Impl — an array of fixed-width step records.
 * Four kinds: call, branch, jump, return. References are object
 * ids; the continuation is an object; the runner is ONE
 * intrinsic (a run per call) and the steps are stackless.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_FLOW_PACKAGE_H
#define PYMERGETIC_RXF_INTRINSIC_FLOW_PACKAGE_H

#include "pymergetic/rxf/types/object.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the step kinds (flow.md — the step stream) */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL 0u
/* call: bind a function, run it, store the answer.
 * word 0: kind; word 1: the target (a Face id for a live bind or
 * a slot index when the runner's alias table resolves it — the
 * two binds of code.md's Run table at the step level); word 2:
 * argc; words 3..3+argc-1: the argument object ids; word 3+argc:
 * the result object id (the callee's answer lands there). */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH 1u
/* branch: word 0: kind; word 1: the condition object id; word 2:
 * then_idx; word 3: else_idx. The condition object's payload word
 * answers 0 or non-0; the pc becomes then_idx or else_idx. */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_JUMP 2u
/* jump: word 0: kind; word 1: idx. The pc becomes idx. */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_RETURN 3u
/* return: word 0: kind. The continuation (flow.md) names the
 * caller's Impl and pc; the runner resumes there. */

/* one step record: fixed-width (a call with argc arguments rides
 * argc+4 words; the stream is a flat word array and the runner
 * walks it with the pc) */
typedef struct {
    uint64_t kind;
    uint64_t target;      /* CALL: the Face id or slot */
    uint64_t cond;        /* BRANCH: the condition object id */
    uint64_t then_idx;    /* BRANCH */
    uint64_t else_idx;    /* BRANCH */
    uint64_t idx;         /* JUMP: the target pc */
    uint64_t argc;        /* CALL: how many arguments */
    uint64_t result;      /* CALL: where the answer lands */
} pymergetic_rxf_intrinsic_flow_step_t;

/* the words one step of each kind rides in the stream (the flat
 * word array of the Impl payload): call = 4 + argc, branch = 4,
 * jump = 2, return = 1. The pc walks in words. */
static inline size_t pymergetic_rxf_intrinsic_flow_step_words(
    const pymergetic_rxf_intrinsic_flow_step_t *s
) {
    switch (s->kind) {
    case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL:
        return 4u + (size_t)s->argc;
    case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH:
        return 4u;
    case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_JUMP:
        return 2u;
    case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_RETURN:
        return 1u;
    default:
        return 0u; /* an unknown kind names no words */
    }
}

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* PYMERGETIC_RXF_INTRINSIC_FLOW_PACKAGE_H */
