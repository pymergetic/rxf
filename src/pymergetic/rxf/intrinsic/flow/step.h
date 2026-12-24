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
 * ROUND D6 — THE STEP CACHE (the find_cached precedent): the
 * door's CALL and BRANCH kinds resolve an object id per step —
 * index_lookup then the header walk, the same per-step cost the
 * runner's own context caches already took off ITS hot path
 * (P1). A caller that steps a stream in a loop (a debugger, a
 * tracer, a proof harness — the door's own tests) pays the walk
 * again on every step; step_cached rides the CALLER'S cache the
 * same law find_cached rides: id -> offset -> layout, a plain
 * array in the CALLER'S frame, no statics (the thread law), the
 * same answers, the same refusals. THE PREMISE the cache stands
 * on: the objects' places and headers are immutable while the
 * caller holds no writer lock (the format's own law — the writer
 * lays fresh objects, never edits a standing header); the
 * PAYLOAD WORDS stay uncached (the CALL writes the result word,
 * the BRANCH reads the condition word — both read fresh through
 * the remembered place). The old door stays, ABI unchanged
 * (the runner may switch when it proves safe).
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_H
#define PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_H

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

/* ROUND D6 — THE STEP CACHE'S ROOM (the caller holds it, one per
 * stepping pass; zero it — step_cache_init does it — then hand
 * the same struct to every step_cached call of the pass). */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CACHE 16u

typedef struct {
    uint64_t id;        /* the remembered object id (UINT64_MAX: unused) */
    size_t off;         /* its band offset */
    size_t payload_off; /* its payload word's place: off + the layout's own answer */
    int has_payload;    /* 0 when the object carries no 8-byte payload (never a hit) */
} pymergetic_rxf_intrinsic_flow_step_entry_t;

typedef struct {
    pymergetic_rxf_intrinsic_flow_step_entry_t
        entries[PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CACHE];
    size_t cursor; /* the round-robin hand (the oldest parts first) */
} pymergetic_rxf_intrinsic_flow_step_cache_t;

/* Zero the cache (a fresh stepping pass). */
void pymergetic_rxf_intrinsic_flow_step_cache_init(
    pymergetic_rxf_intrinsic_flow_step_cache_t *cache
);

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

/* ROUND D6 — the cache-aware step: the same law, the same
 * answers, the same refusals as pymergetic_rxf_intrinsic_flow_step
 * — the id resolutions (the CALL's result object, the BRANCH's
 * condition object) consult the CALLER'S cache first; a miss
 * walks the band and fills a slot. A cache NULL names the plain
 * door (the honest fallback). The payload words stay fresh: the
 * write and the read run through the remembered place, never a
 * remembered word. */
int pymergetic_rxf_intrinsic_flow_step_cached(
    uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words, size_t pc,
    uint64_t answer, pymergetic_rxf_intrinsic_flow_step_cache_t *cache,
    pymergetic_rxf_intrinsic_flow_stepped_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::flow {
using stepped_t = pymergetic_rxf_intrinsic_flow_stepped_t;
using step_cache_t = pymergetic_rxf_intrinsic_flow_step_cache_t;

inline constexpr size_t step_cache = PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CACHE;

static inline int step(uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words,
                       size_t pc, uint64_t answer, stepped_t &out) {
    return pymergetic_rxf_intrinsic_flow_step(band, band_len, steps, steps_words, pc, answer,
                                              &out);
}

static inline void step_cache_init(step_cache_t &cache) {
    pymergetic_rxf_intrinsic_flow_step_cache_init(&cache);
}

static inline int step_cached(uint8_t *band, size_t band_len, const uint64_t *steps,
                              size_t steps_words, size_t pc, uint64_t answer,
                              step_cache_t &cache, stepped_t &out) {
    return pymergetic_rxf_intrinsic_flow_step_cached(
        band, band_len, steps, steps_words, pc, answer, &cache, &out
    );
}
} /* namespace pymergetic::rxf::intrinsic::flow */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_H */
