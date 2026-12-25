/* pymergetic.rxf.intrinsic.flow.run — the runner loop (flow.md —
 * the runner): ONE intrinsic that walks a composed function's
 * step stream.
 *
 * Machine code can only call machine code; a composed function
 * has none — this door is the floor's answer. The loop is the
 * step door in a circle.
 *
 * THE BIND LAW (code.md — Run; flow.md — The bind law: one step
    10| * kind, two resolutions). Round 12 keeps the answer_for
 * parameter UNCHANGED and resolves the LIVE BIND FIRST, inside
 * the runner: a call target that resolves as a composed Face
 * (lookup -> version.face.current -> Impl -> payload IS the
 * stream) runs THROUGH the band, in the SAME runner call
 * (flow.md: "no nesting of runners"); a target that does not
 * resolve live falls to the SLOT PATH, answered two ways:
 *
 *   - ROUND 15, THE OPERATOR SLOTS: the CURRENT Impl (the one
 *     whose stream the runner is walking) carries code.alias.
 *     count pairs (slot, Impl id) — the alias-table law of
 *     code.md. The runner reads the pair of the target slot,
 *     binds the door's Impl LIVE (version.face.current of the
 *     Impl's bind names the door's current edition — a re-point
 *     changes the answer with the bytes unchanged), picks the
 *     binary for the running arch from code.binary.count, pins
 *     the Binary (code.use.count +1), CALLS the entry with the
 *     resolved words, unpins on the way back. The operator
 *     argument doors take WORDS (word.add: a, b) or PLACES
 *     (field.get: at, width — the body-split law of the op
 *     cluster): the runner resolves the argument OBJECTS
 *     through the index pairs and the field objects' layout
 *     words, the door's binary does the arithmetic.
 *   - the answer_for stand-in stays for the callers that mix in
 *     NON-operator intrinsics (the tests' python answers, the
 *     doors not yet on the band).
 *
 * THE SLOT-VS-FACE DISAMBIGUATION LAW (the fork the docs leave
 * open, one reading picked): a call target is a SLOT when the
 * CURRENT Impl's alias table carries that slot number; the live
 * lookup refuses a slot word (a slot is a small number, the
 * index pairs never hold it — the pair table walks real ids),
 * so the order is honest: live bind first, then the alias pair
 * of the target, then answer_for. A Face id that happens to
 * collide with a slot number cannot shadow: the alias pairs on
 * the composed Impl are laid for the slots ITS stream uses, and
 * the stream's slot words are exactly the lowering's operator
 * slots (lower.h — the operator slots), never Face ids.
 *
 * THE ARGV BIND (round 16 — the composed call's argument law):
 * a composed call's argv words name the CALLER'S argument
 * objects; the callee's parameters are the first N named frame
 * objects under its Impl (after the reserved recursion/status
 * pair — lower.h's convention, hold.inst.count carries N). The
 * runner reads each argument object's payload word and writes it
 * into the callee's param frame object at the SAME position, at
 * the moment of the live bind — the caller's words cross the
 * call through the band, never a machine register.
 *
 * TAIL RECURSION (language.md — `recursion tail`): a self-call
 * rides the SAME continuation chain — every call parks one
 * frame, every return pops it; the machine stack never grows.
 * The chain's depth cap (FLOW_MAX_CONTINUATIONS) is the honest
 * limit a tail-recursive graph respects by its declared bound.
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
 * ROUND P2B — THE CONTINUATION POOL (flow.md — The
 * continuation pool): the chain's frames are a POOL in the run
 * context, not a fresh mint per call — the push at a composed
 * call TAKES a pooled frame, the pop at the return GIVES it
 * back, the next call takes the same storage again (a frame
 * below the pool's high-water mark is a reused frame). The
 * depth cap keeps its exact semantics and every answer stays
 * byte-identical: the pool is a performance law, never a
 * semantics change.
 *
 * ROUND P2B — THE EXECUTABLE PAGE CACHE (flow.md — the runner;
 * run.c's header comment spells the premise): the operator
 * jump's host half copies a Binary's payload to an executable
 * page; the run context CACHES those pages keyed by the Binary
 * id — a Binary's payload never changes while it stands, so a
 * cached page holds exactly the bytes the band names, and a
 * re-point binds a different Binary (a different id, a
 * different page; the repoint proof passes through the cache).
 * THE PIN LAW IS UNTOUCHED: code.use.count +1 before the jump,
 * -1 after, every call — the cache never absorbs the pin. The
 * pages die with the run: the run context is stack in the
 * runner's frame (the thread law) and every loop exit releases
 * them — no page outlives the run.
 *
 * THE ARCH OF THE RUN (round 15): the runner calls the door
 * binaries for the arch the caller names (arch 40, x86_64, this
 * round; the band's arch objects are the later wiring). The
 * entry word of the Binary is an offset into its payload — the
 * runner copies the payload bytes to a fresh executable page,
 * enters at the entry, and calls the SysV signature
 * u64(u64, u64, u64) the door binaries carry (emit.h — the
 * emitted entry takes its arguments in rdi, rsi, rdx).
 *
 * ROUND T1 — THE TIER: THE PROMOTION RECOGNITION. A composed
 * Impl may carry BOTH a step-stream payload AND a binary pair
 * for the running arch — the promotion driver's shape (flow.md —
 * The tier): tier.code.word names it (caps 8 bit 2: 0 stream,
 * 1 native, 2 auto — bit-map.md, commit dafc8a9). The live bind
 * reads that Impl: when the binary pair names the arch AND the
 * tier word says 1 (native), the runner does NOT walk the
 * stream — it enters the promoted body through the operator
 * doors' own mechanics (pin, page, call, unpin): the same
 * u64(band, band_len, impl_off, arch_id, ctx) entry the tier
 * emit lays (compiler/tier.h). THE FACE RESOLVES LIVE, THE BODY
 * IS NATIVE — the hybrid the bind law promises: a current move
 * back to the stream Impl (tier 0) walks the stream again on
 * the very next call; the bytes of neither Impl change. The
 * body runs OUTSIDE the continuation pool (its own machine
 * frame), so the argv bind crosses first and the last word
 * comes back in rax.
 *
 * ROUND T2 — THE PROMOTED BODY CALLS COMPOSED CALLEES (flow.md —
 * The tier): the emit's CALL steps no longer refuse a Face-id
 * target — every CALL steps back through the BRIDGE, the bridge
 * reads the target and forks: a slot 0..15 resolves through the
 * CURRENT Impl's alias table (T1's law), a Face id resolves
 * through the LIVE BIND (version.face.current read EVERY call —
 * the re-point law holds through the promotion), binds the argv
 * words through the callee's param frames and runs the callee's
 * own shape — a stream edition through the runner's own loop, a
 * promoted edition through the native entry. THE BRIDGE-PER-
 * CALL COST IS THE HONEST FLOOR (the perf record's T2 row): a
 * composed callee pays one C hop more than a slot callee; the
 * answers stay byte-identical through any re-point of the
 * callee, in both directions.
 *
 * ROUND DS — THE DOOR SHAPE: the third callee shape. After the
 * Face -> current-Impl hop, an Impl that carries a binary pair,
 * NO tier word (not the native edition) and code.door.argv set
 * (caps 8 bit 4) is a DOOR: the runner calls the door's OWN C
 * ABI, driven by the four shape words on the Impl (bit-map.md —
 * The door shape):
 *   - code.door.argv: how many CALL-argv words cross as value
 *     words, positionally into rdx, rcx, r8, r9 — rdi/rsi are
 *     ALWAYS the band and its length, the runner's own;
 *   - code.door.scratch: 0 a fixed ONE-word scratch out-pointer
 *     rides the register after the value words; a nonzero value
 *     names the 1-based argv position holding the ELEMENT COUNT
 *     (the runner answers a stack buffer, capped 16 words);
 *   - code.door.inout: the 1-based argv position whose value
 *     word is written BACK after the call (0 none);
 *   - code.door.answer: 0 the door's rax lands in the CALL's
 *     result object; 1 Scratch[0] lands there and a nonzero rax
 *     REFUSES the call (the same refusal any refused hop
 *     answers).
 * The pin law holds (use.count +1/-1 around the jump, the
 * operator doors' own mechanics); the runner IS the caller — no
 * bridge for this hop. The door binary's INTERNAL calls still
 * ride the baked bridge (the seat's service). The tier bridge's
 * composed fork mirrors the recognition, so a promoted caller
 * also resolves doors. The answer_for stand-in stays for the
 * doors whose shapes are not on the band (a stream callee that
 * needs it keeps the old path).
 *
 * ROUND T1 — THE HEAT: every run_of of a COMPOSED body counts
 * — code.use.count +1 on the stream Impl at the run's start,
 * MONOTONIC, never unpinned (the +1/-1 pin pair is the BINARY's
 * holder count; this word is the RUN count — the heat signal
 * the promotion driver reads, use.md's word under the tier's
 * policy). A use.count word ABSENT means no heat is counted
 * (bands whose composed Impls carry no word keep their answers;
 * the promote door refuses them).
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_FLOW_RUN_H
#define PYMERGETIC_RXF_INTRINSIC_FLOW_RUN_H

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

/* ROUND T1 — the promotion's heat threshold: the use.count a
 * composed Impl must show before the promote door emits. The
 * tour's fold runs ~1500 steps per call — a thousand runs is
 * the honest "hot" (the same magnitude a JIT tier picks for its
 * first tier; the number is a policy word, not a format law —
 * the driver is the only reader). */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_PROMOTE_HEAT 1000u

