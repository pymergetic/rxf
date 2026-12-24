/* pymergetic.rxf.intrinsic.compiler.tier — the unit.
 *
 * The header is the ABI (tier.h); this unit includes it and the
 * package faces it walks: the core header walk (the Impl's
 * layout, the word places) and the flow step law (the four
 * kinds). ROUND T3 — THE ARCH FORK: the stream-emit grew its
 * second back end. ROUND S6 — THE EMIT READS THE NAME:
 * tier_emit_arch resolves the arch id to its object's NAME
 * (emit.c — emit_target_of_arch) and dispatches on the target
 * the name spells — x86_64 lays T1/T2's emitter (unchanged),
 * aarch64 lays T3's arm, wasm32 lays W3's arm (the trilogy
 * closed); a name nobody knows refuses with the word.
 *
 * =================== THE X86_64 ARM (T1, unchanged) ===================
 *
 * The emitter writes x86_64 machine code for ONE composed Impl's
 * step stream:
 *
 *   entry: push rbx, rbp; mov rbp, rsp — the two callee-saved
 *          registers the body keeps its Impl base and pc in;
 *          spill the callee-saved regs the body touches
 *   body:  the step chain — each step's opcode at its label
 *   exit:  mov rsp, rbp; pop rbp; pop rbx; ret
 *
 * THE REGISTERS (the calling convention run.h names):
 *   rdi = band (the caller's, kept untouched through the whole
 *        body), rsi = band_len, rdx = impl_off (the CURRENT
 *        Impl's band offset — the body's own base), rcx =
 *        arch_id, r8 = ctx (the run's own room, passed back to
 *        the bridge), r9 = spare.
 * The body computes the STREAM base ONCE (lea r9, [rdi + rdx +
 *        payload_off]; mov rbx, r9 — the stream words live at
 *        [rbx + 8*pc]) and keeps the pc in a callee-saved
 *        register between steps (rbx/rbp — see the layout
 *        below). The bridge gets (band, band_len, impl_off,
 *        arch, step_off, ctx): the run-time registers reloaded
 *        per call, the step's own words re-read from the stream
 *        there — the emit's honest cut: no step data bakes into
 *        the bytes; the pc arithmetic and the control flow do.
 *
 * THE REGISTER MAP (the dispatch loop the bytes own):
 *   rbx = the stream base (the Impl's payload start in the band)
 *   rbp = the pc (in words, the step index the body walks)
 *   r12 = the entry's impl_off; r13 = the entry's arch_id; r14 =
 *         the entry's ctx; r15 = the entry's band_len — the
 *         four CALLEE-SAVED copies of the entry's words (the
 *         calls clobber the argument registers; the body
 *         reloads each bridge/cond call from these)
 *   (rdi = the band: the one argument register the calls'
 *   signatures agree on — the FIRST argument of bridge, cond
 *   and the entry is the band, so it survives every call by
 *   construction)
 *
 * Each step:
 *   CALL slot:   mov rsi, r15 (band_len); mov rdx, r12 (impl_off);
 *                mov rcx, r13 (arch); mov r9, r14 (ctx); mov
 *                r8, rbp; shl r8, 3; add r8, rbx (the step's
 *                kind-word band offset); call the bridge; the
 *                pc's advance re-reads the stream's own argc
 *                word at run time (the no-bake law)
 *   BRANCH:      mov rsi, r15; mov rdx, r14 (ctx); mov rcx, the
 *                cond id (an immediate — an id is move-stable);
 *                call the cond helper; test rax, rax; jne the
 *                then label, jmp the else label
 *   JUMP:        mov rbp, the target pc; jmp the target's label
 *   RETURN:      pop the frame's five pushes; ret — the last
 *                word (rax) is whatever the body's calls left
 *                (the interpreter's last-word law: only a CALL
 *                updates it — the bridge leaves rax as the
 *                run's last word; a RETURN keeps it)
 *
 * THE CALL TARGETS (T2 — tier.h): a CALL step whose target is
 * an operator slot 0..15 OR a composed Face id (16..) emits the
 * same bridge call — the bridge reads the target word at run
 * time and forks (slot: the alias pair; Face: the live bind,
 * the argv bind, the callee's own run). A target of 0 refuses
 * the emit (neither a slot nor a Face id — the lowering never
 * lays it); a branch/jump target that is not a step start
 * refuses; more steps than TIER_MAX_STEPS refuse.
 *
 * =================== THE AARCH64 ARM (T3 — this round) ==============
 *
 * The same step stream becomes PIC aarch64: fixed-width 4-byte
 * instructions, the AAPCS64 law (x19..x28 callee-saved, sp
 * 16-aligned at every public edge, x30 the link register the
 * blr clobbers). THE ENTRY SIGNATURE IS THE SAME FIVE WORDS
 * run.h spells — entry(band, band_len, impl_off, arch_id, ctx)
 * in x0..x4, the answer in x0 — so run.c's native_run enters
 * the aarch64 body through the very same cast it enters the
 * x86_64 one; the bridge/cond signatures keep their C shapes
 * (the first six words ride x0..x5).
 *
 * THE REGISTER MAP (the dispatch loop the bytes own):
 *   x19 = the pc (in words, the step index the body walks)
 *   x20 = the stream base (band + impl_off + payload_off,
 *         computed once at the entry)
 *   x21 = the band; x22 = band_len; x23 = impl_off; x24 =
 *         arch_id; x25 = ctx — the five CALLEE-SAVED copies of
 *         the entry's words (the blr calls clobber x0..x18; the
 *         body reloads each bridge/cond call from these)
 *   x26 = the last word — THE INTERPRETER'S OWN LAW, spelled
 *         stronger than the x86 arm: only a CALL updates it
 *         (mov x26, x0 after the bridge), a BRANCH's cond
 *         answer never touches it (the x86 arm keeps the last
 *         word in rax and lets the cond call clobber it — the
 *         two arms agree on every stream that returns behind a
 *         CALL, the shapes the lowering lays; the ARM64 arm
 *         keeps the law for every stream, branch-then-return
 *         included); RETURN answers mov x0, x26
 *   x30 = the link register (spilled at [sp, #48], restored by
 *         the epilogue's ldp x19, x30)
 *   x10 = the bridge/cond address scratch (movz/movk, then blr)
 *
 * The frame: stp x19, x30, [sp, #-64]! opens (sp stays
 * 16-aligned), three more stp pairs spill x21..x26 — four
 * pairs, 64 bytes, no locals (the body keeps everything in
 * registers; the expression depth of the dispatch loop is one).
 *
 * Each step:
 *   CALL:    mov x0..x3 from x21..x24; add x4, x20, x19, lsl #3
 *            (the step's kind-word band offset); mov x5, x25;
 *            movz/movk x10, the bridge; blr x10; mov x26, x0
 *            (the CALL updates the last word); the pc's advance
 *            re-reads the stream's own argc word at run time:
 *            add x9, x19, #2; ldr x9, [x20, x9, lsl #3];
 *            add x9, x9, #4; add x19, x9, x19 (the no-bake law)
 *   BRANCH:  mov x0, x21; mov x1, x22; mov x2, x25 (ctx);
 *            movz/movk x3, the cond id (an id is move-stable);
 *            movz/movk x10, the cond helper; blr x10;
 *            movz/movk x19, then_idx; cbnz x0, the then label;
 *            movz/movk x19, else_idx; b the else label
 *            (the cbnz fork — the x86 test/jne law's twin)
 *   JUMP:    movz/movk x19, the target pc; b the target's label
 *   RETURN:  mov x0, x26; the epilogue (three ldp pairs, the
 *            ldp x19, x30 post-index pop); ret
 *
 * The one external word the bytes bake is the bridge/cond
 * ADDRESS (movz/movk x10 — the same law the x86 arm's r10
 * carries); no band address, no step data (the ARM64 arm's
 * ldr [x20, x9, lsl #3] re-reads the stream per call).
 *
 * =================== THE WASM32 ARM (W3 — the third arch) =============
 *
 * A wasm32 promoted body is a WASM MODULE — the door-body
 * emit's own law (emit.c — the module envelope, the round-W2
 * memory section). There is no host C on the wasm seat, so the
 * band-touching work the two native arms hand to the host C
 * (the argv/result/cond value-word resolutions) BECOMES WASM
 * CODE the module spells, and the operator doors are reached
 * through the module's IMPORT TABLE — one import per DISTINCT
 * slot the stream calls (module "doors", name "s<slot>", the
 * slot's uniform call arity as the type): the SEAT binds each
 * import to the door module when it instantiates (the door
 * bodies are wasm modules themselves — emit.c's wasm32 arm —
 * the harness chains them); a re-point re-instantiates, the
 * module's bytes never change (the wasm seat's own reading of
 * the re-point law).
 *
 * THE MODULE (the sections in order, the W2 envelope law):
 *   magic  00 61 73 6d 01 00 00 00
 *   type   one type per param width: (i64 x5) -> i64 — the
 *          entry, the same five words run.h's native entry
 *          spells (band_off, band_len, impl_off, arch_id,
 *          ctx); (i64, i64) -> i64 — place_of AND the two-word
 *          op doors; one type per other distinct arity
 *   import one per distinct slot: "doors"."s<slot>" — the
 *          runtime's bind (the door module's own export f; the
 *          import's type carries the CALL SITES' uniform arity —
 *          the stream's truth — and the seat adapts it to the
 *          door body's own arity, the aarch64 guest bridge's
 *          law: the host answers the door's law, the extra argv
 *          words ride past)
 *   function 2: place_of (the id -> payload-place walk), the
 *          entry f
 *   memory one, min ceil(band_len/64K) pages (the band bytes
 *          must sit in it — the W2 single page law does not
 *          hold for a promoted body), exported "mem"
 *   export "f" (the entry — the module IS the entry, the
 *          Binary's entry word 0), "mem"
 *   code   the two bodies
 *
 * PLACE_OF (the in-module half of the bridge): resolve an id
 * to its payload word's PLACE in linear memory — the ROOT
 * PAIR TABLE walked linearly (the saved-table law: the root's
 * index.count word place and its payload start bake as
 * RELATIVE offsets the emit walked from the same band bytes,
 * the very law the aarch64 guest leaf keeps — the driver and
 * the module agree by construction), then the FOUND object's
 * OWN header walk spelled generically within its reach: gate,
 * caps presence, the small fields, EVERY caps byte's word bits
 * (the circle words and the tree words ride the value objects
 * the lowering lays — the walk counts them all), and the
 * pairs-length terms (inherit/field/include/binary/alias
 * counts, each read at its own word place — the same walk
 * layout_read spells); the walk REFUSES beyond its reach — an
 * extension chain, a size field (the honest boundary). The
 * argv words, the result word and the cond word all ride
 * through it.
 *
 * THE ENTRY'S LAW (the dispatch loop as wasm): the band lives
 * at band_off (the first argument) in LINEAR MEMORY — the
 * module never holds an absolute address (the PIC law by
 * construction: band_off comes in as an argument, every load's
 * address is band_off + a RELATIVE word the emit baked; the
 * seat plants band_off + band_len inside the memory it grew).
 * The pc is a LOCAL; the step chain is a BLOCK nest whose
 * br_table lands on each step's start pad; each step's own
 * words are re-read from the stream through i64 loads (the
 * no-bake law both native arms keep). The LAST WORD is a local
 * too — only a CALL updates it (the interpreter's own law);
 * RETURN answers it and the fall-off-the-end answers it the
 * same.
 *
 * Each step as wasm (the stream loads' static offsets bake
 * PAYLOAD_OFF + 8*(pc + word) — the payload offset and the
 * words' relative places bake, band_off and impl_off ride the
 * entry's arguments):
 *   CALL:   the argv VALUE WORDS resolve through place_of (the
 *           ids re-read from the stream), the slot's import
 *           takes the uniform arity's words, the answer lands
 *           in the result object (place_of, the store side) and
 *           becomes the last word; the pc advances by the
 *           stream's own argc word re-read at run time (the
 *           no-bake law)
 *   BRANCH: place_of answers the condition object's payload
 *           word (the cond id bakes — an id is move-stable);
 *           br_if the then pad, br the else pad
 *   JUMP:   br the target's pad
 *   RETURN: the last word rides the value stack out of the
 *           block nest; the function ends
 *
 * THE HONEST CUTS (flow.md — The honest cuts): a CALL step
 * whose target is a FACE id (16..) refuses the wasm emit (the
 * composed-callee law — the live bind, the argv bind through
 * the callee's param frames, the callee's own shape — stays
 * the interpreter's work; W4); the field doors (slots 13/14)
 * refuse the same way (the field-place walk is W4's work with
 * the composed callee); a slot whose calls carry two arities
 * refuses (one slot, one word shape — the door's law). The
 * word-door half ships whole: place_of, the import call, the
 * result write.
 */
