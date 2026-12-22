/* pymergetic.rxf.intrinsic.flow.run — the unit.
 *
 * The header is the ABI (run.h); this unit includes it and the
 * step door it loops over (the same law as the reader cluster:
 * band_walk loops band_open's step arithmetic — the door is the
 * loop's body). The live bind (run.h — the bind law) resolves
 * a composed callee through the band: lookup the Face,
 * version.face.current names the Impl, the Impl's payload IS
 * the callee's stream, the SAME loop runs it.
 */
#include "pymergetic/rxf/intrinsic/flow/run.h"

#include "pymergetic/rxf/intrinsic/flow/__init__.h"

#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/flow/step.h"
#include "pymergetic/rxf/intrinsic/index/lookup.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

/* one continuation frame of the chain (run.h — the continuation
 * law): the caller's stream, the pc after the call, the result
 * object the callee's answer lands in. */
typedef struct {
    const uint64_t *steps;    /* the caller's stream */
    size_t steps_words;       /* its length in words */
    size_t pc;                /* where the caller resumes */
    uint64_t result_id;       /* where the answer lands */
} pymergetic_rxf_intrinsic_flow_frame_t;

/* THE LIVE BIND (run.h): resolve a call target through the band.
 * The target is a Face id; version.face.current names the live
 * Impl; the Impl's payload is the callee's step stream. Answers
 * the stream and its length; -1 when any hop refuses (the id
 * does not resolve, the Face carries no current, the Impl holds
 * no payload — an intrinsic callee answers a binary, not a
 * stream: refused by THIS door, the slot path runs it). */
static int live_bind(
    uint8_t *band, size_t band_len, uint64_t face_id,
    const uint64_t **out_steps, size_t *out_words
) {
    /* the Face by id */
    size_t face_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, face_id, &face_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t face;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, face_off), &face
        )
        != 0) {
        return -1;
    }

    /* version.face.current names the live Impl (code.md — Run) */
    uint8_t c4 = pymergetic_rxf_intrinsic_core_caps_get(&face.header, 4u);
    if ((c4 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT) == 0u) {
        return -1; /* the Face carries no current word */
    }
    size_t place;
    if (pymergetic_rxf_intrinsic_core_word_place(
            &face, 4u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS4_VERSION_FACE_CURRENT, &place
        )
        != 0) {
        return -1;
    }
    uint64_t impl_id = pymergetic_rxf_intrinsic_core_word_read(
        pymergetic_rxf_intrinsic_core_ptr_add(band, face_off + place), 8u
    );

    /* the Impl by id */
    size_t impl_off = 0u;
    if (pymergetic_rxf_intrinsic_index_lookup(band, band_len, impl_id, &impl_off) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off), &impl
        )
        != 0) {
        return -1;
    }

    /* an intrinsic callee carries a binary — this door runs
     * streams (flow.md: "a composed target has no binary: it has
     * steps"); the binary pair names the slot path, not this one */
    uint8_t c7 = pymergetic_rxf_intrinsic_core_caps_get(&impl.header, 7u);
    if ((c7 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_COUNT) != 0u) {
        return -1; /* an intrinsic Impl: the live bind of THIS door
                    * refuses — core.call's four steps run it */
    }
    /* an intrinsic carrying code.source.text is likewise not a
     * stream; the honest check is the payload: a composed Impl's
     * payload is its whole body */
    if (impl.payload_bytes < 8u || (impl.payload_bytes & 7u) != 0u) {
        return -1; /* no stream (or not word-aligned): refused */
    }
    *out_steps = (const uint64_t *)pymergetic_rxf_intrinsic_core_ptr_add(
        band, impl_off + impl.payload_off
    );
    *out_words = impl.payload_bytes / 8u;
    return 0;
}

