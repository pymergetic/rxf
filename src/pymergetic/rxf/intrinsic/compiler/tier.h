/* pymergetic.rxf.intrinsic.compiler.tier — the step stream to
 * PIC bytes: the tier's emit back end (T1; the arch fork T3,
 * the wasm arm W3).
 *
 * The compiler compiles C DOOR SOURCES (emit.h — the tree to
 * PIC bytes). This leaf is the MISSING BACK END the tier names:
 * a COMPOSED Impl's step stream (flow/__init__.h — the four step
 * kinds as u64 words) to machine code. ROUND T3 grew the second
 * arch: tier_emit_arch dispatches on the arch object's NAME
 * (S6) — x86_64 (T1/T2's emitter, unchanged) and aarch64 (the
 * AAPCS64 law, x19..x26 the dispatch loop's own registers, cbnz
 * the branch fork, x30 the spilled link register). ROUND W3
 * closes the trilogy: the third arm answers wasm32 — a promoted
 * body on wasm32 is a WASM MODULE (the door-body emit's own law,
 * emit.c — the module envelope: type/function/memory/export/
 * code sections, the magic 00 61 73 6d), whose exported function
 * IS the entry: THE DISPATCH LOOP AS WASM (br_table landing
 * pads, the pc a local, RETURN the function end), THE VALUE-
 * WORD WALK AS WASM (place_of: the argv/result/cond
 * resolutions spelled as in-module bytecode — there is no host
 * C on the wasm seat, so the module's own functions carry the
 * band walk), and the operator doors reached through the
 * module's IMPORT TABLE (one import per distinct slot the
 * stream calls — the runtime binds the door module at
 * instantiation, the LAWFUL shape; a Face-id CALL target and
 * the field doors are the honest cuts this round, flow.md —
 * The honest cuts). The promoted body is laid beside the
 * stream as a new Impl edition's Binary (flow.md — The tier):
 * the Binary's payload IS the module, entry 0 (the export names
 * the entry, the seat's wasm runtime resolves it).
 *
 * WHAT RUNS NATIVE, WHAT CALLS BACK (the honest first cut,
 * flow.md — The tier): the DISPATCH LOOP is native — the step
 * walk, the pc arithmetic, the kind switch, the continuation
 * pool for the body's own control all become machine control
 * flow (call/branch/jump/return -> call/jcc/jmp/ret). Every
 * band-touching operation calls BACK into the floor: each CALL
 * step emits one native call to the BRIDGE (run.h —
 * tier_bridge: the same law operator_call spells — alias pair,
 * live door bind, pin, page, call, unpin, result write), each
 * BRANCH emits one native call to the COND helper (run.h —
 * tier_cond: the condition object's payload word) and a native
 * jcc. The operator doors are already native — the emit's win
 * is the dispatch loop and the per-step resolution overhead
 * that sits AROUND them, not a re-emit of the operators.
 *
 * THE LAW THE BYTES KEEP (code.md — Binary): no absolute band
 * address rides the payload. The step's own words (target,
 * argc, argv ids, result id) are re-read from the stream at run
 * time through the step offset the body computes from the Impl
 * base (impl_off + payload_off + 8*pc — payload_off and pc bake
 * as RELATIVE parts, the Impl base comes in a register); the
 * condition ids bake as immediates (an id is move-stable — the
 * pair names the offset, never the bytes). The one external
 * word the seat patches is the bridge/cond ADDRESS, the same
 * law emit.h spells for the C-door bridge: the slot is in the
 * bytes, the target is not.
 *
 * THE CALL TARGETS (T2 — the T1 cut closed): a CALL step whose
 * target is an operator slot (0..15) resolves through the
 * CURRENT Impl's alias table exactly as T1 spelled; a CALL step
 * whose target is a FACE id (16.., the composed-callee law) emits
 * the SAME bridge call — the BRIDGE decides at run time (run.h —
 * tier_bridge: the live bind resolves the Face EVERY call, a
 * stream callee runs through the runner's own composed-call
 * path, a promoted callee enters its binary directly — the
 * re-point law holds in both directions, the answer follows
 * version.face.current with the bytes unchanged). The emit stays
 * simple: every CALL steps back through the bridge, the bridge
 * reads the target word and forks. A branch/jump target that is
 * not a step start refuses the emit. More than TIER_MAX_STEPS
 * steps refuses.
 *
 * THE WASM ARM (W3) spells the same law in its own shapes: the
 * dispatch loop is a BLOCK nest whose br_table lands on each
 * step's start (the pc a local, JUMP a br to its pad, BRANCH a
 * br_if, RETURN the function's end with the last word on the
 * value stack), the step's own words are re-read from the stream
 * through i64 loads on the module's linear memory (the seat
 * seeds the band bytes into "mem" before the call, the W2 law;
 * the memory's min pages grow with the band), and the value-
 * word resolutions the x86/aarch64 arms hand to the host C —
 * the argv words, the result word, the condition object's
 * payload word — are an IN-MODULE FUNCTION the module spells
 * itself (place_of: the root pair table walked linearly, then
 * the found object's own header walk for the value shape the
 * compose/value doors lay — the pinned-shape law the aarch64
 * guest leaf keeps, refusing beyond its reach). The operator
 * doors call through the module's IMPORT TABLE — one import
 * per DISTINCT slot the stream calls (the seat binds the door
 * module at instantiation; the module carries NO host address,
 * the PIC law by construction). A Face-id CALL target and the
 * field doors (slots 13/14) refuse the emit this round (the
 * composed-callee and field-place cuts — the live bind and the
 * callee's own run stay the interpreter's work; W4's honest
 * work, flow.md — The honest cuts).
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_COMPILER_TIER_H
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_TIER_H

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the step-start room of one emit: a composed body of more steps
 * than this refuses the emit (the honest cap — the lowering's
 * tour defs fit; the label table is the emitter's own room) */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_TIER_MAX_STEPS 512u

