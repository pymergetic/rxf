/* pymergetic.rxf.intrinsic.flow.step — the unit.
 *
 * The header is the ABI (step.h); this unit includes it and the
 * doors it calls: the lookup door of index (an object id to its
 * offset), the shared header walk of core (the object's payload
 * word place), the word doors' arithmetic.
 */
#include "pymergetic/rxf/intrinsic/flow/step.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

/* read one payload word of the value object the id names — the
 * variable IS an object law: every reference is an id, the word
 * sits at the object's payload place */
static int value_word(
    uint8_t *band, size_t band_len, uint64_t id, uint64_t *out_word
) {
    size_t off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, id, &off) != 0) {
        return -1; /* the object is not in the table */
    }
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, off), &lay
        )
        != 0) {
        return -1;
    }
    if (lay.payload_bytes < 8u) {
        return -1; /* a value object holds one word */
    }
    *out_word = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, off + lay.payload_off), 8u
    );
    return 0;
}

/* write one payload word into the object the id names */
static int value_word_write(
    uint8_t *band, size_t band_len, uint64_t id, uint64_t v
) {
    size_t off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, id, &off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, off), &lay
        )
        != 0) {
        return -1;
    }
    if (lay.payload_bytes < 8u) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_word_write(
        pymergetic_rxf_intrinsic_core_ptr_add_mut(band, off + lay.payload_off), 8u, v
    );
    return 0;
}

int pymergetic_rxf_intrinsic_flow_step(
    uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words, size_t pc,
    uint64_t answer, pymergetic_rxf_intrinsic_flow_stepped_t *out
) {
    if (steps == 0 || pc >= steps_words) {
        return -1; /* the pc walks the stream */
    }
    uint64_t kind = steps[pc];
    out->ended = 0;
    out->result = 0u;
    switch (kind) {
    case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL: {
        /* word 1: target; word 2: argc; words 3..: the argument
         * object ids; word 3+argc: the result object id */
        uint64_t argc = (pc + 2u < steps_words) ? steps[pc + 2u] : 0u;
        if (pc + 4u + argc > steps_words) {
            return -1; /* the stream ends inside the call */
        }
        uint64_t result_id = steps[pc + 3u + argc];
        /* the answer lands in the result object (the bind is the
         * caller's business this round — flow.md's door list) */
        if (value_word_write(band, band_len, result_id, answer) != 0) {
            return -1;
        }
        out->result = answer;
        out->pc = pc + 4u + argc;
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH: {
        if (pc + 4u > steps_words) {
            return -1;
        }
        uint64_t cond_id = steps[pc + 1u];
        uint64_t then_idx = steps[pc + 2u];
        uint64_t else_idx = steps[pc + 3u];
        uint64_t cond = 0u;
        if (value_word(band, band_len, cond_id, &cond) != 0) {
            return -1;
        }
        out->pc = (cond != 0u) ? then_idx : else_idx;
        if (out->pc > steps_words) {
            return -1; /* the branch names a word past the stream */
        }
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_JUMP: {
        if (pc + 2u > steps_words) {
            return -1;
        }
        uint64_t idx = steps[pc + 1u];
        if (idx > steps_words) {
            return -1;
        }
        out->pc = idx;
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_RETURN: {
        out->ended = 1;
        out->pc = steps_words; /* the stream end */
        return 0;
    }
    default:
        return -1; /* an unknown kind: refused */
    }
}
