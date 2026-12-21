/* pymergetic.rxf.intrinsic.flow.run — the unit.
 *
 * The header is the ABI (run.h); this unit includes it and the
 * step door it loops over (the same law as the reader cluster:
 * band_walk loops band_open's step arithmetic — the door is the
 * loop's body).
 */
#include "pymergetic/rxf/intrinsic/flow/run.h"

#include "pymergetic/rxf/intrinsic/flow/step.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_flow_run(
    uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words,
    uint64_t (*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx),
    void *ctx, size_t max_steps, pymergetic_rxf_intrinsic_flow_ran_t *out
) {
    size_t pc = 0u;
    size_t ran = 0u;
    uint64_t last = 0u;
    while (pc < steps_words) {
        if (ran >= max_steps) {
            return -1; /* the cap: a malformed stream cannot spin */
        }
        /* the call step's answer: the caller's stand-in for the
         * resolved callee (the live bind is round 12's tree walk) */
        uint64_t answer = 0u;
        if (steps[pc] == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL) {
            if (pc + 2u >= steps_words) {
                return -1;
            }
            uint64_t argc = steps[pc + 2u];
            if (pc + 3u + argc >= steps_words) {
                return -1;
            }
            uint64_t target = steps[pc + 1u];
            answer = answer_for(target, &steps[pc + 3u], (unsigned)argc, ctx);
        }
        pymergetic_rxf_intrinsic_flow_stepped_t one;
        if (pymergetic_rxf_intrinsic_flow_step(
                band, band_len, steps, steps_words, pc, answer, &one
            )
            != 0) {
            return -1;
        }
        ++ran;
        last = one.result;
        if (one.ended != 0) {
            out->steps_run = ran;
            out->ended = 1;
            out->last_word = last;
            return 0;
        }
        pc = one.pc;
    }
    /* the stream ended without a return: an implicit return */
    out->steps_run = ran;
    out->ended = 0;
    out->last_word = last;
    return 0;
}