/* the bridge the emitted body calls per CALL step: the same
 * machine registers run.h's pymergetic_rxf_intrinsic_flow_tier_
 * bridge spells — (band, band_len, impl_off, arch_id, step_off,
 * ctx) in rdi, rsi, rdx, rcx, r8, r9, the answer word in rax.
 * step_off is the ABSOLUTE MEMORY PLACE of the step's kind word
 * (the body computed band + impl_off + payload_off + 8*pc) — the
 * bridge re-reads the step's own words (target, argc, argv ids,
 * result id) there and forks on the target (T2): a slot 0..15
 * resolves through the CURRENT Impl's alias table, pins, calls
 * the door binary, unpins and writes the result object; a Face
 * id resolves through the LIVE BIND (version.face.current read
 * every call — the re-point law), binds the argv words through
 * the callee's param frames, runs the callee (the runner's own
 * composed-call path for a stream Impl, the native entry for a
 * promoted one) and writes the answer. A NULL bridge refuses a
 * stream that carries a CALL step. */
typedef uint64_t (*pymergetic_rxf_intrinsic_compiler_tier_bridge_t)(
    const uint8_t *band, size_t band_len, size_t impl_off, uint64_t arch_id, size_t step_off,
    void *ctx
);

/* the condition helper the emitted body calls per BRANCH step:
 * (band, band_len, ctx, cond_id) — answers the condition
 * object's payload word. A NULL helper refuses a stream that
 * carries a BRANCH step. */
typedef uint64_t (*pymergetic_rxf_intrinsic_compiler_tier_cond_t)(
    const uint8_t *band, size_t band_len, void *ctx, uint64_t cond_id
);

/* the emitted body: PIC bytes, the entry at the payload start */
typedef struct {
    uint8_t code[8192]; /* the body's bytes (the step chain as native code) */
    size_t code_len;    /* how many bytes were emitted */
    size_t entry;       /* the entry offset into the payload: 0 — the body IS the entry */
} pymergetic_rxf_intrinsic_compiler_tier_emitted_t;