#include "pymergetic/rxf/intrinsic/compiler/tier.h"

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/flow/__init__.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* THE PRE-SCAN (arch-independent — both emitters walk the same law)   */
/* ------------------------------------------------------------------ */

/* one step's shape as the emitter walks it (the stream's own
 * words, read through the header walk's little-endian law) */
typedef struct {
    uint64_t kind;
    uint64_t target;   /* CALL */
    uint64_t argc;     /* CALL */
    uint64_t cond;     /* BRANCH */
    uint64_t then_idx; /* BRANCH */
    uint64_t else_idx; /* BRANCH */
    uint64_t idx;      /* JUMP */
} tier_step_t;

/* the walk's answer: the parsed steps, their stream starts, the
 * bridge/cond needs — everything both back ends ask of the
 * stream before any byte is laid */
typedef struct {
    size_t steps_words; /* the stream's length in words */
    size_t nsteps;
    tier_step_t steps[PYMERGETIC_RXF_INTRINSIC_COMPILER_TIER_MAX_STEPS];
    size_t starts[PYMERGETIC_RXF_INTRINSIC_COMPILER_TIER_MAX_STEPS];
    int needs_bridge;
    int needs_cond;
} tier_scan_t;

/* THE WALK: read the Impl, pre-scan the stream — every step
 * start gets a label slot; every branch/jump target must BE
 * one; every CALL target must be a slot or a Face id (0 refuses
 * — neither shape names it); the argc words name each step's
 * stride. Returns 0 on success; -1 on every refusal tier.h
 * spells (no stream, not word-aligned, the cap, a malformed
 * step, a target that is not a step start, an empty stream). */
static int tier_scan(const uint8_t *band, size_t impl_off, tier_scan_t *out) {
    if (band == 0 || out == 0) {
        return -1;
    }
    /* the Impl's layout: the stream must be a word-aligned payload */
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off), &impl
        )
        != 0) {
        return -1;
    }
    if (impl.payload_bytes < 8u || (impl.payload_bytes & 7u) != 0u) {
        return -1; /* no stream (or not word-aligned): refused */
    }
    out->steps_words = impl.payload_bytes / 8u;
    const uint64_t *stream = (const uint64_t *)pymergetic_rxf_intrinsic_core_ptr_add(
        band, impl_off + impl.payload_off
    );

    size_t pc = 0u;
    out->nsteps = 0u;
    while (pc < out->steps_words) {
        if (out->nsteps >= PYMERGETIC_RXF_INTRINSIC_COMPILER_TIER_MAX_STEPS) {
            return -1; /* the cap */
        }
        uint64_t kind = stream[pc];
        tier_step_t *st = &out->steps[out->nsteps];
        st->kind = kind;
        st->target = 0u;
        st->argc = 0u;
        st->cond = 0u;
        st->then_idx = 0u;
        st->else_idx = 0u;
        st->idx = 0u;
        out->starts[out->nsteps] = pc;
        if (kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL) {
            if (pc + 3u >= out->steps_words) {
                return -1; /* the stream ends inside the call */
            }
            st->target = stream[pc + 1u];
            st->argc = stream[pc + 2u];
            if (st->target == 0u) {
                return -1; /* neither a slot nor a Face id: the honest refusal */
            }
            if (st->argc > 6u || pc + 3u + st->argc >= out->steps_words) {
                return -1; /* the honest cap: the tour's calls */
            }
            pc += 4u + (size_t)st->argc;
        } else if (kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH) {
            if (pc + 4u > out->steps_words) {
                return -1;
            }
            st->cond = stream[pc + 1u];
            st->then_idx = stream[pc + 2u];
            st->else_idx = stream[pc + 3u];
            pc += 4u;
        } else if (kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_JUMP) {
            if (pc + 2u > out->steps_words) {
                return -1;
            }
            st->idx = stream[pc + 1u];
            pc += 2u;
        } else if (kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_RETURN) {
            pc += 1u;
        } else {
            return -1; /* an unknown kind: refused */
        }
        ++out->nsteps;
    }

    /* every branch/jump target is a step start (the pre-scan's
     * own law: a jump into a step's middle is malformed) */
    for (size_t i = 0u; i < out->nsteps; ++i) {
        if (out->steps[i].kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH) {
            if (out->steps[i].then_idx >= out->steps_words
                || out->steps[i].else_idx >= out->steps_words) {
                return -1;
            }
        } else if (out->steps[i].kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_JUMP) {
            if (out->steps[i].idx >= out->steps_words) {
                return -1;
            }
        }
    }
    if (out->nsteps == 0u) {
        return -1; /* an empty stream is not a body */
    }
    out->needs_bridge = 0;
    out->needs_cond = 0;
    for (size_t i = 0u; i < out->nsteps; ++i) {
        if (out->steps[i].kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL) {
            out->needs_bridge = 1;
        } else if (out->steps[i].kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH) {
            out->needs_cond = 1;
        }
    }
    return 0;
}

/* the bridge/cond need checks (the honest refusal: a calling
 * body needs its bridge, a branching body its cond helper) */
