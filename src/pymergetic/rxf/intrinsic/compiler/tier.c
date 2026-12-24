/* pymergetic.rxf.intrinsic.compiler.tier — the unit.
 *
 * The header is the ABI (tier.h); this unit includes it and the
 * package faces it walks: the core header walk (the Impl's
 * layout, the word places) and the flow step law (the four
 * kinds). The emitter writes x86_64 machine code for ONE
 * composed Impl's step stream:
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
 */
#include "pymergetic/rxf/intrinsic/compiler/tier.h"

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/flow/__init__.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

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

int pymergetic_rxf_intrinsic_compiler_tier_emit(
    const uint8_t *band, size_t band_len, size_t impl_off,
    pymergetic_rxf_intrinsic_compiler_tier_bridge_t bridge,
    pymergetic_rxf_intrinsic_compiler_tier_cond_t cond,
    pymergetic_rxf_intrinsic_compiler_tier_emitted_t *out
) {
    if (band == 0 || out == 0) {
        return -1;
    }
    (void)band_len; /* the stream walk stays inside the Impl's own bounds */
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
    size_t steps_words = impl.payload_bytes / 8u;
    const uint64_t *stream = (const uint64_t *)pymergetic_rxf_intrinsic_core_ptr_add(
        band, impl_off + impl.payload_off
    );

    /* THE WALK: pre-scan the stream — every step start gets a
     * label; every branch/jump target must BE one; every CALL
     * target must be a slot or a Face id (0 refuses — neither
     * shape names it); the argc words name each step's stride */
    size_t pc = 0u;
    size_t nsteps = 0u;
    tier_step_t steps[PYMERGETIC_RXF_INTRINSIC_COMPILER_TIER_MAX_STEPS];
    size_t starts[PYMERGETIC_RXF_INTRINSIC_COMPILER_TIER_MAX_STEPS];
    while (pc < steps_words) {
        if (nsteps >= PYMERGETIC_RXF_INTRINSIC_COMPILER_TIER_MAX_STEPS) {
            return -1; /* the cap */
        }
        uint64_t kind = stream[pc];
        tier_step_t *st = &steps[nsteps];
        st->kind = kind;
        st->target = 0u;
        st->argc = 0u;
        st->cond = 0u;
        st->then_idx = 0u;
        st->else_idx = 0u;
        st->idx = 0u;
        starts[nsteps] = pc;
        if (kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL) {
            if (pc + 3u >= steps_words) {
                return -1; /* the stream ends inside the call */
            }
            st->target = stream[pc + 1u];
            st->argc = stream[pc + 2u];
            if (st->target == 0u) {
                return -1; /* neither a slot nor a Face id: the honest refusal */
            }
            if (st->argc > 6u || pc + 3u + st->argc >= steps_words) {
                return -1; /* the honest cap: the tour's calls */
            }
            pc += 4u + (size_t)st->argc;
        } else if (kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH) {
            if (pc + 4u > steps_words) {
                return -1;
            }
            st->cond = stream[pc + 1u];
            st->then_idx = stream[pc + 2u];
            st->else_idx = stream[pc + 3u];
            pc += 4u;
        } else if (kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_JUMP) {
            if (pc + 2u > steps_words) {
                return -1;
            }
            st->idx = stream[pc + 1u];
            pc += 2u;
        } else if (kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_RETURN) {
            pc += 1u;
        } else {
            return -1; /* an unknown kind: refused */
        }
        ++nsteps;
    }

    /* every branch/jump target is a step start (the pre-scan's
     * own law: a jump into a step's middle is malformed) */
    for (size_t i = 0u; i < nsteps; ++i) {
        if (steps[i].kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH) {
            if (steps[i].then_idx >= steps_words || steps[i].else_idx >= steps_words) {
                return -1;
            }
        } else if (steps[i].kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_JUMP) {
            if (steps[i].idx >= steps_words) {
                return -1;
            }
        }
    }
    if (nsteps == 0u) {
        return -1; /* an empty stream is not a body */
    }
    /* the bridges the body needs */
    int needs_bridge = 0;
    int needs_cond = 0;
    for (size_t i = 0u; i < nsteps; ++i) {
        if (steps[i].kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL) {
            needs_bridge = 1;
        } else if (steps[i].kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH) {
            needs_cond = 1;
        }
    }
    if (needs_bridge != 0 && bridge == 0) {
        return -1; /* a calling body needs its bridge */
    }
    if (needs_cond != 0 && cond == 0) {
        return -1; /* a branching body needs its cond helper */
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
    for (size_t i = 0u; i <= nsteps; ++i) {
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
    for (size_t i = 0u; i < nsteps; ++i) {
        label_at[i] = e.len;
        const tier_step_t *st = &steps[i];
        size_t pc_of = starts[i];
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
    label_at[nsteps] = e.len;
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
        for (size_t i = 0u; i < nsteps; ++i) {
            const tier_step_t *st = &steps[i];
            if (st->kind == PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH) {
                /* the jne -> the then step */
                {
                    size_t target_label = 0u;
                    int found = 0;
                    for (size_t k = 0u; k < nsteps; ++k) {
                        if (starts[k] == st->then_idx) {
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
                    for (size_t k = 0u; k < nsteps; ++k) {
                        if (starts[k] == st->else_idx) {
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
                for (size_t k = 0u; k < nsteps; ++k) {
                    if (starts[k] == st->idx) {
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