/* Emit the Impl's step stream as machine code for the arch
 * (T3 — the arch fork; W3 — the wasm arm). The Impl (at
 * impl_off, a band offset) must carry an 8-aligned word
 * payload — the stream. The body's calling convention (run.h —
 * the native entry) is arch-neutral in shape: entry(band,
 * band_len, impl_off, arch_id, ctx) answers the run's last
 * word (x86_64: rdi, rsi, rdx, rcx, r8, the answer in rax;
 * aarch64: x0..x4, the answer in x0; wasm32: the module's
 * exported function f(i64 x5) — the SEAT seeds the band bytes
 * into the module's linear memory before the call, the words
 * ride as the call's arguments, the module answers the last
 * word). Every CALL step becomes a bridge call on the native
 * arms (slot and Face targets alike — the bridge forks at run
 * time, T2), every BRANCH a cond call plus a native conditional
 * branch (x86_64: test/jne; aarch64: cbnz), JUMP a native
 * label jump, RETURN the epilogue; the fall-off-the-end keeps
 * the interpreter's implicit return (last word, 0 when no call
 * ran). On WASM32 the same loop is a module: the step chain a
 * br_table of landing pads, the bridge's slot half an in-module
 * alias walk plus an import-table call (one import per distinct
 * slot), the cond an in-module flat band walk, RETURN the
 * function end. ROUND S6 — THE EMIT READS THE NAME: the arch id
 * resolves to its object (the flat identity walk) and the
 * object's identity.name decides the branch (emit.c —
 * emit_target_of_arch); the seed's 40/41 are mint answers,
 * never the dispatch's truth. x86_64, aarch64 and wasm32 lay
 * (W3 — the trilogy closed); an unknown name refuses with the
 * word. WASM32'S OWN CUT: a CALL step whose target is a Face id
 * (16..) refuses the wasm emit (the composed-callee law stays
 * the interpreter's work — flow.md — The honest cuts).
 * Returns 0 on success; -1 when the arch has no stream-emit
 * back end, the Impl carries no stream, a step is malformed, a
 * CALL target is neither an operator slot nor a Face id (0 is
 * neither — the lowering never lays it), a branch/jump target
 * is not a step start, the steps pass TIER_MAX_STEPS, a needed
 * bridge/cond is NULL, the wasm arm meets a Face-id CALL
 * target, or the body does not fit the buffer. */
int pymergetic_rxf_intrinsic_compiler_tier_emit_arch(
    const uint8_t *band, size_t band_len, size_t impl_off, uint64_t arch_id,
    pymergetic_rxf_intrinsic_compiler_tier_bridge_t bridge,
    pymergetic_rxf_intrinsic_compiler_tier_cond_t cond,
    pymergetic_rxf_intrinsic_compiler_tier_emitted_t *out
);

/* Emit the Impl's step stream as x86_64 machine code — the
 * host-arch sugar over tier_emit_arch (T1/T2's own signature;
 * the callers that name no arch emit for the host arch — the
 * seed's x86_64 word names the object, the door still reads its
 * NAME, S6). Same law, same refusals as tier_emit_arch with
 * arch_id 40. */
int pymergetic_rxf_intrinsic_compiler_tier_emit(
    const uint8_t *band, size_t band_len, size_t impl_off,
    pymergetic_rxf_intrinsic_compiler_tier_bridge_t bridge,
    pymergetic_rxf_intrinsic_compiler_tier_cond_t cond,
    pymergetic_rxf_intrinsic_compiler_tier_emitted_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::compiler {
using tier_emitted_t = pymergetic_rxf_intrinsic_compiler_tier_emitted_t;
using tier_bridge_t = pymergetic_rxf_intrinsic_compiler_tier_bridge_t;
using tier_cond_t = pymergetic_rxf_intrinsic_compiler_tier_cond_t;

inline constexpr unsigned tier_max_steps = PYMERGETIC_RXF_INTRINSIC_COMPILER_TIER_MAX_STEPS;

static inline int tier_emit_arch(
    const uint8_t *band, size_t band_len, size_t impl_off, uint64_t arch_id, tier_bridge_t bridge,
    tier_cond_t cond, tier_emitted_t &out
) {
    return pymergetic_rxf_intrinsic_compiler_tier_emit_arch(
        band, band_len, impl_off, arch_id, bridge, cond, &out
    );
}
static inline int tier_emit(
    const uint8_t *band, size_t band_len, size_t impl_off, tier_bridge_t bridge, tier_cond_t cond,
    tier_emitted_t &out
) {
    return pymergetic_rxf_intrinsic_compiler_tier_emit(band, band_len, impl_off, bridge, cond, &out);
}
} /* namespace pymergetic::rxf::intrinsic::compiler */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_COMPILER_TIER_H */