static int tier_check_helpers(
    const tier_scan_t *scan,
    pymergetic_rxf_intrinsic_compiler_tier_bridge_t bridge,
    pymergetic_rxf_intrinsic_compiler_tier_cond_t cond
) {
    if (scan->needs_bridge != 0 && bridge == 0) {
        return -1; /* a calling body needs its bridge */
    }
    if (scan->needs_cond != 0 && cond == 0) {
        return -1; /* a branching body needs its cond helper */
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* THE X86_64 BACK END (T1/T2 — the bytes unchanged)                    */
/* ------------------------------------------------------------------ */

/* the byte sink */
typedef struct {
    uint8_t *code;
    size_t len;
    size_t cap;
    int err;
} tier_emitter_t;

static void tput(tier_emitter_t *e, uint8_t b) {
    if (e->len < e->cap) {
        e->code[e->len++] = b;
    } else {
        e->err = -1;
    }
}

/* the label bookkeeping: one fixup per jump, the two-pass law
 * emit.c spells (the x86 emitter's own shape) */
#define TIER_MAX_FIXUPS 1024u

typedef struct {
    size_t at;        /* where the rel32 sits */
    size_t target;    /* the byte the jump lands at (patched) */
    int has_target;
} tier_fixup_t;

typedef struct {
    tier_fixup_t items[TIER_MAX_FIXUPS];
    unsigned n;
    int err;
} tier_fixups_t;

static int tier_add_fixup(tier_fixups_t *f, size_t at) {
    if (f->n >= TIER_MAX_FIXUPS) {
        f->err = -1;
        return -1;
    }
    f->items[f->n].at = at;
    f->items[f->n].target = 0u;
    f->items[f->n].has_target = 0;
    ++f->n;
    return (int)(f->n - 1u);
}

static void tier_set_fixup(tier_fixups_t *f, unsigned idx, size_t target) {
    if (idx >= f->n) {
        f->err = -1;
        return;
    }
    f->items[idx].target = target;
    f->items[idx].has_target = 1;
}

/* jmp rel32 */
static void tier_jmp(tier_emitter_t *e, tier_fixups_t *f) {
    tput(e, 0xE9u);
    tier_add_fixup(f, e->len);
    tput(e, 0u);
    tput(e, 0u);
    tput(e, 0u);
    tput(e, 0u);
}

/* jcc rel32 (0F 8x) */
static void tier_jcc(tier_emitter_t *e, tier_fixups_t *f, uint8_t cc) {
    tput(e, 0x0Fu);
    tput(e, cc);
    tier_add_fixup(f, e->len);
    tput(e, 0u);
    tput(e, 0u);
    tput(e, 0u);
    tput(e, 0u);
}

/* mov r64, imm64 (48 B8+r for rax..rdi; 49 B8+r for r8..r15) */
static void tier_mov_imm(tier_emitter_t *e, unsigned reg, uint64_t v) {
    if (reg < 8u) {
        tput(e, 0x48u);
        tput(e, (uint8_t)(0xB8u + reg));
    } else {
        tput(e, 0x49u);
        tput(e, (uint8_t)(0xB8u + (reg - 8u)));
    }
    for (unsigned i = 0u; i < 8u; ++i) {
        tput(e, (uint8_t)(v >> (8u * i)));
    }
}

/* mov r64, r64: 48 89 mov r/m, reg — dst = src (the intel order:
 * 89 /r moves src INTO dst) */
static void tier_mov_reg(tier_emitter_t *e, unsigned dst, unsigned src) {
    unsigned d = dst & 7u;
    unsigned s = src & 7u;
    uint8_t rex = 0x48u;
    if (dst >= 8u) {
        rex |= 0x01u; /* REX.B: the rm field extends */
    }
    if (src >= 8u) {
        rex |= 0x04u; /* REX.R: the reg field extends */
    }
    tput(e, rex);
    tput(e, 0x89u);
    tput(e, (uint8_t)(0xC0u | (s << 3u) | d));
}

/* call the word in r10: 41 FF D2 (call r10) — the one external
 * address the seat patches (emit.h's bridge law) */
static void tier_call_r10(tier_emitter_t *e) {
    tput(e, 0x41u);
    tput(e, 0xFFu);
    tput(e, 0xD2u);
}

/* mov r10, imm64 — the bridge/cond address the seat names */
static void tier_mov_r10(tier_emitter_t *e, uint64_t addr) {
    tput(e, 0x49u);
    tput(e, 0xBAu);
    for (unsigned i = 0u; i < 8u; ++i) {
        tput(e, (uint8_t)(addr >> (8u * i)));
    }
}

/* test rax, rax */
static void tier_test_rax(tier_emitter_t *e) {
    tput(e, 0x48u);
    tput(e, 0x85u);
    tput(e, 0xC0u);
}

/* add rcx, imm8: 48 83 C1 ib */
static void tier_add_rcx_imm8(tier_emitter_t *e, uint8_t v) {
    tput(e, 0x48u);
    tput(e, 0x83u);
    tput(e, 0xC1u);
    tput(e, v);
}

static int tier_emit_x86_64(
    const uint8_t *band, size_t band_len, size_t impl_off,
    pymergetic_rxf_intrinsic_compiler_tier_bridge_t bridge,
    pymergetic_rxf_intrinsic_compiler_tier_cond_t cond,
    pymergetic_rxf_intrinsic_compiler_tier_emitted_t *out
) {
    (void)band_len; /* the stream walk stays inside the Impl's own bounds */
    tier_scan_t scan;
    if (tier_scan(band, impl_off, &scan) != 0) {
        return -1;
    }
    if (tier_check_helpers(&scan, bridge, cond) != 0) {
        return -1;
    }

    /* ---- the emit ---- */
    tier_emitter_t e;
    e.code = out->code;
    e.len = 0u;
    e.cap = sizeof(out->code);
    e.err = 0;
    tier_fixups_t f;
    f.n = 0u;
    f.err = 0;

    /* the label table: the byte each step START lands at, plus
     * the fall-off-the-end exit; two passes — the first lays
     * placeholder labels, the body's own second pass patches
     * (the same law emit.c's fixups keep: rel32 everywhere) */
    size_t label_at[PYMERGETIC_RXF_INTRINSIC_COMPILER_TIER_MAX_STEPS + 1u];
    for (size_t i = 0u; i <= scan.nsteps; ++i) {
        label_at[i] = 0u;
    }

    /* PROLOGUE: push rbx, rbp, r12..r15, rdi — six callee-saved
     * registers the body claims (the entry's own values return
     * via the epilogue's pops) plus the BAND spill: rdi is
     * caller-saved, every bridge/cond call may clobber it, so
     * the body keeps a copy at [rsp] and reloads it before each
     * call. THE STACK ALIGNMENT (the SysV law): at the entry rsp
     * sits at 8 mod 16 (the pushed return address); SEVEN pushes
     * land it at 0 mod 16 — every call site meets the law. rax
     * stays whatever the entry had (the last word's carrier). */
    tput(&e, 0x53u); /* push rbx */
    tput(&e, 0x55u); /* push rbp */
    tput(&e, 0x41u);
    tput(&e, 0x54u); /* push r12 */
    tput(&e, 0x41u);
    tput(&e, 0x55u); /* push r13 */
    tput(&e, 0x41u);
    tput(&e, 0x56u); /* push r14 */
    tput(&e, 0x41u);
    tput(&e, 0x57u); /* push r15 */
    tput(&e, 0x57u); /* push rdi — the band spill (at [rsp]) */
    /* the entry's own words to their callee-saved copies:
     *   r12 = impl_off (rdx), r13 = arch_id (rcx),
     *   r14 = ctx (r8), r15 = band_len (rsi) */
    tier_mov_reg(&e, 12u, 2u);
    tier_mov_reg(&e, 13u, 1u);
    tier_mov_reg(&e, 14u, 8u);
    tier_mov_reg(&e, 15u, 6u);
    /* lea rbx, [rdi + rdx + payload_off] — the stream base
     * (rdx still holds impl_off: the copies above did not
     * touch it) */
    {
        pymergetic_rxf_intrinsic_core_layout_t impl;
        if (pymergetic_rxf_intrinsic_core_layout_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off), &impl
            )
            != 0) {
            return -1;
        }
        tput(&e, 0x48u);
        tput(&e, 0x8Du);
        tput(&e, 0x1Cu);
        tput(&e, 0x17u); /* lea rbx, [rdi + rdx] */
        uint32_t poff = (uint32_t)impl.payload_off;
        if (poff <= 127u) {
            tput(&e, 0x48u);
            tput(&e, 0x8Du);
            tput(&e, 0x5Bu);
            tput(&e, (uint8_t)poff); /* lea rbx, [rbx + disp8] */
        } else {
            tput(&e, 0x48u);
            tput(&e, 0x8Du);
            tput(&e, 0x9Bu);
            for (unsigned b = 0u; b < 4u; ++b) {
                tput(&e, (uint8_t)(poff >> (8u * b)));
            }
        }
    }
    /* mov rbp, 0 — the pc starts at the first step */
    tier_mov_imm(&e, 5u, 0u);

    /* THE STEP CHAIN: each step lays at its label; the pc rides
     * rbp between steps, the label jumps move it */
    for (size_t i = 0u; i < scan.nsteps; ++i) {
        label_at[i] = e.len;
        const tier_step_t *st = &scan.steps[i];
        size_t pc_of = scan.starts[i];
        switch (st->kind) {
        case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL: {
            /* THE BRIDGE CALL — six SysV words: rdi=band (the
             * spill at [rsp] — every call may clobber it), rsi=
             * r15, rdx=r12, rcx=r13, r8=the step offset, r9=r14 */
            tput(&e, 0x48u);
            tput(&e, 0x8Bu);
            tput(&e, 0x3Cu);
            tput(&e, 0x24u); /* mov rdi, [rsp] — the band back */
            tier_mov_reg(&e, 6u, 15u); /* mov rsi, r15 */
            tier_mov_reg(&e, 2u, 12u);  /* mov rdx, r12 */
            tier_mov_reg(&e, 1u, 13u); /* mov rcx, r13 */
            tier_mov_reg(&e, 9u, 14u); /* mov r9, r14 */
            /* the step's kind-word band offset into r8 */
            tier_mov_reg(&e, 8u, 5u); /* mov r8, rbp */
            tput(&e, 0x49u);
            tput(&e, 0xC1u);
            tput(&e, 0xE0u);
            tput(&e, 0x03u); /* shl r8, 3 */
            tput(&e, 0x49u);
            tput(&e, 0x01u);
            tput(&e, 0xD8u); /* add r8, rbx: REX.W|REX.B (rm field) */
            tier_mov_r10(&e, (uint64_t)(uintptr_t)bridge);
            tier_call_r10(&e);
            /* the pc's advance: the NEW pc = the old pc + the
             * step's own stride (4 + argc) — the argc word is
             * re-read from the stream at run time (the no-bake
             * law): mov rcx, rbp; lea rcx, [rbx + 8*rcx]; add
             * rcx, 16 (the argc word: pc + 2 words in); mov
             * rcx, [rcx]; add rcx, 4 (the stride); add rcx, rbp
             * (the old pc); mov rbp, rcx */
            tier_mov_reg(&e, 1u, 5u); /* mov rcx, rbp */
            tput(&e, 0x48u);
            tput(&e, 0x8Du);
            tput(&e, 0x0Cu);
            tput(&e, 0xCBu); /* lea rcx, [rbx + 8*rcx]: SIB scale 3 */
            tier_add_rcx_imm8(&e, 16u);
            tput(&e, 0x48u);
            tput(&e, 0x8Bu);
            tput(&e, 0x09u); /* mov rcx, [rcx] */
            tier_add_rcx_imm8(&e, 4u);
            tput(&e, 0x48u);
            tput(&e, 0x01u);
            tput(&e, 0xE9u); /* add rcx, rbp — the old pc */
            tier_mov_reg(&e, 5u, 1u); /* mov rbp, rcx */
            break;
        }
        case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH: {
            /* the cond call: rdi=band (the spill at [rsp]), rsi=
             * r15, rdx=r14 (ctx), rcx=the cond id (an immediate —
             * an id is move-stable). THE PC: each arm sets rbp
             * to ITS OWN pc before the jump — the step the arm
             * lands at addresses its words through rbp (the
             * label move and the pc must agree) */
            tput(&e, 0x48u);
            tput(&e, 0x8Bu);
            tput(&e, 0x3Cu);
            tput(&e, 0x24u); /* mov rdi, [rsp] — the band back */
            tier_mov_reg(&e, 6u, 15u); /* mov rsi, r15 */
            tier_mov_reg(&e, 2u, 14u); /* mov rdx, r14 */
            tier_mov_imm(&e, 1u, st->cond);
            tier_mov_r10(&e, (uint64_t)(uintptr_t)cond);
            tier_call_r10(&e);
            tier_test_rax(&e);
            /* jne -> the then: rbp names the then pc; the
             * fall-through jmp -> the else: rbp names the else
             * pc; both patch in the second pass */
            tier_mov_imm(&e, 5u, st->then_idx); /* rbp = the then pc */
            tier_jcc(&e, &f, 0x85u);           /* jne — the cond is non-0 */
            tier_mov_imm(&e, 5u, st->else_idx); /* rbp = the else pc */
            tier_jmp(&e, &f);                  /* -> the else label */
            (void)pc_of;
            break;
        }
        case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_JUMP: {
            /* mov rbp, the target pc; jmp the target's label */
            tier_mov_imm(&e, 5u, st->idx);
            tier_jmp(&e, &f);
            break;
        }
        case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_RETURN: {
            /* the epilogue: the last word (rax) stays; pop the
             * frame's seven pushes and ret */
            tput(&e, 0x5Fu); /* pop rdi */
            tput(&e, 0x41u);
            tput(&e, 0x5Fu); /* pop r15 */
            tput(&e, 0x41u);
            tput(&e, 0x5Eu); /* pop r14 */
            tput(&e, 0x41u);
            tput(&e, 0x5Du); /* pop r13 */
            tput(&e, 0x41u);
            tput(&e, 0x5Cu); /* pop r12 */
            tput(&e, 0x5Du); /* pop rbp */
            tput(&e, 0x5Bu); /* pop rbx */
            tput(&e, 0xC3u); /* ret */
            break;
        }
        default:
            return -1;
        }
    }
    /* the fall-off-the-end: the interpreter's implicit return —
     * the last word (rax) whatever the body's calls left */
    label_at[scan.nsteps] = e.len;
    tput(&e, 0x5Fu); /* pop rdi */
    tput(&e, 0x41u);
    tput(&e, 0x5Fu); /* pop r15 */
    tput(&e, 0x41u);
    tput(&e, 0x5Eu); /* pop r14 */
    tput(&e, 0x41u);
    tput(&e, 0x5Du); /* pop r13 */
    tput(&e, 0x41u);
    tput(&e, 0x5Cu); /* pop r12 */
    tput(&e, 0x5Du); /* pop rbp */
    tput(&e, 0x5Bu); /* pop rbx */
    tput(&e, 0xC3u); /* ret */

    if (e.err != 0 || f.err != 0) {
        return -1;
    }

    /* ---- THE SECOND PASS: the branch/jump fixups ----
     * The fixups were laid in stream order; each names the step
     * whose label it wants. The walk below pairs them in the
     * order the steps emitted their jumps: a BRANCH lays jne
     * (then) + jmp (else); a JUMP lays one jmp. The target pc is
     * the step START whose starts[] matches — the label table
     * answers the byte. */
    {
        unsigned fix_i = 0u;
        for (size_t i = 0u; i < scan.nsteps; ++i) {
            const tier_step_t *st = &scan.steps[i];
            if (st->kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH) {
                /* the jne -> the then step */
                {
                    size_t target_label = 0u;
                    int found = 0;
                    for (size_t k = 0u; k < scan.nsteps; ++k) {
                        if (scan.starts[k] == st->then_idx) {
                            target_label = label_at[k];
                            found = 1;
                            break;
                        }
                    }
                    if (!found) {
                        return -1; /* the then target is not a step start */
                    }
                    tier_set_fixup(&f, fix_i, target_label);
                    ++fix_i;
                }
                /* the jmp -> the else step */
                {
                    size_t target_label = 0u;
                    int found = 0;
                    for (size_t k = 0u; k < scan.nsteps; ++k) {
                        if (scan.starts[k] == st->else_idx) {
                            target_label = label_at[k];
                            found = 1;
                            break;
                        }
                    }
                    if (!found) {
                        return -1;
                    }
                    tier_set_fixup(&f, fix_i, target_label);
                    ++fix_i;
                }
            } else if (st->kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_JUMP) {
                size_t target_label = 0u;
                int found = 0;
                for (size_t k = 0u; k < scan.nsteps; ++k) {
                    if (scan.starts[k] == st->idx) {
                        target_label = label_at[k];
                        found = 1;
                        break;
                    }
                }
                if (!found) {
                    return -1; /* the jump target is not a step start */
                }
                tier_set_fixup(&f, fix_i, target_label);
                ++fix_i;
            }
        }
        (void)fix_i;
    }
    for (unsigned k = 0u; k < f.n; ++k) {
        if (!f.items[k].has_target) {
            return -1; /* a jump that never landed */
        }
        size_t at = f.items[k].at;
        int64_t rel = (int64_t)f.items[k].target - (int64_t)(at + 4u);
        out->code[at + 0u] = (uint8_t)((uint64_t)rel & 0xFFu);
        out->code[at + 1u] = (uint8_t)(((uint64_t)rel >> 8u) & 0xFFu);
        out->code[at + 2u] = (uint8_t)(((uint64_t)rel >> 16u) & 0xFFu);
        out->code[at + 3u] = (uint8_t)(((uint64_t)rel >> 24u) & 0xFFu);
    }
    out->code_len = e.len;
    out->entry = 0u;
    return 0;
}

/* ------------------------------------------------------------------ */
/* THE AARCH64 BACK END (T3 — the second arch)                         */
/* ------------------------------------------------------------------ */