/* the answer of a promotion: the pieces the driver laid */
typedef struct {
    uint64_t impl_id;   /* the new native Impl's id */
    size_t impl_off;    /* where it landed */
    uint64_t binary_id; /* the Binary the emit produced */
    size_t binary_off;  /* where it landed */
    size_t frontier;    /* the band's frontier after the lay */
} pymergetic_rxf_intrinsic_flow_promoted_t;

/* ROUND T2 — THE PROMOTION DRIVER (flow.md — The tier): run the
 * tier's whole law for one Face: read the current Impl, refuse
 * when it is not a hot composed body (code.use.count >= the
 * threshold — AUTO NEVER BYPASSES HEAT — a step-stream payload,
 * no binary yet, tier word not 1: the word names who may pull
 * the trigger, 0/absent the stream, 2 AUTO — the driver's pass
 * may fire without an explicit caller's intent, 1 the
 * already-native mark the driver never re-promotes); refuse an
 * arch the stream-emit does not lay (x86_64, aarch64 and wasm32
 * — T3 grew the second back end, W3 the third: the wasm arm's
 * Binary payload is a WASM module, the cuts the module arm
 * carries are flow.md's own); emit the stream to the arch's
 * bytes (compiler/tier.h — the arch fork, the step chain as
 * native dispatch); lay a Binary carrying the bytes; edition.make
 * a new Impl (pair list: the binary pair, tier word 1, use.count
 * 0 — the stream Impl keeps its bytes); move version.face.
 * current. The NEXT run enters the promoted body; the answers
 * stay byte-identical. Returns 0 on success; -1 on any refused
 * hop (not hot, no stream, already promoted, the arch has no
 * stream-emit back end, the band lacks room). */
