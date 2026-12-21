/* pymergetic.rxf.intrinsic.compiler.emit — the unit.
 *
 * The header is the ABI (emit.h); this unit includes it and the
 * package face. The emitter writes x86_64 machine code (round
 * 1): the expression tree lowers to a post-order walk over the
 * machine stack —
 *
 *   a leaf:  load its value/parameter into rax, push rax
 *   an op:   pop rcx (the right), pop rax (the left), the op,
 *            push rax (the answer)
 *   the end: pop rax, ret
 *
 * The parser appends the nodes in post-order (children before
 * their parent), so the emitter is one forward pass. The SysV
 * convention carries the arguments (rdi, rsi, rdx, rcx, r8, r9)
 * and answers in rax. Every value rides the machine stack, so
 * every tree the parser builds evaluates correctly — the code
 * is PIC: no absolute address, it runs wherever it sits.
 */
#include "pymergetic/rxf/intrinsic/compiler/emit.h"

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"

/* the SysV argument registers, in order (the register numbers of
 * the r/m encoding: rdi=7, rsi=6, rdx=2, rcx=1, r8=8, r9=9) */
static const uint8_t ARG_REGS[6] = {7u, 6u, 2u, 1u, 8u, 9u};

typedef struct {
    uint8_t *code;
    size_t len;
    size_t cap;
    int err;
} emitter_t;

static void put(emitter_t *e, uint8_t b) {
    if (e->len < e->cap) {
        e->code[e->len++] = b;
    } else {
        e->err = -1;
    }
}

/* mov rax, <reg> — REX.W + 89 /r (mod=11, reg=<reg>, rm=rax) */
static void emit_mov_rax_reg(emitter_t *e, uint8_t reg) {
    put(e, 0x48u);
    put(e, 0x89u);
    put(e, (uint8_t)(0xC0u | (reg << 3u)));
}

/* mov rax, imm64 — 48 B8 <imm64 LE> */
static void emit_mov_rax_imm(emitter_t *e, uint64_t v) {
    put(e, 0x48u);
    put(e, 0xB8u);
    for (unsigned i = 0; i < 8u; ++i) {
        put(e, (uint8_t)(v >> (8u * i)));
    }
}

/* push rax (50) / pop rax (58) / pop rcx (59) */
static void emit_push_rax(emitter_t *e) {
    put(e, 0x50u);
}

static void emit_pop_rax(emitter_t *e) {
    put(e, 0x58u);
}

static void emit_pop_rcx(emitter_t *e) {
    put(e, 0x59u);
}

/* add rax, rcx — 48 01 C8 */
static void emit_add(emitter_t *e) {
    put(e, 0x48u);
    put(e, 0x01u);
    put(e, 0xC8u);
}

/* sub rax, rcx — 48 29 C8 */
static void emit_sub(emitter_t *e) {
    put(e, 0x48u);
    put(e, 0x29u);
    put(e, 0xC8u);
}

/* imul rax, rcx — 48 0F AF C1 */
static void emit_mul(emitter_t *e) {
    put(e, 0x48u);
    put(e, 0x0Fu);
    put(e, 0xAFu);
    put(e, 0xC1u);
}

int pymergetic_rxf_intrinsic_compiler_emit(
    uint64_t arch_id, const pymergetic_rxf_intrinsic_compiler_function_t *fn,
    pymergetic_rxf_intrinsic_compiler_emitted_t *out
) {
    if (arch_id != PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_X86_64) {
        return -1; /* round 1 knows x86_64; aarch64 and wasm32 are to come */
    }
    emitter_t e;
    e.code = out->code;
    e.len = 0u;
    e.cap = sizeof(out->code);
    e.err = 0;

    out->entry = 0u; /* the entry is the payload start (round 1) */

    /* one forward pass over the post-order nodes */
    for (unsigned i = 0; i < fn->nnodes; ++i) {
        const pymergetic_rxf_intrinsic_compiler_node_t *n = &fn->nodes[i];
        switch (n->kind) {
        case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NUMBER:
            emit_mov_rax_imm(&e, n->number);
            emit_push_rax(&e);
            break;
        case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_PARAM:
            if (n->param >= fn->nparams || n->param >= 6u) {
                return -1; /* no register carries it: refused */
            }
            emit_mov_rax_reg(&e, ARG_REGS[n->param]);
            emit_push_rax(&e);
            break;
        case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADD:
            emit_pop_rcx(&e);
            emit_pop_rax(&e);
            emit_add(&e);
            emit_push_rax(&e);
            break;
        case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_SUB:
            emit_pop_rcx(&e);
            emit_pop_rax(&e);
            emit_sub(&e);
            emit_push_rax(&e);
            break;
        case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MUL:
            emit_pop_rcx(&e);
            emit_pop_rax(&e);
            emit_mul(&e);
            emit_push_rax(&e);
            break;
        default:
            return -1;
        }
        if (e.err != 0) {
            return -1; /* the code does not fit */
        }
    }
    /* the answer: pop rax, ret */
    emit_pop_rax(&e);
    put(&e, 0xC3u);
    if (e.err != 0) {
        return -1;
    }
    out->code_len = e.len;
    return 0;
}