/* the 4-byte-word sink: every aarch64 instruction is a little-
 * endian 32-bit word (the fixed-width law the disassembly
 * proof rides — llvm-mc decodes the body word for word) */
typedef struct {
    uint8_t *code;
    size_t len;
    size_t cap;
    int err;
} tier_a64_t;

static void aput32(tier_a64_t *e, uint32_t insn) {
    if (e->len + 4u <= e->cap) {
        e->code[e->len++] = (uint8_t)(insn & 0xFFu);
        e->code[e->len++] = (uint8_t)((insn >> 8) & 0xFFu);
        e->code[e->len++] = (uint8_t)((insn >> 16) & 0xFFu);
        e->code[e->len++] = (uint8_t)((insn >> 24) & 0xFFu);
    } else {
        e->err = -1;
    }
}

/* the label bookkeeping: one fixup per cbnz (imm19) and per b
 * (imm26) — the same two-pass law emit.c's aarch64 arm keeps */
#define TIER_A64_MAX_FIXUPS 1024u

typedef struct {
    size_t at;        /* the byte AFTER the instruction (where the imm sits) */
    size_t target;    /* the byte the branch lands at (patched) */
    int has_target;
} tier_a64_fixup_t;

typedef struct {
    tier_a64_fixup_t items[TIER_A64_MAX_FIXUPS];
    unsigned n;
    int err;
} tier_a64_fixups_t;

static int a64_add_fixup(tier_a64_fixups_t *f, size_t at) {
    if (f->n >= TIER_A64_MAX_FIXUPS) {
        f->err = -1;
        return -1;
    }
    f->items[f->n].at = at;
    f->items[f->n].target = 0u;
    f->items[f->n].has_target = 0;
    ++f->n;
    return (int)(f->n - 1u);
}

static void a64_set_fixup(tier_a64_fixups_t *f, unsigned idx, size_t target) {
    if (idx >= f->n) {
        f->err = -1;
        return;
    }
    f->items[idx].target = target;
    f->items[idx].has_target = 1;
}

/* the instruction builders (the encodings verified via llvm-mc
 * the same law emit.c's aarch64 arm spells) */

/* movz/movk: a 64-bit immediate into rd (the movz low half,
 * movk the nonzero upper parts — emit.c's a64_mov_imm law) */
static void a64_mov_imm(tier_a64_t *e, unsigned rd, uint64_t v) {
    aput32(e, 0xD2800000u | (((uint32_t)(v & 0xFFFFu)) << 5) | (uint32_t)rd);
    for (uint32_t hw = 1u; hw < 4u; ++hw) {
        uint32_t part = (uint32_t)((v >> (16u * hw)) & 0xFFFFu);
        if (part == 0u) {
            continue;
        }
        aput32(e, 0xF2800000u | (part << 5) | (hw << 21) | (uint32_t)rd);
    }
}

/* mov rd, rn (register: orr rd, xzr, rn — the RM field carries
 * the source, Rn names xzr; the word verified against llvm-mc:
 * mov x22, x1 = 0xAA0103F6) */
static void a64_mov(tier_a64_t *e, unsigned rd, unsigned rn) {
    aput32(e, 0xAA0003E0u | ((uint32_t)rn << 16) | (uint32_t)rd);
}

/* add rd, rn, rm */
static void a64_add(tier_a64_t *e, unsigned rd, unsigned rn, unsigned rm) {
    aput32(e, 0x8B000000u | ((uint32_t)rm << 16) | ((uint32_t)rn << 5) | (uint32_t)rd);
}

/* add rd, rn, rm, lsl #3 — the 8-byte word stride (the stream
 * indexing law: the step words live at [stream + 8*pc]) */
static void a64_add_lsl3(tier_a64_t *e, unsigned rd, unsigned rn, unsigned rm) {
    aput32(
        e, 0x8B000000u | ((uint32_t)rm << 16) | (3u << 10) | ((uint32_t)rn << 5)
             | (uint32_t)rd
    );
}

/* add rd, rn, #imm12 (imm <= 4095 — the caller checks) */
static void a64_add_imm(tier_a64_t *e, unsigned rd, unsigned rn, uint32_t imm) {
    aput32(
        e, 0x91000000u | (imm << 10) | ((uint32_t)rn << 5) | (uint32_t)rd
    );
}

/* ldr rt, [rn, rm, lsl #3] — the register-offset 64-bit load
 * (option 011 LSL, S=1: the shift is the full data size) */
static void a64_ldr_reg(tier_a64_t *e, unsigned rt, unsigned rn, unsigned rm) {
    aput32(
        e, 0xF8600800u | ((uint32_t)rm << 16) | (3u << 13) | (1u << 12)
             | ((uint32_t)rn << 5) | (uint32_t)rt
    );
}

/* stp rt1, rt2, [sp, #-room]! — the frame opening pair (the
 * imm7 counts 8-byte units, SIGNED: -room/8 rides 7-bit two's
 * complement — llvm-mc's own encoding verified: stp x19, x30,
 * [sp, #-64]! = 0xA9BC7BF3) */
static void a64_stp_pre(tier_a64_t *e, unsigned rt1, unsigned rt2, uint32_t room) {
    uint32_t imm7 = ((uint32_t)(0u - (room / 8u))) & 0x7Fu;
    aput32(
        e, 0xA9800000u | (imm7 << 15) | ((uint32_t)rt2 << 10) | (31u << 5)
             | (uint32_t)rt1
    );
}

/* stp rt1, rt2, [sp, #off] — the frame's inner pairs */
static void a64_stp_off(tier_a64_t *e, unsigned rt1, unsigned rt2, uint32_t off) {
    aput32(
        e, 0xA9000000u | (((off / 8u) & 0x7Fu) << 15) | ((uint32_t)rt2 << 10)
             | (31u << 5) | (uint32_t)rt1
    );
}

/* ldp rt1, rt2, [sp, #off] — the epilogue's inner pairs */
static void a64_ldp_off(tier_a64_t *e, unsigned rt1, unsigned rt2, uint32_t off) {
    aput32(
        e, 0xA9400000u | (((off / 8u) & 0x7Fu) << 15) | ((uint32_t)rt2 << 10)
             | (31u << 5) | (uint32_t)rt1
    );
}

/* ldp rt1, rt2, [sp], #room — the frame-closing post-index pair */
static void a64_ldp_post(tier_a64_t *e, unsigned rt1, unsigned rt2, uint32_t room) {
    aput32(
        e, 0xA8C00000u | (((room / 8u) & 0x7Fu) << 15) | ((uint32_t)rt2 << 10)
             | (31u << 5) | (uint32_t)rt1
    );
}

/* blr x10 — the bridge/cond call (AAPCS: sp 16-aligned at the
 * call, which the fixed frame keeps through the whole body) */
static void a64_blr_x10(tier_a64_t *e) {
    aput32(e, 0xD63F0140u);
}

/* cbnz x0, imm19 — the branch fork (the fixup patches) */
static void a64_cbnz_x0(tier_a64_t *e, tier_a64_fixups_t *f) {
    aput32(e, 0xB5000000u);
    a64_add_fixup(f, e->len);
}

/* b imm26 — the unconditional label jump (the fixup patches) */
static void a64_b(tier_a64_t *e, tier_a64_fixups_t *f) {
    aput32(e, 0x14000000u);
    a64_add_fixup(f, e->len);
}

/* the epilogue: the three inner pairs, the frame-closing pair
 * (x30 rides home with x19), ret */
static void a64_epilogue(tier_a64_t *e) {
    a64_ldp_off(e, 25u, 26u, 48u);
    a64_ldp_off(e, 23u, 24u, 32u);
    a64_ldp_off(e, 21u, 22u, 16u);
    a64_ldp_post(e, 19u, 30u, 64u);
    aput32(e, 0xD65F03C0u); /* ret */
}

