/* pymergetic.rxf.intrinsic.flow.step — the unit.
 *
 * The header is the ABI (step.h); this unit includes it and the
 * package face (the value-object word helpers — the same law the
 * runner follows: a variable IS an object, its word sits at the
 * payload place).
 *
 * ROUND D6 — THE STEP CACHE (the header spells the law): the
 * id->place resolutions ride the caller's cache; the unit keeps
 * no static state (the thread law). The two doors answer
 * byte-identically: the cached walk shares the plain door's
 * shape, only the resolution hops differ.
 */
#include "pymergetic/rxf/intrinsic/flow/step.h"

#include "pymergetic/rxf/intrinsic/flow/__init__.h"
#include <stddef.h>
#include <stdint.h>

/* ROUND D6 — the remembered place of an object's payload word:
 * consult the cache; a miss walks the band (index_lookup + the
 * header walk) and fills the next slot. Returns 0 on success;
 * -1 when the id does not resolve or the payload holds no word.
 * The WORD itself is never remembered — only the place. */
static int cached_payload_place(
    const uint8_t *band, size_t band_len, pymergetic_rxf_intrinsic_flow_step_cache_t *cache,
    uint64_t id, size_t *out_place
) {
    for (size_t i = 0u;
         i < PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CACHE && cache != 0; ++i) {
        const pymergetic_rxf_intrinsic_flow_step_entry_t *e = &cache->entries[i];
        if (e->id == id && e->id != UINT64_MAX && e->has_payload != 0) {
            *out_place = e->payload_off;
            return 0; /* the hit: the place, never the word */
        }
    }
    /* the miss: the plain door's own walk */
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
        return -1; /* a value object holds one word */
    }
    *out_place = off + lay.payload_off;
    /* the fill: the oldest entry parts first (a miss may land) */
    if (cache != 0) {
        pymergetic_rxf_intrinsic_flow_step_entry_t *slot = &cache->entries[cache->cursor];
        cache->cursor =
            (cache->cursor + 1u) % PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CACHE;
        slot->id = id;
        slot->off = off;
        slot->payload_off = off + lay.payload_off;
        slot->has_payload = 1;
    }
    return 0;
}

void pymergetic_rxf_intrinsic_flow_step_cache_init(
    pymergetic_rxf_intrinsic_flow_step_cache_t *cache
) {
    for (size_t i = 0u; i < PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CACHE; ++i) {
        cache->entries[i].id = UINT64_MAX;
        cache->entries[i].off = 0u;
        cache->entries[i].payload_off = 0u;
        cache->entries[i].has_payload = 0;
    }
    cache->cursor = 0u;
}

int pymergetic_rxf_intrinsic_flow_step_cached(
    uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words, size_t pc,
    uint64_t answer, pymergetic_rxf_intrinsic_flow_step_cache_t *cache,
    pymergetic_rxf_intrinsic_flow_stepped_t *out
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
        /* the answer lands in the result object through the
         * remembered place (the cache's own law: the WORD is
         * written fresh, the place may be remembered) */
        size_t place = 0u;
        if (cached_payload_place(band, band_len, cache, result_id, &place) != 0) {
            return -1;
        }
        pymergetic_rxf_intrinsic_core_word_write(
            pymergetic_rxf_intrinsic_core_ptr_add_mut(band, place), 8u, answer
        );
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
        /* the condition word reads fresh through the remembered
         * place — the store another step wrote is visible */
        size_t place = 0u;
        if (cached_payload_place(band, band_len, cache, cond_id, &place) != 0) {
            return -1;
        }
        uint64_t cond = pymergetic_rxf_intrinsic_core_word_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, place), 8u
        );
        out->pc = (cond != 0u) ? then_idx : else_idx;
        if (out->pc > steps_words) {
            return -1; /* the branch names a word past the stream */
        }
        return 0;
    }
    default:
        /* JUMP and RETURN name no object: the plain door's own
         * arithmetic — the cached door shares it verbatim */
        return pymergetic_rxf_intrinsic_flow_step(
            band, band_len, steps, steps_words, pc, answer, out
        );
    }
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
        /* the answer lands in the result object (the callee's
         * word — the runner's bind law answers it) */
        if (pymergetic_rxf_intrinsic_flow_value_word_write(band, band_len, result_id, answer)
            != 0) {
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
        if (pymergetic_rxf_intrinsic_flow_value_word(band, band_len, cond_id, &cond) != 0) {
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