int pymergetic_rxf_intrinsic_flow_promote(uint8_t *band, size_t band_len, size_t *io_frontier,
                                          uint64_t face_id, uint64_t arch_id,
                                          pymergetic_rxf_intrinsic_flow_promoted_t *out);

/* the answer of a run */
typedef struct {
    size_t steps_run;   /* how many steps executed */
    int ended;          /* 1 when the stream returned */
    uint64_t last_word; /* the last result word that landed */
} pymergetic_rxf_intrinsic_flow_ran_t;

/* Run the stream from pc 0. The bind order (the law above): a
 * call target that resolves as a composed Face runs THROUGH the
 * band (the continuation chain carries the caller's frame); a
 * target the CURRENT Impl's alias table carries as a slot runs
 * through the OPERATOR DOOR'S BINARY (bind live, pin, call,
 * unpin — code.md's four steps, the arch the caller names);
 * anything else falls to answer_for — the caller's stand-in
 * for the intrinsics not yet on the band. answer_for NULL names
 * a pure composition: an unresolved target refuses the run.
 * A step cap (max_steps) keeps a malformed stream from spinning
 * forever. Returns 0 on success; -1 on a malformed step, a
 * missing object, the cap or the continuation depth. */
int pymergetic_rxf_intrinsic_flow_run(
    uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words,
    uint64_t (*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx),
    void *ctx, size_t max_steps, pymergetic_rxf_intrinsic_flow_ran_t *out);