static int tier_emit_aarch64(
    const uint8_t *band, size_t band_len, size_t impl_off,
    pymergetic_rxf_intrinsic_compiler_tier_bridge_t bridge,
    pymergetic_rxf_intrinsic_compiler_tier_cond_t cond,
    pymergetic_rxf_intrinsic_compiler_tier_emitted_t *out
) {
    (void)band_len; /* the stream walk stays inside the Impl's own bounds */
    tier_scan_t scan;
    if (tier_scan(band, impl_off, &scan) != 0) {
        return -1;
    }
    if (tier_check_helpers(&scan, bridge, cond) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off), &impl
        )
        != 0) {
        return -1;
    }

    tier_a64_t e;
    e.code = out->code;
    e.len = 0u;
    e.cap = sizeof(out->code);
    e.err = 0;
    tier_a64_fixups_t f;
    f.n = 0u;
    f.err = 0;

    /* the label table: the byte each step START lands at, plus
     * the fall-off-the-end exit (the x86 arm's own law) */
    size_t label_at[PYMERGETIC_RXF_INTRINSIC_COMPILER_TIER_MAX_STEPS + 1u];
    for (size_t i = 0u; i <= scan.nsteps; ++i) {
        label_at[i] = 0u;
    }

    /* PROLOGUE: stp x19, x30, [sp, #-64]! — the frame opens with
     * the LINK REGISTER's pair (every blr clobbers x30; the
     * epilogue's ldp x19, x30 closes the frame and rets), then
     * three pairs spill x21..x26. sp stays 16-aligned through
     * the whole body (the fixed frame, no locals): every blr
     * site meets the AAPCS law. THE LAST WORD starts 0 (the
     * interpreter's own law — only a CALL updates it). */
    a64_stp_pre(&e, 19u, 30u, 64u);
    a64_stp_off(&e, 21u, 22u, 16u);
    a64_stp_off(&e, 23u, 24u, 32u);
    a64_stp_off(&e, 25u, 26u, 48u);
    a64_mov(&e, 21u, 0u); /* x21 = band */
    a64_mov(&e, 22u, 1u); /* x22 = band_len */
    a64_mov(&e, 23u, 2u); /* x23 = impl_off */
    a64_mov(&e, 24u, 3u); /* x24 = arch_id */
    a64_mov(&e, 25u, 4u); /* x25 = ctx */
    a64_mov_imm(&e, 26u, 0u); /* x26 = the last word: 0 at entry */
    /* the stream base: band + impl_off + payload_off — the
     * payload offset is a RELATIVE word (the Binary law: no
     * absolute band address rides the bytes); the small frame
     * walk answers an imm12 add, a wide one pays movz/movk */
    a64_add(&e, 20u, 0u, 2u); /* x20 = band + impl_off */
    {
        uint64_t poff = (uint64_t)impl.payload_off;
        if (poff <= 4095u) {
            a64_add_imm(&e, 20u, 20u, (uint32_t)poff);
        } else {
            a64_mov_imm(&e, 9u, poff);
            a64_add(&e, 20u, 20u, 9u);
        }
    }
    a64_mov_imm(&e, 19u, 0u); /* x19 = the pc: the first step */

    /* THE STEP CHAIN: each step lays at its label; the pc rides
     * x19 between steps, the label branches move it */
    for (size_t i = 0u; i < scan.nsteps; ++i) {
        label_at[i] = e.len;
        const tier_step_t *st = &scan.steps[i];
        size_t pc_of = scan.starts[i];
        switch (st->kind) {
        case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL: {
            /* THE BRIDGE CALL — the six AAPCS64 words: x0=band,
             * x1=band_len, x2=impl_off, x3=arch_id, x4=the
             * step's kind-word band offset, x5=ctx (the same
             * signature the x86 arm hands the bridge) */
            a64_mov(&e, 0u, 21u); /* x0 = band */
            a64_mov(&e, 1u, 22u); /* x1 = band_len */
            a64_mov(&e, 2u, 23u); /* x2 = impl_off */
            a64_mov(&e, 3u, 24u); /* x3 = arch_id */
            a64_add_lsl3(&e, 4u, 20u, 19u); /* x4 = stream + 8*pc */
            a64_mov(&e, 5u, 25u); /* x5 = ctx */
            a64_mov_imm(&e, 10u, (uint64_t)(uintptr_t)bridge);
            a64_blr_x10(&e);
            a64_mov(&e, 26u, 0u); /* the CALL updates the last word */
            /* the pc's advance: the NEW pc = the old pc + the
             * step's own stride (4 + argc) — the argc word is
             * re-read from the stream at run time (the no-bake
             * law): add x9, x19, #2 (the argc word: pc + 2
             * words in); ldr x9, [x20, x9, lsl #3]; add x9, x9,
             * #4 (the stride); add x19, x9, x19 (the old pc) */
            a64_add_imm(&e, 9u, 19u, 2u);
            a64_ldr_reg(&e, 9u, 20u, 9u);
            a64_add_imm(&e, 9u, 9u, 4u);
            a64_add(&e, 19u, 9u, 19u);
            break;
        }
        case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH: {
            /* the cond call: x0=band, x1=band_len, x2=ctx, x3=
             * the cond id (an immediate — an id is move-stable).
             * THE LAST WORD keeps x26: the cond answer lands in
             * x0 and never crosses. THE PC: each arm sets x19
             * to ITS OWN pc before the branch — the step the
             * arm lands at addresses its words through x19 (the
             * label move and the pc must agree). THE FORK:
             * cbnz x0 takes the then label, the fall-through
             * b takes the else label (the x86 test/jne law's
             * twin) */
            a64_mov(&e, 0u, 21u); /* x0 = band */
            a64_mov(&e, 1u, 22u); /* x1 = band_len */
            a64_mov(&e, 2u, 25u); /* x2 = ctx */
            a64_mov_imm(&e, 3u, st->cond);
            a64_mov_imm(&e, 10u, (uint64_t)(uintptr_t)cond);
            a64_blr_x10(&e);
            a64_mov_imm(&e, 19u, st->then_idx); /* x19 = the then pc */
            a64_cbnz_x0(&e, &f);                /* -> the then label */
            a64_mov_imm(&e, 19u, st->else_idx); /* x19 = the else pc */
            a64_b(&e, &f);                      /* -> the else label */
            (void)pc_of;
            break;
        }
        case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_JUMP: {
            /* movz/movk x19, the target pc; b the target's label */
            a64_mov_imm(&e, 19u, st->idx);
            a64_b(&e, &f);
            break;
        }
        case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_RETURN: {
            /* the last word answers; the epilogue closes the
             * frame (x30 rides home) and rets */
            a64_mov(&e, 0u, 26u); /* x0 = the last word */
            a64_epilogue(&e);
            break;
        }
        default:
            return -1;
        }
    }
    /* the fall-off-the-end: the interpreter's implicit return —
     * the last word whatever the body's calls left (x26) */
    label_at[scan.nsteps] = e.len;
    a64_mov(&e, 0u, 26u);
    a64_epilogue(&e);

    if (e.err != 0 || f.err != 0) {
        return -1;
    }

    /* ---- THE SECOND PASS: the branch fixups ----
     * The fixups were laid in stream order; each names the step
     * whose label it wants (a BRANCH lays cbnz (then) + b
     * (else); a JUMP lays one b). The patch law is emit.c's
     * aarch64 arm's own: the fixup's `at` names the byte AFTER
     * the 4-byte instruction; cbnz carries a signed imm19 in
     * units of 4 (bits 23..5), b a signed imm26 (bits 25..0). */
    {
        unsigned fix_i = 0u;
        for (size_t i = 0u; i < scan.nsteps; ++i) {
            const tier_step_t *st = &scan.steps[i];
            if (st->kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH) {
                /* the cbnz -> the then step */
                {
                    size_t target_label = 0u;
                    int found = 0;
                    for (size_t k = 0u; k < scan.nsteps; ++k) {
                        if (scan.starts[k] == st->then_idx) {
                            target_label = label_at[k];
                            found = 1;
                            break;
                        }
                    }
                    if (!found) {
                        return -1; /* the then target is not a step start */
                    }
                    a64_set_fixup(&f, fix_i, target_label);
                    ++fix_i;
                }
                /* the b -> the else step */
                {
                    size_t target_label = 0u;
                    int found = 0;
                    for (size_t k = 0u; k < scan.nsteps; ++k) {
                        if (scan.starts[k] == st->else_idx) {
                            target_label = label_at[k];
                            found = 1;
                            break;
                        }
                    }
                    if (!found) {
                        return -1;
                    }
                    a64_set_fixup(&f, fix_i, target_label);
                    ++fix_i;
                }
            } else if (st->kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_JUMP) {
                size_t target_label = 0u;
                int found = 0;
                for (size_t k = 0u; k < scan.nsteps; ++k) {
                    if (scan.starts[k] == st->idx) {
                        target_label = label_at[k];
                        found = 1;
                        break;
                    }
                }
                if (!found) {
                    return -1; /* the jump target is not a step start */
                }
                a64_set_fixup(&f, fix_i, target_label);
                ++fix_i;
            }
        }
        (void)fix_i;
    }
    for (unsigned k = 0u; k < f.n; ++k) {
        if (!f.items[k].has_target) {
            return -1; /* a branch that never landed */
        }
        size_t insn_at = f.items[k].at - 4u;
        int64_t delta = (int64_t)f.items[k].target - (int64_t)insn_at;
        if (delta % 4 != 0) {
            return -1; /* the fixed-width law: a branch lands on a word */
        }
        int64_t off = delta / 4;
        uint32_t op = (uint32_t)e.code[insn_at] | ((uint32_t)e.code[insn_at + 1u] << 8)
                    | ((uint32_t)e.code[insn_at + 2u] << 16)
                    | ((uint32_t)e.code[insn_at + 3u] << 24);
        if ((op & 0xFC000000u) == 0x14000000u) {
            /* b: signed imm26 */
            if (off < -0x2000000 || off > 0x1FFFFFF) {
                return -1;
            }
            uint32_t field = (uint32_t)(((uint64_t)off) & 0x3FFFFFFu);
            uint32_t patched = (op & 0xFC000000u) | field;
            e.code[insn_at] = (uint8_t)(patched & 0xFFu);
            e.code[insn_at + 1u] = (uint8_t)((patched >> 8) & 0xFFu);
            e.code[insn_at + 2u] = (uint8_t)((patched >> 16) & 0xFFu);
            e.code[insn_at + 3u] = (uint8_t)((patched >> 24) & 0xFFu);
        } else if ((op & 0xFF00001Fu) == 0xB5000000u) {
            /* cbnz x0: signed imm19 at bits 23..5 */
            if (off < -0x40000 || off > 0x3FFFF) {
                return -1;
            }
            uint32_t field = (uint32_t)(((uint64_t)off) & 0x7FFFFu);
            uint32_t patched = (op & 0xFF00001Fu) | (field << 5);
            e.code[insn_at] = (uint8_t)(patched & 0xFFu);
            e.code[insn_at + 1u] = (uint8_t)((patched >> 8) & 0xFFu);
            e.code[insn_at + 2u] = (uint8_t)((patched >> 16) & 0xFFu);
            e.code[insn_at + 3u] = (uint8_t)((patched >> 24) & 0xFFu);
        } else {
            return -1; /* a fixup that is not one of ours: refused */
        }
    }
    out->code_len = e.len;
    out->entry = 0u;
    return 0;
}

/* ------------------------------------------------------------------ */
/* THE WASM32 BACK END (W3 — the third arch)                            */
/* ------------------------------------------------------------------ */

/* the byte sink (emit.c's wasm_t law, this unit's own copy) */
typedef struct {
    uint8_t *code;
    size_t len;
    size_t cap;
    int err;
} tier_wasm_t;

static void tw_put(tier_wasm_t *e, uint8_t b) {
    if (e->len < e->cap) {
        e->code[e->len++] = b;
    } else {
        e->err = -1;
    }
}

/* an unsigned LEB128 (emit.c's wleb law) */
static void tw_leb(tier_wasm_t *e, uint64_t v) {
    for (;;) {
        uint8_t b = (uint8_t)(v & 0x7Fu);
        v >>= 7;
        if (v != 0u) {
            b |= 0x80u;
        }
        tw_put(e, b);
        if (v == 0u) {
            return;
        }
    }
}

/* a section: id, a 5-byte size placeholder (patched after — the
 * wpatch_leb law: the real LEB shifts the content back over the
 * unused placeholder bytes) */
static size_t tw_sect_open(tier_wasm_t *e, uint8_t id) {
    tw_put(e, id);
    for (unsigned i = 0u; i < 5u; ++i) {
        tw_put(e, 0u);
    }
    return e->len - 5u;
}

static void tw_sect_close(tier_wasm_t *e, size_t at) {
    size_t size = e->len - at - 5u;
    uint8_t leb[5];
    unsigned leb_len = 0u;
    uint64_t v = (uint64_t)size;
    for (;;) {
        uint8_t b = (uint8_t)(v & 0x7Fu);
        v >>= 7;
        if (v != 0u) {
            b |= 0x80u;
        }
        leb[leb_len++] = b;
        if (v == 0u) {
            break;
        }
    }
    memmove(e->code + at + leb_len, e->code + at + 5u, e->len - (at + 5u));
    e->len -= 5u - leb_len;
    for (unsigned i = 0u; i < leb_len; ++i) {
        e->code[at + i] = leb[i];
    }
}

/* i64.const — a signed LEB128. THE ARITHMETIC SHIFT LAW: the
 * value rides a signed shift so a negative answer's tail stays
 * all ones (emit.c's wi64_const spells the same loop with a
 * logical shift — its door bodies never lay a negative constant,
 * so the law was never exercised; the dispatch loop lays -1 (the
 * walk's refusal answer) and -8 (the words' align-down), and a
 * logical shift would run the tail past the 10-byte reach the
 * i64 varint allows). */
static void tw_const(tier_wasm_t *e, uint64_t raw) {
    int64_t v = (int64_t)raw;
    tw_put(e, 0x42u);
    for (;;) {
        uint8_t b = (uint8_t)((uint64_t)v & 0x7Fu);
        v >>= 7; /* arithmetic: a negative tail stays all ones */
        int done = ((v == 0 && (b & 0x40u) == 0u) || (v == -1 && (b & 0x40u) != 0u));
        if (!done) {
            b |= 0x80u;
        }
        tw_put(e, b);
        if (done) {
            return;
        }
    }
}

/* the local accessors and the arithmetic the two bodies spell */
static void tw_get(tier_wasm_t *e, unsigned l) {
    tw_put(e, 0x20u);
    tw_leb(e, (uint64_t)l);
}

static void tw_set(tier_wasm_t *e, unsigned l) {
    tw_put(e, 0x21u);
    tw_leb(e, (uint64_t)l);
}

static void tw_tee(tier_wasm_t *e, unsigned l) {
    tw_put(e, 0x22u);
    tw_leb(e, (uint64_t)l);
}

static void tw_add(tier_wasm_t *e) { tw_put(e, 0x7Cu); }
static void tw_sub(tier_wasm_t *e) { tw_put(e, 0x7Du); }
static void tw_mul(tier_wasm_t *e) { tw_put(e, 0x7Eu); }
static void tw_and(tier_wasm_t *e) { tw_put(e, 0x83u); }
static void tw_shr_u(tier_wasm_t *e) { tw_put(e, 0x88u); }
static void tw_popcnt(tier_wasm_t *e) { tw_put(e, 0x7Bu); }
static void tw_eq(tier_wasm_t *e) { tw_put(e, 0x51u); }
static void tw_ge_s(tier_wasm_t *e) { tw_put(e, 0x59u); }
static void tw_eqz(tier_wasm_t *e) { tw_put(e, 0x50u); }   /* i64.eqz: i64 -> i32 */
static void tw_eqz32(tier_wasm_t *e) { tw_put(e, 0x45u); } /* i32.eqz: i32 -> i32 */
static void tw_wrap(tier_wasm_t *e) { tw_put(e, 0xA7u); /* i32.wrap_i64 */ }
static void tw_block(tier_wasm_t *e, uint8_t type) {
    tw_put(e, 0x02u);
    tw_put(e, type);
}