int pymergetic_rxf_intrinsic_flow_run(
    uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words,
    uint64_t (*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx),
    void *ctx, size_t max_steps, pymergetic_rxf_intrinsic_flow_ran_t *out
) {
    /* the continuation chain (run.h): the frames park in this
     * runner's own array — the parkable band objects are a later
     * round's laying of the same chain */
    pymergetic_rxf_intrinsic_flow_frame_t frames[PYMERGETIC_RXF_INTRINSIC_FLOW_MAX_CONTINUATIONS];
    size_t depth = 0u;

    /* the current stream — the loop never nests: a composed call
     * switches this pointer, return switches it back */
    const uint64_t *cur = steps;
    size_t cur_words = steps_words;
    size_t pc = 0u;

    size_t ran = 0u;
    uint64_t last = 0u;
    for (;;) {
        if (pc >= cur_words) {
            /* the stream ended without a return: an implicit
             * return — pop the chain or finish */
            if (depth == 0u) {
                out->steps_run = ran;
                out->ended = 0;
                out->last_word = last;
                return 0;
            }
            /* a caller's stream cannot end inside its callee's
             * run: the continuation names a pc inside it */
            return -1;
        }
        if (ran >= max_steps) {
            return -1; /* the cap: a malformed stream cannot spin */
        }
        uint64_t kind = cur[pc];
        uint64_t answer = 0u;
        if (kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL) {
            if (pc + 2u >= cur_words) {
                return -1;
            }
            uint64_t argc = cur[pc + 2u];
            if (pc + 3u + argc >= cur_words) {
                return -1;
            }
            uint64_t target = cur[pc + 1u];
            /* THE BIND ORDER (run.h — the bind law): the live bind
             * first — a target that resolves as a composed Face
             * runs THROUGH the band; when it refuses (not a Face,
             * no current, an intrinsic Impl), the caller's
             * answer_for stand-in answers the slot path. No
             * stand-in and no live resolution: refused. */
            const uint64_t *callee = 0;
            size_t callee_words = 0u;
            if (live_bind(band, band_len, target, &callee, &callee_words) == 0) {
                if (depth >= PYMERGETIC_RXF_INTRINSIC_FLOW_MAX_CONTINUATIONS) {
                    return -1; /* the continuation depth cap */
                }
                frames[depth].steps = cur;
                frames[depth].steps_words = cur_words;
                frames[depth].pc = pc + 4u + argc;
                frames[depth].result_id = cur[pc + 3u + argc];
                ++depth;
                cur = callee;
                cur_words = callee_words;
                pc = 0u;
                ++ran; /* the call step executed: it became the switch */
                continue;
            }
            if (answer_for != 0) {
                answer = answer_for(target, &cur[pc + 3u], (unsigned)argc, ctx);
            } else {
                return -1; /* neither bind resolves the target */
            }
        }
        pymergetic_rxf_intrinsic_flow_stepped_t one;
        if (pymergetic_rxf_intrinsic_flow_step(
                band, band_len, cur, cur_words, pc, answer, &one
            )
            != 0) {
            return -1;
        }
        ++ran;
        /* THE ANSWER-WORD LAW: only a word-producing step updates
         * the answer — a CALL's answer (the stand-in word or,
         * behind a live call, the callee's RETURN below). BRANCH
         * and JUMP move the pc, RETURN ends: none answers a word,
         * none clobbers the computed one (the callee's answer is
         * the last word ITS stream computed). */
        if (kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL) {
            last = one.result;
        }
        if (one.ended != 0) {
            if (depth != 0u) {
                /* RETURN: pop the continuation — the callee's
                 * answer word lands in the caller's result object
                 * and the caller's loop resumes at its pc */
                --depth;
                uint64_t result_id = frames[depth].result_id;
                if (pymergetic_rxf_intrinsic_flow_value_word_write(
                        band, band_len, result_id, last
                    )
                    != 0) {
                    return -1;
                }
                cur = frames[depth].steps;
                cur_words = frames[depth].steps_words;
                pc = frames[depth].pc;
                continue;
            }
            out->steps_run = ran;
            out->ended = 1;
            out->last_word = last;
            return 0;
        }
        pc = one.pc;
    }
}