/* Run the stream for a named arch — the operator-door bind of
 * the law above (round 15): the slot targets call their door's
 * binary for this arch. Same law, same answers, same refusals
 * as pymergetic_rxf_intrinsic_flow_run. */
int pymergetic_rxf_intrinsic_flow_run_arch(
    uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words,
    uint64_t (*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx),
    void *ctx, size_t max_steps, uint64_t arch_id, pymergetic_rxf_intrinsic_flow_ran_t *out);

/* Run a lowered function FROM THE BAND (round 15 — the whole
 * program door): the Impl's payload IS the stream, its alias
 * table IS the top-level table — the slot calls resolve through
 * the operator doors for the arch the caller names, a target
 * that names a DOOR Face resolves through the runner's own door
 * path (round DS — the shape words on the door's Impl), the
 * non-operator, non-door targets fall to answer_for. This is the
 * door a lowered .rx module runs through: no stand-in, the whole
 * thing on the band. Returns 0 on success; -1 on a malformed
 * Impl, a refused hop, the cap or the depth. */
int pymergetic_rxf_intrinsic_flow_run_of(
    uint8_t *band, size_t band_len, uint64_t impl_id,
    uint64_t (*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx),
    void *ctx, size_t max_steps, uint64_t arch_id, pymergetic_rxf_intrinsic_flow_ran_t *out);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::flow {
using ran_t = pymergetic_rxf_intrinsic_flow_ran_t;
using promoted_t = pymergetic_rxf_intrinsic_flow_promoted_t;

inline constexpr size_t max_continuations = PYMERGETIC_RXF_INTRINSIC_FLOW_MAX_CONTINUATIONS;
inline constexpr uint64_t promote_heat = PYMERGETIC_RXF_INTRINSIC_FLOW_PROMOTE_HEAT;

static inline int promote(uint8_t *band, size_t band_len, size_t &frontier, uint64_t face_id,
                          uint64_t arch_id, promoted_t &out) {
    return pymergetic_rxf_intrinsic_flow_promote(band, band_len, &frontier, face_id, arch_id, &out);
}

static inline int run(uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words,
                      uint64_t (*answer_for)(uint64_t, const uint64_t *, unsigned, void *),
                      void *ctx, size_t max_steps, ran_t &out) {
    return pymergetic_rxf_intrinsic_flow_run(band, band_len, steps, steps_words, answer_for, ctx,
                                             max_steps, &out);
}
static inline int run_arch(uint8_t *band, size_t band_len, const uint64_t *steps,
                           size_t steps_words,
                           uint64_t (*answer_for)(uint64_t, const uint64_t *, unsigned, void *),
                           void *ctx, size_t max_steps, uint64_t arch_id, ran_t &out) {
    return pymergetic_rxf_intrinsic_flow_run_arch(band, band_len, steps, steps_words, answer_for,
                                                  ctx, max_steps, arch_id, &out);
}
static inline int run_of(uint8_t *band, size_t band_len, uint64_t impl_id,
                         uint64_t (*answer_for)(uint64_t, const uint64_t *, unsigned, void *),
                         void *ctx, size_t max_steps, uint64_t arch_id, ran_t &out) {
    return pymergetic_rxf_intrinsic_flow_run_of(band, band_len, impl_id, answer_for, ctx, max_steps,
                                                arch_id, &out);
}
} /* namespace pymergetic::rxf::intrinsic::flow */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_FLOW_RUN_H */