static void tw_loop(tier_wasm_t *e, uint8_t type) {
    tw_put(e, 0x03u);
    tw_put(e, type);
}

static void tw_if(tier_wasm_t *e, uint8_t type) {
    tw_put(e, 0x04u);
    tw_put(e, type);
}

static void tw_else(tier_wasm_t *e) { tw_put(e, 0x05u); }
static void tw_end(tier_wasm_t *e) { tw_put(e, 0x0Bu); }
static void tw_br(tier_wasm_t *e, uint32_t depth) {
    tw_put(e, 0x0Cu);
    tw_leb(e, (uint64_t)depth);
}

static void tw_br_if(tier_wasm_t *e, uint32_t depth) {
    tw_put(e, 0x0Du);
    tw_leb(e, (uint64_t)depth);
}

static void tw_call(tier_wasm_t *e, uint32_t fn) {
    tw_put(e, 0x10u);
    tw_leb(e, (uint64_t)fn);
}

static void tw_return(tier_wasm_t *e) { tw_put(e, 0x0Fu); }
static void tw_unreachable(tier_wasm_t *e) { tw_put(e, 0x00u); }

/* the memory ops (the address rides the stack as i32 — wasm's
 * own law; the static offset carries the RELATIVE part) */
static void tw_load(tier_wasm_t *e, uint32_t off) { /* i64.load */
    tw_put(e, 0x29u);
    tw_put(e, 0x00u); /* alignment hint: 2^0 (byte-aligned, honest for any band place) */
    tw_leb(e, (uint64_t)off);
}

static void tw_load8(tier_wasm_t *e, uint32_t off) { /* i64.load8_u — 0x31: the i64 loads ride 0x29..0x35; 0x2F is i32.load16_u */
    tw_put(e, 0x31u);
    tw_put(e, 0x00u);
    tw_leb(e, (uint64_t)off);
}

static void tw_store(tier_wasm_t *e, uint32_t off) { /* i64.store */
    tw_put(e, 0x37u);
    tw_put(e, 0x00u);
    tw_leb(e, (uint64_t)off);
}

/* one type's bytes: 0x60, the params, the results (emit.c's law) */
static void tw_functype(tier_wasm_t *e, unsigned nparams) {
    tw_put(e, 0x60u);
    tw_leb(e, (uint64_t)nparams);
    for (unsigned i = 0u; i < nparams; ++i) {
        tw_put(e, 0x7Eu); /* i64 */
    }
    tw_leb(e, 1u);       /* one result */
    tw_put(e, 0x7Eu);     /* i64 */
}

/* the distinct slots the stream calls (first-use order — the
 * import table's own order); a slot seen with TWO arities
 * refuses (one slot, one word shape — the door's law) */
#define TIER_WASM_MAX_SLOTS 16u

typedef struct {
    uint64_t slot;
    uint64_t arity;
    unsigned type_idx;
} tier_wslot_t;

/* PLACE_OF's body — the id -> payload-place walk (the header
 * comment spells the law): the root pair table linearly, then
 * the found object's own header walk spelled generically within
 * its reach. Locals (i64, after the two params): 2 = i (pair
 * index), 3 = pid, 4 = off, 5 = gate, 6 = p (the prefix
 * cursor / the running word place), 7 = c (the caps byte under
 * the loop), 8 = nw (the word count), 9 = count, 10 = k (the
 * caps loop cursor) / idx (the running word index). */
static void tw_place_of_body(
    tier_wasm_t *e, uint32_t pair_count_at, uint32_t pairs_at
) {
    /* i = 0; count = the root's index.count word */
    tw_const(e, 0u);
    tw_set(e, 2u);
    tw_get(e, 0u);
    tw_wrap(e);
    tw_load(e, pair_count_at);
    tw_set(e, 9u);
    /* the pair walk */
    tw_loop(e, 0x40u);
    {
        /* if i >= count: not in the band */
        tw_get(e, 2u);
        tw_get(e, 9u);
        tw_ge_s(e);
        tw_if(e, 0x40u);
        tw_const(e, (uint64_t)-(int64_t)1);
        tw_return(e);
        tw_end(e);
        /* pid = pair[i].id */
        tw_get(e, 0u);
        tw_get(e, 2u);
        tw_const(e, 16u);
        tw_mul(e);
        tw_add(e);
        tw_wrap(e);
        tw_load(e, pairs_at);
        tw_set(e, 3u);
        /* if pid == id: the found branch */
        tw_get(e, 3u);
        tw_get(e, 1u);
        tw_eq(e);
        tw_if(e, 0x40u);
        {
            /* off = pair[i].offset */
            tw_get(e, 0u);
            tw_get(e, 2u);
            tw_const(e, 16u);
            tw_mul(e);
            tw_add(e);
            tw_wrap(e);
            tw_load(e, pairs_at + 8u);
            tw_set(e, 4u);
            /* gate = load8(band + off) */
            tw_get(e, 0u);
            tw_get(e, 4u);
            tw_add(e);
            tw_wrap(e);
            tw_load8(e, 0u);
            tw_set(e, 5u);
            /* the anchor: no object starts here */
            tw_get(e, 5u);
            tw_const(e, 1u);
            tw_and(e);
            tw_eqz(e);
            tw_if(e, 0x40u);
            tw_const(e, (uint64_t)-(int64_t)1);
            tw_return(e);
            tw_end(e);
            /* an extension chain: beyond this walk's reach —
             * refused (the honest boundary; the objects the
             * compose/value doors lay carry none) */
            tw_get(e, 5u);
            tw_const(e, 0x80u);
            tw_and(e);
            tw_eqz(e);
            tw_eqz32(e);
            tw_if(e, 0x40u);
            tw_const(e, (uint64_t)-(int64_t)1);
            tw_return(e);
            tw_end(e);
            /* caps 1 and caps 2 must both be present */
            tw_get(e, 5u);
            tw_const(e, 4u);
            tw_and(e);
            tw_eqz(e);
            tw_if(e, 0x40u);
            tw_const(e, (uint64_t)-(int64_t)1);
            tw_return(e);
            tw_end(e);
            tw_get(e, 5u);
            tw_const(e, 8u);
            tw_and(e);
            tw_eqz(e);
            tw_if(e, 0x40u);
            tw_const(e, (uint64_t)-(int64_t)1);
            tw_return(e);
            tw_end(e);
            /* c1 (caps byte 1) — the first caps byte after the gate
             * (no ext chain: the caps bytes stand in number order) */
            tw_get(e, 0u);
            tw_get(e, 4u);
            tw_add(e);
            tw_wrap(e);
            tw_load8(e, 1u);
            tw_set(e, 7u);
            /* a size field overrides the payload start — beyond
             * this walk's reach: refused (the honest boundary) */
            tw_get(e, 7u);
            tw_const(e, 0x0Cu);
            tw_and(e);
            tw_eqz(e);
            tw_eqz32(e);
            tw_if(e, 0x40u);
            tw_const(e, (uint64_t)-(int64_t)1);
            tw_return(e);
            tw_end(e);
            /* p = 1 + ncaps (the gate, the caps bytes) */
            tw_get(e, 5u);
            tw_const(e, 2u);
            tw_shr_u(e);
            tw_const(e, 0x1Fu);
            tw_and(e);
            tw_popcnt(e);
            tw_const(e, 1u);
            tw_add(e);
            tw_set(e, 6u);
            /* the small fields in prefix walk order (c1's bits) */
            {
                static const struct {
                    uint64_t bit;  /* c1's bit */
                    uint64_t wide; /* the room the bit names */
                } c1_fields[6] = {
                    {0x01u, 8u}, /* type.face */
                    {0x02u, 8u}, /* type.impl */
                    {0x10u, 1u}, /* payload.short */
                    {0x20u, 8u}, /* payload.long */
                    {0x40u, 1u}, /* trash.short */
                    {0x80u, 8u}, /* trash.long */
                };
                for (unsigned f = 0u; f < 6u; ++f) {
                    tw_get(e, 7u);
                    tw_const(e, c1_fields[f].bit);
                    tw_and(e);
                    tw_eqz(e);
                    tw_eqz32(e);
                    tw_if(e, 0x40u);
                    tw_get(e, 6u);
                    tw_const(e, c1_fields[f].wide);
                    tw_add(e);
                    tw_set(e, 6u);
                    tw_end(e);
                }
            }
            /* name_len's prefix byte (caps 2 bit 3) */
            tw_get(e, 0u);
            tw_get(e, 4u);
            tw_add(e);
            tw_wrap(e);
            tw_load8(e, 2u);
            tw_const(e, 8u);
            tw_and(e);
            tw_eqz(e);
            tw_eqz32(e);
            tw_if(e, 0x40u);
            tw_get(e, 6u);
            tw_const(e, 1u);
            tw_add(e);
            tw_set(e, 6u);
            tw_end(e);
            /* nw = the set word bits of every caps byte 2..8
             * (name_len is a prefix field, not a word); the
             * no-ext gate names caps 1..5 only, so caps 6..8 are
             * absent (0) — the count walks them anyway, the
             * honest shape */
            tw_const(e, 0u);
            tw_set(e, 8u);
            for (unsigned k = 2u; k <= 8u; ++k) {
                /* c = the caps byte k when the gate names it; the
                 * byte's PLACE counts the present caps bytes before
                 * it (they stand in number order after the gate, not
                 * at their own numbers — the header walk's own law) */
                if (k <= 5u) {
                    tw_get(e, 5u);
                    tw_const(e, (uint64_t)(1u << (k + 1u)));
                    tw_and(e);
                    tw_eqz(e);
                    tw_eqz32(e); /* present: load it */
                    tw_if(e, 0x7Eu); /* (result i64): the byte or 0 */
                    /* the byte index: 1 + popcnt(gate & bits 2..k) */
                    tw_get(e, 0u);
                    tw_get(e, 4u);
                    tw_add(e);
                    tw_get(e, 5u);
                    tw_const(e, (uint64_t)((1u << (k + 1u)) - 4u)); /* bits 2..k */
                    tw_and(e);
                    tw_popcnt(e);
                    tw_const(e, 1u);
                    tw_add(e);
                    tw_add(e); /* band + off + the byte index */
                    tw_wrap(e);
                    tw_load8(e, 0u);
                    tw_else(e);
                    tw_const(e, 0u);
                    tw_end(e);
                } else {
                    tw_const(e, 0u);
                }
                tw_set(e, 7u);
                /* nw += the byte's word bits */
                if (k == 2u) {
                    tw_get(e, 7u);
                    tw_const(e, 0xF7u); /* name_len is not a word */
                    tw_and(e);
                    tw_popcnt(e);
                } else {
                    tw_get(e, 7u);
                    tw_popcnt(e);
                }
                tw_get(e, 8u);
                tw_add(e);
                tw_set(e, 8u);
            }
            /* words follow: the prefix pads to 8, words_start = p */
            tw_get(e, 8u);
            tw_eqz(e);
            tw_eqz32(e);
            tw_if(e, 0x40u);
            tw_get(e, 6u);
            tw_const(e, 7u);
            tw_add(e);
            tw_const(e, (uint64_t)-(int64_t)8);
            tw_and(e);
            tw_set(e, 6u);
            tw_end(e);
            /* the pairs-length terms: inherit (c3 bit 6, 16/pair),
             * field (c5 bit 3, 16), include (c7 bit 1, 8), binary
             * (c7 bit 2, 16), alias (c7 bit 5, 16) — each count
             * read at its own word place. The walk re-walks the
             * word bits in order keeping the running index l10;
             * a count bit's word stands at words_start + 8*idx
             * (the count word IS a word bit — its place is the
             * index it holds, counted before it lands). p still
             * holds words_start here. */
            tw_const(e, 0u);
            tw_set(e, 10u); /* idx: the word index cursor */
            for (unsigned k = 2u; k <= 8u; ++k) {
                for (unsigned b = 0u; b < 8u; ++b) {
                    /* caps 6..8: absent (0) — the walk skips their
                     * bits naturally below (c & bit == 0) */
                    /* c = the caps byte k, or 0 when the gate does
                     * not name it */
                    if (k <= 5u) {
                        tw_get(e, 5u);
                        tw_const(e, (uint64_t)(1u << (k + 1u)));
                        tw_and(e);
                        tw_eqz(e);
                        tw_eqz32(e); /* present: run the bit walk */
                        tw_if(e, 0x40u);
                    }
                    /* load the byte into c7 — its PLACE counts the
                     * present caps bytes before it (number order);
                     * name_len (k=2, b=3) is a prefix field, not a
                     * word — mask it out before the word test */
                    tw_get(e, 0u);
                    tw_get(e, 4u);
                    tw_add(e);
                    tw_get(e, 5u);
                    tw_const(e, (uint64_t)((1u << (k + 1u)) - 4u)); /* bits 2..k */
                    tw_and(e);
                    tw_popcnt(e);
                    tw_const(e, 1u);
                    tw_add(e);
                    tw_add(e); /* band + off + the byte index */
                    tw_wrap(e);
                    tw_load8(e, 0u);
                    if (k == 2u) {
                        tw_const(e, 0xF7u); /* ~name_len */
                        tw_and(e);
                    }
                    tw_set(e, 7u);
                    /* is THIS bit a set word bit? */
                    tw_get(e, 7u);
                    tw_const(e, (uint64_t)(1u << b));
                    tw_and(e);
                    tw_eqz(e);
                    tw_eqz32(e); /* set: count the word */
                    tw_if(e, 0x40u);
                    /* idx += 1 — this bit's word is the idx-th */
                    tw_get(e, 10u);
                    tw_const(e, 1u);
                    tw_add(e);
                    tw_set(e, 10u);
                    /* a count bit? read the count word at
                     * off + words_start + 8*(idx-1) and weigh it */
                    {
                        uint64_t per = 0u;
                        if (k == 3u && b == 6u) {
                            per = 16u; /* inherit.bases.count */
                        } else if (k == 5u && b == 3u) {
                            per = 16u; /* layout.field.count */
                        } else if (k == 7u && b == 1u) {
                            per = 8u; /* code.include.count */
                        } else if (k == 7u && b == 2u) {
                            per = 16u; /* code.binary.count */
                        } else if (k == 7u && b == 5u) {
                            per = 16u; /* code.alias.count */
                        }
                        if (per != 0u) {
                            /* p += per * the count word at
                             * band + off + words_start + 8*(idx-1) */
                            tw_get(e, 0u);
                            tw_get(e, 4u);
                            tw_add(e);
                            tw_get(e, 6u); /* words_start (== p here) */
                            tw_get(e, 10u);
                            tw_const(e, 1u);
                            tw_sub(e);
                            tw_const(e, 8u);
                            tw_mul(e);
                            tw_add(e); /* ws + 8*(idx-1) */
                            tw_add(e); /* + band + off: the count word's place */
                            tw_wrap(e);
                            tw_load(e, 0u); /* the count */
                            tw_const(e, per);
                            tw_mul(e);
                            tw_get(e, 6u); /* p joins the product */
                            tw_add(e);
                            tw_set(e, 6u);
                        }
                    }
                    tw_end(e); /* the bit clear */
                    if (k <= 5u) {
                        tw_end(e); /* the byte absent */
                    }
                }
            }
            /* p += 8 * nw — the words themselves */
            tw_get(e, 6u);
            tw_get(e, 8u);
            tw_const(e, 8u);
            tw_mul(e);
            tw_add(e);
            tw_set(e, 6u);
            /* the answer: band + off + p — the ABSOLUTE place in
             * linear memory, computed at run time, never baked */
            tw_get(e, 0u);
            tw_get(e, 4u);
            tw_add(e);
            tw_get(e, 6u);
            tw_add(e);
            tw_return(e);
        }
        tw_end(e);
        /* i += 1; the loop rides */
        tw_get(e, 2u);
        tw_const(e, 1u);
        tw_add(e);
        tw_set(e, 2u);
        tw_br(e, 0u);
    }
    tw_end(e);
    tw_unreachable(e); /* the pair count bounds the walk — the loop never falls off */
}

/* PLACE_OF's fold: the place on the stack -> the value word (0
 * when the walk refused). The entry's scratch l7 carries the
 * place. */
static void tw_place_fold(tier_wasm_t *e) {
    tw_tee(e, 7u);
    tw_const(e, 0u);
    tw_ge_s(e);
    tw_if(e, 0x7Eu); /* (result i64) */
    tw_get(e, 7u);
    tw_wrap(e);
    tw_load(e, 0u);
    tw_else(e);
    tw_const(e, 0u);
    tw_end(e);
}

/* one argv VALUE WORD onto the stack: place_of(band, the stream
 * word at id_off) folded through tw_place_fold */
static void tw_value_word(tier_wasm_t *e, uint32_t place_of_fn, uint32_t id_off) {
    tw_get(e, 0u); /* band */
    tw_get(e, 0u);
    tw_get(e, 2u);
    tw_add(e);
    tw_wrap(e);
    tw_load(e, id_off); /* the argv id, re-read from the stream */
    tw_call(e, place_of_fn);
    tw_place_fold(e);
}

/* the wasm32 stream-emit: the module the header comment spells */
static int tier_emit_wasm32(
    const uint8_t *band, size_t band_len, size_t impl_off,
    pymergetic_rxf_intrinsic_compiler_tier_bridge_t bridge,
    pymergetic_rxf_intrinsic_compiler_tier_cond_t cond,
    pymergetic_rxf_intrinsic_compiler_tier_emitted_t *out
) {
    (void)bridge; /* no host C on the wasm seat — the module spells the walk */
    (void)cond;
    if (band == 0 || out == 0) {
        return -1;
    }
    tier_scan_t scan;
    if (tier_scan(band, impl_off, &scan) != 0) {
        return -1;
    }
    /* THE W3 CUTS: a Face-id CALL target (the composed callee), the
     * field doors (slots 13/14 — the field-place walk) and a slot
     * whose calls carry two arities all refuse the emit */
    tier_wslot_t slots[TIER_WASM_MAX_SLOTS];
    unsigned nslots = 0u;
    for (size_t i = 0u; i < scan.nsteps; ++i) {
        const tier_step_t *st = &scan.steps[i];
        if (st->kind != PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL) {
            continue;
        }
        if (st->target > 15u) {
            return -1; /* the composed-callee cut: refused (W4's work) */
        }
        if (st->target == 13u || st->target == 14u) {
            return -1; /* the field doors: the field-place walk is W4's work */
        }
        unsigned found = 0u;
        for (unsigned s = 0u; s < nslots; ++s) {
            if (slots[s].slot == st->target) {
                if (slots[s].arity != st->argc) {
                    return -1; /* one slot, one word shape — the door's law */
                }
                found = 1u;
                break;
            }
        }
        if (found == 0u) {
            if (nslots >= TIER_WASM_MAX_SLOTS) {
                return -1;
            }
            slots[nslots].slot = st->target;
            slots[nslots].arity = st->argc;
            slots[nslots].type_idx = 0u;
            ++nslots;
        }
    }
    /* the emit-time layout walks (the same law the native arms'
     * payload_off baking keeps — RELATIVE words, the bases ride
     * the entry's arguments):
     *   - the origin Impl's payload_off: the stream base's own part
     *   - the root's index.count word place and its payload start:
     *     where the saved band's pair table stands (place_of's
     *     baked law — the aarch64 guest leaf's own shape) */
    pymergetic_rxf_intrinsic_core_layout_t impl;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, impl_off), &impl
        )
        != 0) {
        return -1;
    }
    if (impl.payload_off > 0xFFFFFFFul) {
        return -1; /* the load offsets ride a u32 — the honest cap */
    }
    pymergetic_rxf_intrinsic_core_layout_t root;
    if (pymergetic_rxf_intrinsic_core_layout_read(band, &root) != 0) {
        return -1;
    }
    size_t count_place = 0u;
    if (pymergetic_rxf_intrinsic_core_caps_get(&root.header, 2u) == 0u
        || (pymergetic_rxf_intrinsic_core_caps_get(&root.header, 2u)
            & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT)
               == 0u
        || pymergetic_rxf_intrinsic_core_word_place(
               &root, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_INDEX_COUNT, &count_place
           )
               != 0
        || root.payload_off > 0xFFFFFFFul) {
        return -1; /* no pair table: the wasm arm needs the saved band */
    }
    /* the memory's min pages: the band bytes must sit in it (the
     * W2 single-page law does not hold for a promoted body) */
    uint64_t pages = ((uint64_t)band_len + 65535u) / 65536u;
    if (pages == 0u) {
        pages = 1u;
    }
    /* the type table: the entry (5 words), place_of (2 words), one
     * per other distinct arity (the 2-word arity shares place_of's
     * own type — the doors' word shapes are their arities) */
    unsigned arity_types[7]; /* arity 1..6 -> the type index */
    for (unsigned a = 0u; a < 7u; ++a) {
        arity_types[a] = 0u;
    }
    tier_wasm_t e;
    e.code = out->code;
    e.len = 0u;
    e.cap = sizeof(out->code);
    e.err = 0;
    /* the module magic */
    tw_put(&e, 0x00u);
    tw_put(&e, 0x61u);
    tw_put(&e, 0x73u);
    tw_put(&e, 0x6Du);
    tw_put(&e, 0x01u);
    tw_put(&e, 0x00u);
    tw_put(&e, 0x00u);
    tw_put(&e, 0x00u);
    /* the type section */
    {
        unsigned ntypes = 2u; /* the entry, place_of */
        for (unsigned s = 0u; s < nslots; ++s) {
            if (slots[s].arity >= 1u && slots[s].arity <= 6u
                && slots[s].arity != 2u && arity_types[slots[s].arity] == 0u) {
                arity_types[slots[s].arity] = 1u; /* seen — the index lands below */
                ++ntypes;
            }
        }
        size_t at = tw_sect_open(&e, 0x01u);
        tw_leb(&e, (uint64_t)ntypes);
        tw_functype(&e, 5u);  /* t0: the entry */
        tw_functype(&e, 2u);  /* t1: place_of (and the two-word doors) */
        unsigned next_type = 2u;
        for (unsigned s = 0u; s < nslots; ++s) {
            uint64_t a = slots[s].arity;
            if (a < 1u || a > 6u) {
                return -1; /* the scan caps argc at 6 — the honest guard */
            }
            if (a == 2u) {
                slots[s].type_idx = 1u;
            } else if (arity_types[a] != 0u && arity_types[a] != 1u) {
                slots[s].type_idx = arity_types[a];
            } else {
                arity_types[a] = next_type;
                slots[s].type_idx = next_type;
                ++next_type;
                tw_functype(&e, (unsigned)a);
            }
        }
        tw_sect_close(&e, at);
    }
    /* the import section: one entry per distinct slot */
    {
        size_t at = tw_sect_open(&e, 0x02u);
        tw_leb(&e, (uint64_t)nslots);
        for (unsigned s = 0u; s < nslots; ++s) {
            tw_leb(&e, 5u); /* "doors" */
            tw_put(&e, 'd');
            tw_put(&e, 'o');
            tw_put(&e, 'o');
            tw_put(&e, 'r');
            tw_put(&e, 's');
            /* the name: "s<slot>" */
            char name[16];
            name[0] = 's';
            unsigned nl = 1u;
            uint64_t v = slots[s].slot;
            char tmp[16];
            unsigned tl = 0u;
            do {
                tmp[tl++] = (char)('0' + (v % 10u));
                v /= 10u;
            } while (v != 0u && tl < sizeof(tmp));
            while (tl != 0u) {
                name[nl++] = tmp[--tl];
            }
            tw_leb(&e, (uint64_t)nl);
            for (unsigned c = 0u; c < nl; ++c) {
                tw_put(&e, (uint8_t)name[c]);
            }
            tw_put(&e, 0x00u); /* kind: function */
            tw_leb(&e, (uint64_t)slots[s].type_idx);
        }
        tw_sect_close(&e, at);
    }
    /* the function section: place_of (index nslots), the entry f
     * (index nslots + 1) */
    {
        size_t at = tw_sect_open(&e, 0x03u);
        tw_leb(&e, 2u);
        tw_leb(&e, 1u); /* place_of: the 2-word type */
        tw_leb(&e, 0u); /* the entry: the 5-word type */
        tw_sect_close(&e, at);
    }
    /* the memory section: min pages for the band, no max (the
     * runtime owns the growth) */
    {
        size_t at = tw_sect_open(&e, 0x05u);
        tw_leb(&e, 1u);
        tw_put(&e, 0x00u); /* min only */
        tw_leb(&e, pages);
        tw_sect_close(&e, at);
    }
    /* the export section: "f" (the entry) and "mem" (the seat
     * seeds and reads the band bytes through it) */
    {
        size_t at = tw_sect_open(&e, 0x07u);
        tw_leb(&e, 2u);
        tw_put(&e, 0x01u); /* "f" */
        tw_put(&e, (uint8_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_WASM_NAME);
        tw_put(&e, 0x00u);                   /* kind: function */
        tw_leb(&e, (uint64_t)(nslots + 1u)); /* the entry's index */
        tw_put(&e, 0x03u);                   /* "mem" */
        tw_put(&e, 'm');
        tw_put(&e, 'e');
        tw_put(&e, 'm');
        tw_put(&e, 0x02u); /* kind: memory */
        tw_leb(&e, 0u);
        tw_sect_close(&e, at);
    }
    /* the code section: place_of's body, then the entry's */
    {
        size_t at = tw_sect_open(&e, 0x0Au);
        tw_leb(&e, 2u);
        /* ---- place_of (function index nslots): 9 i64 locals ---- */
        {
            size_t body_at = e.len;
            for (unsigned i = 0u; i < 5u; ++i) {
                tw_put(&e, 0u);
            }
            tw_leb(&e, 1u); /* one local group */
            tw_leb(&e, 9u);
            tw_put(&e, 0x7Eu);
            tw_place_of_body(&e, (uint32_t)count_place, (uint32_t)root.payload_off);
            tw_end(&e);
            tw_sect_close(&e, body_at);
        }
        /* ---- the entry f (function index nslots + 1): 5 i64 locals
         *         l5 = the last word, l6 = the pc, l7 = the place
         *         scratch, l8 = the answer scratch, l9 = the argc
         *         scratch ---- */
        {
            size_t body_at = e.len;
            for (unsigned i = 0u; i < 5u; ++i) {
                tw_put(&e, 0u);
            }
            tw_leb(&e, 1u);
            tw_leb(&e, 5u);
            tw_put(&e, 0x7Eu);
            uint32_t place_of_fn = (uint32_t)nslots;
            /* last = 0, pc = 0 */
            tw_const(&e, 0u);
            tw_set(&e, 5u);
            tw_const(&e, 0u);
            tw_set(&e, 6u);
            /* the block nest: $done (i64) > $loop > $s0..$s(N-1) >
             * $dispatch */
            tw_block(&e, 0x7Eu); /* $done */
            tw_loop(&e, 0x40u);  /* $loop */
            for (size_t k = 0u; k < scan.nsteps; ++k) {
                tw_block(&e, 0x40u); /* $sK */
            }
            tw_block(&e, 0x40u); /* $dispatch */
            {
                /* the br_table: one entry per stream word, default
                 * the fall-off; the depths count from inside
                 * $dispatch: step k's pad sits nsteps-k out. THE
                 * COUNT LAW: the vec's count names the TARGET
                 * entries, the DEFAULT rides as one extra label
                 * after the vector (the binary format's own
                 * spelling: 0x0E n l* lN) */
                tw_get(&e, 6u);
                tw_wrap(&e);
                tw_put(&e, 0x0Eu);
                tw_leb(&e, (uint64_t)scan.steps_words);
                for (size_t w = 0u; w < scan.steps_words; ++w) {
                    uint32_t depth = 0u; /* a gap (a mid-step pc): the fall-off — never fires, the scan's pc transitions land on starts */
                    for (size_t k = 0u; k < scan.nsteps; ++k) {
                        if (scan.starts[k] == w) {
                            depth = (uint32_t)(scan.nsteps - k);
                            break;
                        }
                    }
                    tw_leb(&e, (uint64_t)depth);
                }
                tw_leb(&e, 0u); /* the default: $dispatch's own end */
            }
            tw_end(&e); /* $dispatch closes — the default lands here */
            /* THE FALL-OFF: the interpreter's implicit return — the
             * last word (0 when no call ran) */
            tw_get(&e, 5u);
            tw_br(&e, (uint32_t)scan.nsteps + 1u);
            /* the pads' bodies, REVERSE step order (the pad k's
             * region sits after $s(k)'s end); from a pad body:
             * br k -> $loop, br k+1 -> $done */
            for (size_t ki = scan.nsteps; ki-- > 0u;) {
                size_t k = ki;
                const tier_step_t *st = &scan.steps[k];
                size_t pc = scan.starts[k];
                tw_end(&e); /* $s(k) closes — its pad region begins */
                switch (st->kind) {
                case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL: {
                    /* the import of this slot (first-use order) */
                    unsigned imp = 0u;
                    int imp_found = 0;
                    for (unsigned s = 0u; s < nslots; ++s) {
                        if (slots[s].slot == st->target) {
                            imp = s;
                            imp_found = 1;
                            break;
                        }
                    }
                    if (imp_found == 0) {
                        return -1; /* unreachable: the collect above laid every slot */
                    }
                    /* the argv value words (the ids re-read from the
                     * stream), the import call, the answer */
                    for (uint64_t w = 0u; w < st->argc; ++w) {
                        uint64_t rel = (uint64_t)impl.payload_off + 8u * (pc + 3u + w);
                        if (rel > 0xFFFFFFFul) {
                            return -1;
                        }
                        tw_value_word(&e, place_of_fn, (uint32_t)rel);
                    }
                    tw_call(&e, (uint32_t)imp);
                    tw_set(&e, 8u);
                    /* the result store: the result id's word sits
                     * argc words past the argv — the id re-read at
                     * run time (the no-bake law) */
                    {
                        uint64_t rel = (uint64_t)impl.payload_off + 8u * (pc + 2u);
                        if (rel > 0xFFFFFFFul) {
                            return -1;
                        }
                        tw_get(&e, 0u);
                        tw_get(&e, 2u);
                        tw_add(&e);
                        tw_wrap(&e);
                        tw_load(&e, (uint32_t)rel); /* argc */
                        tw_set(&e, 9u);
                    }
                    tw_get(&e, 0u); /* place_of's band — stays under the address build */
                    tw_get(&e, 0u);
                    tw_get(&e, 2u);
                    tw_add(&e);
                    tw_const(&e, (uint64_t)impl.payload_off + 8u * (pc + 3u));
                    tw_add(&e);
                    tw_get(&e, 9u);
                    tw_const(&e, 8u);
                    tw_mul(&e);
                    tw_add(&e);
                    tw_wrap(&e);
                    tw_load(&e, 0u); /* the result id */
                    tw_call(&e, place_of_fn);
                    tw_tee(&e, 7u);
                    tw_const(&e, 0u);
                    tw_ge_s(&e);
                    tw_if(&e, 0x40u);
                    tw_get(&e, 7u);
                    tw_wrap(&e);
                    tw_get(&e, 8u);
                    tw_store(&e, 0u);
                    tw_end(&e);
                    /* the last word: only a CALL updates it */
                    tw_get(&e, 8u);
                    tw_set(&e, 5u);
                    /* the pc's advance: pc + 4 + argc (re-read) */
                    tw_get(&e, 6u);
                    tw_const(&e, 4u);
                    tw_add(&e);
                    tw_get(&e, 9u);
                    tw_add(&e);
                    tw_set(&e, 6u);
                    tw_br(&e, (uint32_t)k);
                    break;
                }
                case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH: {
                    /* the cond id bakes (an id is move-stable); the
                     * word rides place_of's fold */
                    tw_get(&e, 0u);
                    tw_const(&e, st->cond);
                    tw_call(&e, place_of_fn);
                    tw_place_fold(&e);
                    tw_set(&e, 8u);
                    /* pc = then; br_if $loop on the word; pc = else;
                     * br $loop */
                    tw_const(&e, st->then_idx);
                    tw_set(&e, 6u);
                    tw_get(&e, 8u);
                    tw_eqz(&e);
                    tw_eqz32(&e);
                    tw_br_if(&e, (uint32_t)k);
                    tw_const(&e, st->else_idx);
                    tw_set(&e, 6u);
                    tw_br(&e, (uint32_t)k);
                    break;
                }
                case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_JUMP: {
                    tw_const(&e, st->idx);
                    tw_set(&e, 6u);
                    tw_br(&e, (uint32_t)k);
                    break;
                }
                case PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_RETURN: {
                    tw_get(&e, 5u);
                    tw_br(&e, (uint32_t)k + 1u);
                    break;
                }
                default:
                    return -1;
                }
            }
            tw_end(&e);  /* $loop closes — every pad brs away, the fall-through never runs */
            tw_unreachable(&e); /* $done's fall-through: the nest never falls out */
            tw_end(&e);  /* $done closes — the last word rides the value stack */
            tw_end(&e);  /* the function ends */
            tw_sect_close(&e, body_at);
        }
        tw_sect_close(&e, at);
    }
    if (e.err != 0) {
        return -1;
    }
    out->code_len = e.len;
    out->entry = 0u; /* the export IS the entry */
    return 0;
}

/* ------------------------------------------------------------------ */
/* THE ARCH FORK (T3 the fork, W3 the third arm — the public door)      */
/* ------------------------------------------------------------------ */

int pymergetic_rxf_intrinsic_compiler_tier_emit_arch(
    const uint8_t *band, size_t band_len, size_t impl_off, uint64_t arch_id,
    pymergetic_rxf_intrinsic_compiler_tier_bridge_t bridge,
    pymergetic_rxf_intrinsic_compiler_tier_cond_t cond,
    pymergetic_rxf_intrinsic_compiler_tier_emitted_t *out
) {
    /* ROUND S6 — THE EMIT READS THE NAME: the arch id resolves to
     * its object, the object's identity.name decides the branch
     * (emit.c — emit_target_of_arch, the ONE mapping). The
     * stream-emit's own law keeps: x86_64, aarch64 and wasm32
     * lay (W3 — the trilogy closed); a name nobody knows refuses
     * with the word. */
    uint8_t arch_name[64];
    size_t arch_name_len = 0u;
    int target = pymergetic_rxf_intrinsic_compiler_emit_target_of_arch(
        band, band_len, arch_id, arch_name, sizeof(arch_name), &arch_name_len
    );
    if (target == (int)PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64) {
        return tier_emit_x86_64(band, band_len, impl_off, bridge, cond, out);
    }
    if (target == (int)PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_AARCH64) {
        return tier_emit_aarch64(band, band_len, impl_off, bridge, cond, out);
    }
    if (target == (int)PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_WASM32) {
        return tier_emit_wasm32(band, band_len, impl_off, bridge, cond, out);
    }
    return -1; /* an unknown name: the arch is not known (the resolver named it) */
}

int pymergetic_rxf_intrinsic_compiler_tier_emit(
    const uint8_t *band, size_t band_len, size_t impl_off,
    pymergetic_rxf_intrinsic_compiler_tier_bridge_t bridge,
    pymergetic_rxf_intrinsic_compiler_tier_cond_t cond,
    pymergetic_rxf_intrinsic_compiler_tier_emitted_t *out
) {
    /* the host-arch sugar (T1/T2's own signature): the callers
     * that name no arch emit for the seed's x86_64 word — the
     * door still resolves the NAME (S6), the constant only names
     * which object to read */
    return pymergetic_rxf_intrinsic_compiler_tier_emit_arch(
        band, band_len, impl_off, 40u, bridge, cond, out
    );
}
