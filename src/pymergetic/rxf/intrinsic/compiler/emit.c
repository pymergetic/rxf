/* pymergetic.rxf.intrinsic.compiler.emit — the unit.
 *
 * The header is the ABI (emit.h); this unit includes it and the
 * package face. The emitter of round 2 writes x86_64 machine
 * code for statements and expressions:
 *
 * The frame: rbp-based, the locals live at [rbp-8*(i+1)]. The
 * prologue pushes rbp, moves rsp and lays the locals' room;
 * the epilogue moves rsp back, pops rbp and rets.
 *
 * Expressions lower over the machine stack (round 1's law): a
 * leaf loads and pushes, an op pops both, computes, pushes. The
 * comparisons (cmp; setcc; movzx) answer 0/1.
 *
 * Statements walk the statement array:
 *   - DECL/ASSIGN: evaluate, pop into the local's slot
 *   - STORE: evaluate index and value, the base register, then
 *     mov byte [base+index], value_low
 *   - WHILE: a backward jump over the condition, a forward jump
 *     out — the emitter fixes the addresses in a second pass
 *     over its own buffer (the jumps are rel32, so no distance
 *     can overflow round 2's functions)
 *   - IF/ELSE: the same forward-jump law
 *   - RETURN: evaluate (when present), leave
 *
 * The byte loads (INDEX_PARAM/INDEX_LOCAL): movzx rax, byte
 * [base+index]. A pointer is a u64 — no absolute address sits in
 * the bytes (code.md — Binary), the base comes from a parameter
 * or a local at run time.
 */
#include "pymergetic/rxf/intrinsic/compiler/emit.h"

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include <stddef.h>
#include <stdint.h>

/* the SysV argument registers (the register numbers of the
 * r/m encoding: rdi=7, rsi=6, rdx=2, rcx=1, r8=8, r9=9) */
static const uint8_t ARG_REGS[6] = {7u, 6u, 2u, 1u, 8u, 9u};

typedef struct {
    uint8_t *code;
    size_t len;
    size_t cap;
    int err;
    pymergetic_rxf_intrinsic_compiler_bridge_t bridge; /* the call resolver */
} emitter_t;

static void put(emitter_t *e, uint8_t b) {
    if (e->len < e->cap) {
        e->code[e->len++] = b;
    } else {
        e->err = -1;
    }
}

/* ---- the frame ---- */

/* push rbp; mov rbp, rsp; sub rsp, imm8 */
static void emit_prologue(emitter_t *e, unsigned nlocals) {
    put(e, 0x55u);              /* push rbp */
    put(e, 0x48u);              /* mov rbp, rsp */
    put(e, 0x89u);
    put(e, 0xE5u);
    unsigned room = nlocals * 8u;
    if (room != 0u) {
        put(e, 0x48u);          /* sub rsp, imm8 */
        put(e, 0x83u);
        put(e, 0xECu);
        put(e, (uint8_t)room);
    }
}

/* mov rsp, rbp; pop rbp; ret */
static void emit_epilogue(emitter_t *e) {
    put(e, 0x48u);
    put(e, 0x89u);
    put(e, 0xECu);              /* mov rsp, rbp */
    put(e, 0x5Du);              /* pop rbp */
    put(e, 0xC3u);              /* ret */
}

/* the local slot i lives at [rbp-8*(i+1)] */
static void emit_local_addr_rax(emitter_t *e, unsigned slot) {
    /* lea rax, [rbp - disp8] — 48 8D 45 <disp> */
    put(e, 0x48u);
    put(e, 0x8Du);
    put(e, 0x45u);
    put(e, (uint8_t)(256u - 8u * (slot + 1u))); /* -8*(i+1) as the two's complement */
}

/* mov rax, [rax] — load the local's value */
static void emit_load_local_rax(emitter_t *e, unsigned slot) {
    emit_local_addr_rax(e, slot);
    put(e, 0x48u);
    put(e, 0x8Bu);
    put(e, 0x00u);              /* mov rax, [rax] */
}

/* ---- the register moves ---- */

static void emit_mov_rax_imm(emitter_t *e, uint64_t v) {
    put(e, 0x48u);
    put(e, 0xB8u);
    for (unsigned i = 0; i < 8u; ++i) {
        put(e, (uint8_t)(v >> (8u * i)));
    }
}

static void emit_push_rax(emitter_t *e) {
    put(e, 0x50u);
}

static void emit_pop_rax(emitter_t *e) {
    put(e, 0x58u);
}

static void emit_pop_rcx(emitter_t *e) {
    put(e, 0x59u);
}

/* ---- the arithmetic ---- */

static void emit_add(emitter_t *e) {
    put(e, 0x48u);              /* add rax, rcx */
    put(e, 0x01u);
    put(e, 0xC8u);
}

static void emit_sub(emitter_t *e) {
    put(e, 0x48u);              /* sub rax, rcx */
    put(e, 0x29u);
    put(e, 0xC8u);
}

static void emit_mul(emitter_t *e) {
    put(e, 0x48u);              /* imul rax, rcx */
    put(e, 0x0Fu);
    put(e, 0xAFu);
    put(e, 0xC1u);
}

/* div: mov rax->? the idiv law: rdx:rax / rcx — zero rdx first */
static void emit_div(emitter_t *e) {
    /* xor edx, edx (31 D2); mov rcx stays; idiv rcx (48 F7 F9) */
    put(e, 0x31u);
    put(e, 0xD2u);
    put(e, 0x48u);
    put(e, 0xF7u);
    put(e, 0xF9u);              /* idiv rcx: rax = quotient, rdx = remainder */
}

/* mod: div then take rdx (the remainder) */
static void emit_mod(emitter_t *e) {
    put(e, 0x31u);
    put(e, 0xD2u);
    put(e, 0x48u);
    put(e, 0xF7u);
    put(e, 0xF9u);
    put(e, 0x48u);             /* mov rax, rdx — the remainder */
    put(e, 0x89u);
    put(e, 0xD0u);
}

/* and/or over the 0/1 answers: both sides evaluated (round 3's
 * honest form), the bitwise op on the answers */
static void emit_and(emitter_t *e) {
    put(e, 0x48u);             /* and rax, rcx */
    put(e, 0x21u);
    put(e, 0xC8u);
}

static void emit_or(emitter_t *e) {
    put(e, 0x48u);             /* or rax, rcx */
    put(e, 0x09u);
    put(e, 0xC8u);
}

/* not: the honest logical not — 0 becomes 1, everything else 0
 * (test; setz; movzx — not xor, which only inverts 0/1 words) */
static void emit_not(emitter_t *e) {
    put(e, 0x48u);             /* test rax, rax */
    put(e, 0x85u);
    put(e, 0xC0u);
    put(e, 0x0Fu);             /* setz al */
    put(e, 0x94u);
    put(e, 0xC0u);
    put(e, 0x0Fu);             /* movzx eax, al */
    put(e, 0xB6u);
    put(e, 0xC0u);
}

/* neg: neg rax (48 F7 D8) */
static void emit_neg(emitter_t *e) {
    put(e, 0x48u);
    put(e, 0xF7u);
    put(e, 0xD8u);
}

/* the comparisons: cmp rax, rcx; setcc al; movzx eax, al
 * (movzx to the 32-bit register zeroes the upper half — no REX) */
static void emit_cmp(emitter_t *e, uint8_t cc) {
    put(e, 0x48u);              /* cmp rax, rcx */
    put(e, 0x39u);
    put(e, 0xC8u);
    put(e, 0x0Fu);             /* setcc al — modrm C0 (al) */
    put(e, cc);
    put(e, 0xC0u);
    put(e, 0x0Fu);             /* movzx eax, al */
    put(e, 0xB6u);
    put(e, 0xC0u);
}

/* the condition codes of the setcc family */
#define CC_LT 0x9Cu /* setl */
#define CC_GT 0x9Fu /* setg */
#define CC_LE 0x9Eu /* setle */
#define CC_GE 0x9Du /* setge */
#define CC_EQ 0x94u /* sete */
#define CC_NE 0x95u /* setne */

/* the byte load: movzx eax, byte [rcx + rdx*1] — the base in
 * rcx, the index in rdx. movzx to a 32-bit register zeroes the
 * upper half: rax ends 0-extended. No REX (the 32-bit form). */
static void emit_load_byte(emitter_t *e) {
    put(e, 0x0Fu);              /* movzx eax, byte [rcx + rdx*1] */
    put(e, 0xB6u);
    put(e, 0x04u);
    put(e, 0x11u);              /* mod=00 reg=000(rax) rm=100 sib: base=001(rcx) index=010(rdx) */
}

/* the byte store: mov [rcx + rdx*1], al — the value's low byte
 * in al (rax carries it), the base in rcx, the index in rdx.
 * No REX: al is the plain low byte of rax. */
static void emit_store_byte(emitter_t *e) {
    put(e, 0x88u);              /* mov r/m8, r8 */
    put(e, 0x04u);              /* mod=00 reg=000(al) rm=100 sib */
    put(e, 0x11u);              /* sib: base=001(rcx) index=010(rdx) */
}

/* mov reg, rcx-family helpers for the store path */
static void emit_mov_rcx_local(emitter_t *e, unsigned slot) {
    emit_local_addr_rax(e, slot);
    put(e, 0x48u);             /* mov rcx, [rax] */
    put(e, 0x8Bu);
    put(e, 0x08u);
}

/* ---- the jumps ----
 * jmp rel32 (E9) / jcc rel32 (0F 8x). The emitter writes 0
 * placeholders and records the fixups; a second pass patches. */

typedef struct {
    size_t at;        /* where the rel32 sits */
    size_t target;    /* where it jumps to (patched when known) */
    int has_target;
} fixup_t;

#define MAX_FIXUPS 64

typedef struct {
    fixup_t items[MAX_FIXUPS];
    unsigned n;
    int err;
} fixups_t;

static int add_fixup(fixups_t *f, size_t at) {
    if (f->n >= MAX_FIXUPS) {
        f->err = -1;
        return -1;
    }
    f->items[f->n].at = at;
    f->items[f->n].target = 0u;
    f->items[f->n].has_target = 0;
    ++f->n;
    return (int)(f->n - 1u);
}

static void set_fixup(fixups_t *f, unsigned idx, size_t target) {
    f->items[idx].target = target;
    f->items[idx].has_target = 1;
}

/* jmp rel32 */
static void emit_jmp(emitter_t *e, fixups_t *f) {
    put(e, 0xE9u);
    add_fixup(f, e->len);
    put(e, 0u);
    put(e, 0u);
    put(e, 0u);
    put(e, 0u);
}

/* jcc rel32 (0F 8x) — near jump on condition */
static void emit_jcc(emitter_t *e, fixups_t *f, uint8_t cc) {
    put(e, 0x0Fu);
    put(e, cc);
    add_fixup(f, e->len);
    put(e, 0u);
    put(e, 0u);
    put(e, 0u);
    put(e, 0u);
}

/* ---- the expression walk ----
 * A recursive post-order walk of the subtree rooted at `root`:
 * the children first (their answers on the machine stack), then
 * the node. The answer of the root ends pushed — eval_to_rax
 * pops it. Round 1's linear forward pass worked while one
 * expression was the whole tree; statements share the node
 * array, so the walk must follow the subtree only. */

static int emit_expr(emitter_t *e, const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                     unsigned root) {
    if (root == PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE || root >= fn->nnodes) {
        return -1;
    }
    const pymergetic_rxf_intrinsic_compiler_node_t *n = &fn->nodes[root];
    /* a CALL's left/right are NOT children (left is unused, right
     * is the argument count): its arguments come from the flat
     * call_args table and evaluate here, left to right, pushing
     * their answers. Every other node walks its children first. */
    if (n->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_CALL) {
        unsigned first = (unsigned)n->number;
        unsigned nargs = n->right;
        for (unsigned i = 0; i < nargs; ++i) {
            uint16_t arg_root = fn->call_args[first + i];
            if (emit_expr(e, fn, arg_root) != 0) {
                return -1;
            }
        }
    } else {
        if (n->left != PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE) {
            if (emit_expr(e, fn, n->left) != 0) {
                return -1;
            }
        }
        if (n->right != PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE) {
            if (emit_expr(e, fn, n->right) != 0) {
                return -1;
            }
        }
    }
    switch (n->kind) {
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NUMBER:
        emit_mov_rax_imm(e, n->number);
        emit_push_rax(e);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_PARAM:
        if (n->param < PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS) {
            /* the prologue spilled it: read the frame slot */
            emit_load_local_rax(e, fn->nlocals + n->param);
        } else {
            emit_load_local_rax(e, n->param - PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS);
        }
        emit_push_rax(e);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADD:
        emit_pop_rcx(e);
        emit_pop_rax(e);
        emit_add(e);
        emit_push_rax(e);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_SUB:
        emit_pop_rcx(e);
        emit_pop_rax(e);
        emit_sub(e);
        emit_push_rax(e);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MUL:
        emit_pop_rcx(e);
        emit_pop_rax(e);
        emit_mul(e);
        emit_push_rax(e);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_LT:
        emit_pop_rcx(e);
        emit_pop_rax(e);
        emit_cmp(e, CC_LT);
        emit_push_rax(e);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GT:
        emit_pop_rcx(e);
        emit_pop_rax(e);
        emit_cmp(e, CC_GT);
        emit_push_rax(e);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_LE:
        emit_pop_rcx(e);
        emit_pop_rax(e);
        emit_cmp(e, CC_LE);
        emit_push_rax(e);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GE:
        emit_pop_rcx(e);
        emit_pop_rax(e);
        emit_cmp(e, CC_GE);
        emit_push_rax(e);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_EQ:
        emit_pop_rcx(e);
        emit_pop_rax(e);
        emit_cmp(e, CC_EQ);
        emit_push_rax(e);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NE:
        emit_pop_rcx(e);
        emit_pop_rax(e);
        emit_cmp(e, CC_NE);
        emit_push_rax(e);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_INDEX_PARAM:
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_INDEX_LOCAL:
        /* the index child's answer sits on the stack: pop it
         * into rdx, load the base into rcx, movzx the byte. */
        emit_pop_rcx(e);
        put(e, 0x48u);
        put(e, 0x89u);
        put(e, 0xCAu);                          /* mov rdx, rcx: the index */
        if (n->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_INDEX_PARAM) {
            emit_mov_rcx_local(e, fn->nlocals + n->param);
        } else {
            emit_mov_rcx_local(e, n->param - PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS);
        }
        emit_load_byte(e);
        emit_push_rax(e);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_DIV:
        emit_pop_rcx(e);
        emit_pop_rax(e);
        emit_div(e);
        emit_push_rax(e);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MOD:
        emit_pop_rcx(e);
        emit_pop_rax(e);
        emit_mod(e);
        emit_push_rax(e);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_AND:
        emit_pop_rcx(e);
        emit_pop_rax(e);
        emit_and(e);
        emit_push_rax(e);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_OR:
        emit_pop_rcx(e);
        emit_pop_rax(e);
        emit_or(e);
        emit_push_rax(e);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NOT:
        /* the child's answer sits on the stack: pop, invert, push */
        emit_pop_rax(e);
        emit_not(e);
        emit_push_rax(e);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NEG:
        emit_pop_rax(e);
        emit_neg(e);
        emit_push_rax(e);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_CALL: {
        /* the call (code.md — the alias table): the binary
         * holds only the slot number. The argument subtrees
         * (the flat table built them, left to right) pushed
         * their answers; the last pushed is the last argument.
         * The CALL pops in reverse — the k-th argument lands in
         * the k-th SHIFTED SysV register (the bridge's law:
         * bridge(slot, a1..a5): rdi carries the slot, then
         * rsi, rdx, rcx, r8, r9 the arguments), saves the
         * caller's argument registers around the call (they
         * live in the frame slots anyway — round 2 spilled the
         * parameters), loads the slot into rdi, calls the
         * bridge and pushes the answer. The bridge resolves
         * the slot through the alias table; the binary holds
         * no address. */
        if (e->bridge == 0) {
            return -1; /* a call without a bridge: refused */
        }
        unsigned nargs = n->right;
        if (nargs > 5u) {
            return -1; /* the bridge carries five callee arguments */
        }
        /* pop the arguments in reverse: the last first */
        for (unsigned k = nargs; k-- > 0u;) {
            switch (k) {
            case 0u: put(e, 0x5Eu); break;  /* pop rsi — arg 0 */
            case 1u: put(e, 0x5Au); break;  /* pop rdx — arg 1 */
            case 2u: put(e, 0x59u); break;  /* pop rcx — arg 2 */
            case 3u: put(e, 0x41u); put(e, 0x58u); break; /* pop r8 — arg 3 */
            case 4u: put(e, 0x41u); put(e, 0x59u); break; /* pop r9 — arg 4 */
            default: return -1;
            }
        }
        /* the slot number into rdi: the bridge's first word */
        emit_mov_rax_imm(e, n->param);
        put(e, 0x48u);
        put(e, 0x89u);
        put(e, 0xC7u);                          /* mov rdi, rax */
        /* the bridge address: the emitter plants it — the host
         * proof's law is the SLOT is in the bytes, the TARGET
         * is not: the bridge address is the one external word
         * the seat patches (the firmware resolves through the
         * band). mov r10, imm64; call r10 */
        put(e, 0x49u);
        put(e, 0xBAu);
        {
            uint64_t addr = (uint64_t)(uintptr_t)e->bridge;
            for (unsigned i = 0; i < 8u; ++i) {
                put(e, (uint8_t)(addr >> (8u * i)));
            }
        }
        put(e, 0x41u);
        put(e, 0xFFu);
        put(e, 0xD2u);                          /* call r10 */
        /* the answer: rax, pushed */
        emit_push_rax(e);
        return 0;
    }
    default:
        return -1;
    }
}

/* evaluate an expression and leave its value in rax (pops the answer) */
static int eval_to_rax(emitter_t *e, const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                       unsigned root) {
    if (root == PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE) {
        emit_mov_rax_imm(e, 0u); /* an empty expression is 0 */
        return 0;
    }
    if (emit_expr(e, fn, root) != 0) {
        return -1;
    }
    emit_pop_rax(e);
    return 0;
}

static int emit_stmt(emitter_t *e, const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                      fixups_t *f, unsigned s);

static int emit_stmts(emitter_t *e, const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                       fixups_t *f, unsigned start, unsigned end) {
    unsigned i = start;
    while (i < end) {
        const pymergetic_rxf_intrinsic_compiler_stmt_t *st = &fn->stmts[i];
        if (emit_stmt(e, fn, f, i) != 0) {
            return -1;
        }
        /* a compound statement owns its body (and else) ranges:
         * the linear walk skips what it already emitted */
        if (st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_WHILE
            || st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF) {
            unsigned next = i + 1u;
            if (st->body_end > next) {
                next = st->body_end;
            }
            if (st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF
                && st->else_end > next) {
                next = st->else_end;
            }
            i = next;
        } else {
            ++i;
        }
    }
    return 0;
}

static int emit_stmt(emitter_t *e, const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                      fixups_t *f, unsigned s) {
    const pymergetic_rxf_intrinsic_compiler_stmt_t *st = &fn->stmts[s];
    switch (st->kind) {
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_DECL:
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_ASSIGN: {
        /* local = expr: evaluate into rax, store through the slot */
        if (eval_to_rax(e, fn, st->expr) != 0) {
            return -1;
        }
        /* mov [rbp - disp], rax — the slot address is static:
         * 48 89 45 <disp8> stores rax at [rbp+disp8] */
        put(e, 0x48u);
        put(e, 0x89u);
        put(e, 0x45u);
        put(e, (uint8_t)(256u - 8u * (st->local - PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS + 1u)));
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_STORE: {
        /* base[index] = value: the value into rax (stays), the
         * index into rdx, the base into rcx, then mov [rcx+rdx],
         * al. The order matters: rax (the value) must survive —
         * the index/base loads may not touch it. */
        if (eval_to_rax(e, fn, st->expr2) != 0) {  /* the value */
            return -1;
        }
        /* stash the value in r10 (a caller-saved the loads do
         * not touch): mov r10, rax — 49 89 C2 */
        put(e, 0x49u);
        put(e, 0x89u);
        put(e, 0xC2u);
        if (eval_to_rax(e, fn, st->expr) != 0) {    /* the index */
            return -1;
        }
        put(e, 0x48u);
        put(e, 0x89u);
        put(e, 0xC2u);                              /* mov rdx, rax: the index */
        if (st->base_is_param) {
            emit_mov_rcx_local(e, fn->nlocals + st->base_local);
        } else {
            emit_mov_rcx_local(e, st->base_local - PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS);
        }
        /* the value back: mov rax, r10 — 4C 89 D0 */
        put(e, 0x4Cu);
        put(e, 0x89u);
        put(e, 0xD0u);
        emit_store_byte(e);
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_WHILE: {
        /* top: evaluate the condition into rax; jcc-inv out;
         * the body; jmp top */
        size_t top = e->len;
        if (eval_to_rax(e, fn, st->expr) != 0) {
            return -1;
        }
        /* test rax, rax */
        put(e, 0x48u);
        put(e, 0x85u);
        put(e, 0xC0u);
        /* je out (the condition is 0) — the inverse jump on
         * equality with 0; note: the comparison nodes answer
         * 0/1, so jez covers every condition. */
        emit_jcc(e, f, 0x84u); /* je */
        unsigned out_fix = f->n - 1u;
        if (emit_stmts(e, fn, f, st->body_start, st->body_end) != 0) {
            return -1;
        }
        emit_jmp(e, f);
        set_fixup(f, f->n - 1u, top);
        set_fixup(f, out_fix, e->len);
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF: {
        if (eval_to_rax(e, fn, st->expr) != 0) {
            return -1;
        }
        put(e, 0x48u);              /* test rax, rax */
        put(e, 0x85u);
        put(e, 0xC0u);
        emit_jcc(e, f, 0x84u);      /* je -> else/after */
        unsigned skip = f->n - 1u;
        if (emit_stmts(e, fn, f, st->body_start, st->body_end) != 0) {
            return -1;
        }
        if (st->else_start != st->else_end) {
            emit_jmp(e, f);         /* then jumps over the else */
            unsigned after = f->n - 1u;
            set_fixup(f, skip, e->len);
            if (emit_stmts(e, fn, f, st->else_start, st->else_end) != 0) {
                return -1;
            }
            set_fixup(f, after, e->len);
        } else {
            set_fixup(f, skip, e->len);
        }
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_RETURN: {
        if (eval_to_rax(e, fn, st->expr) != 0) {
            return -1;
        }
        emit_epilogue(e);
        return 0;
    }
    default:
        return -1;
    }
}

/* ------------------------------------------------------------------ */
/* the wasm32 emitter (round 5)                                        */
/* ------------------------------------------------------------------ */

/* a wasm module is the payload: the PIC law by construction. The
 * envelope: one function (i64 params -> i64), one export "f", the
 * code with the locals group. The value stack carries the
 * expressions (wasm's own law: the machine stack IS the value
 * stack); the statements walk in order. */

typedef struct {
    uint8_t *code;
    size_t len;
    size_t cap;
    int err;
} wasm_t;

static void wput(wasm_t *e, uint8_t b) {
    if (e->len < e->cap) {
        e->code[e->len++] = b;
    } else {
        e->err = -1;
    }
}

/* a LEB128 unsigned */
static void wleb(wasm_t *e, uint64_t v) {
    for (;;) {
        uint8_t b = (uint8_t)(v & 0x7Fu);
        v >>= 7;
        if (v != 0u) {
            b |= 0x80u;
        }
        wput(e, b);
        if (v == 0u) {
            return;
        }
    }
}

/* a section: id, size (patched after), content */
static size_t wsection_open(wasm_t *e, uint8_t id) {
    wput(e, id);
    /* the size: assume < 256 this round (round 5's functions are
     * small) — one byte placeholder */
    wput(e, 0u);
    return e->len - 1u; /* where the size byte sits */
}

static void wsection_close(wasm_t *e, size_t size_at) {
    e->code[size_at] = (uint8_t)(e->len - size_at - 1u);
}

/* the i64 constants */
static void wi64_const(wasm_t *e, uint64_t v) {
    wput(e, 0x42u); /* i64.const */
    /* signed LEB128 */
    for (;;) {
        uint8_t b = (uint8_t)(v & 0x7Fu);
        v >>= 7;
        int done = ((v == 0u && (b & 0x40u) == 0u) || (v == 0x7FFFFFFFFFFFFFFFull && (b & 0x40u) != 0u));
        if (!done) {
            b |= 0x80u;
        }
        wput(e, b);
        if (done) {
            return;
        }
    }
}

/* the wasm local index of a slot: the parser numbers params 0..5
 * and user locals from MAX_PARAMS (6) — the x86 frame law. Wasm
 * numbers locals 0..nparams-1 (the params) then the user locals:
 * the translate is slot - MAX_PARAMS + nparams. */
static unsigned wlocal(const pymergetic_rxf_intrinsic_compiler_function_t *fn, unsigned slot) {
    if (slot < PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS) {
        return slot; /* a param: the local index is its own */
    }
    return fn->nparams + (slot - PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS);
}

static int emit_wasm_expr(wasm_t *e, const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                          unsigned root);
static int emit_wasm_stmt(wasm_t *e, const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                          unsigned s);

/* one expression node */
static int emit_wasm_node(wasm_t *e, const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                          const pymergetic_rxf_intrinsic_compiler_node_t *n) {
    switch (n->kind) {
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NUMBER:
        wi64_const(e, n->number);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_PARAM:
        wput(e, 0x20u); /* local.get */
        wleb(e, wlocal(fn, n->param));
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADD:
        wput(e, 0x7Cu); /* i64.add */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_SUB:
        wput(e, 0x7Du); /* i64.sub */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MUL:
        wput(e, 0x7Eu); /* i64.mul */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_DIV:
        wput(e, 0x7Fu); /* i64.div_s */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MOD:
        wput(e, 0x81u); /* i64.rem_s */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_LT:
        wput(e, 0x53u); /* i64.lt_s — the answer is i32; the consumer widens */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GT:
        wput(e, 0x55u); /* i64.gt_s */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_LE:
        wput(e, 0x57u); /* i64.le_s */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GE:
        wput(e, 0x59u); /* i64.ge_s */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_EQ:
        wput(e, 0x51u); /* i64.eq */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NE:
        wput(e, 0x52u); /* i64.ne */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_AND:
        wput(e, 0x51u); /* i64.eq of eq? no — round 5: both sides are
                          0/1 comparisons: i64.and = 0x71 */
        wput(e, 0x71u);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_OR:
        wput(e, 0x72u); /* i64.or */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NOT:
        wi64_const(e, 0u);
        wput(e, 0x51u); /* eq 0: the honest not (0 -> 1, else 0); i32 */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NEG:
        wput(e, 0x7Du); /* 0 - x (the 0 rides under the operand) */
        return 0;
    default:
        return -1;
    }
}

/* an expression: the subtree in post-order (children first, the
 * node last — the wasm value stack law) */
static int emit_wasm_expr(wasm_t *e, const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                          unsigned root) {
    if (root >= fn->nnodes) {
        return -1;
    }
    const pymergetic_rxf_intrinsic_compiler_node_t *n = &fn->nodes[root];
    if (n->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_CALL) {
        /* the call: wasm cannot call an outside bridge — the
         * slots stay (the alias table names the target), but
         * the wasm runtime resolves through its own instance
         * imports. Round 5: a calling unit on wasm32 is refused
         * (the import of the alias table is a later round). */
        return -1;
    }
    /* the NEG: the operand order is 0 - x — the 0 rides the stack
     * BEFORE the child (the child is already under us otherwise) */
    if (n->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NEG) {
        wi64_const(e, 0u);
    }
    if (n->left != PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE) {
        if (emit_wasm_expr(e, fn, n->left) != 0) {
            return -1;
        }
    }
    if (n->right != PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE) {
        if (emit_wasm_expr(e, fn, n->right) != 0) {
            return -1;
        }
    }
    return emit_wasm_node(e, fn, n);
}

/* a statement */
/* the wasm statement walker: skips the ranges a compound owns
 * (the x86 law — the body statements sit in the same array) */
static int emit_wasm_stmts_range(wasm_t *e,
                                 const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                                 unsigned start, unsigned end);

/* widen: a comparison/NOT answers i32; a value consumer (assign,
 * return) needs the i64 word — extend when the root says so */
static void wwiden(wasm_t *e, const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                   unsigned root) {
    if (root >= fn->nnodes) {
        return;
    }
    switch (fn->nodes[root].kind) {
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_LT:
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GT:
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_LE:
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GE:
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_EQ:
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NE:
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NOT:
        wput(e, 0xADu); /* i64.extend_i32_u */
        return;
    default:
        return;
    }
}

static int emit_wasm_stmt(wasm_t *e, const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                          unsigned s) {
    const pymergetic_rxf_intrinsic_compiler_stmt_t *st = &fn->stmts[s];
    switch (st->kind) {
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_DECL:
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_ASSIGN:
        /* local x = expr: the expr, then local.set */
        if (st->expr != PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE) {
            if (emit_wasm_expr(e, fn, st->expr) != 0) {
                return -1;
            }
            wwiden(e, fn, st->expr);
        } else {
            wi64_const(e, 0u);
        }
        wput(e, 0x21u); /* local.set */
        wleb(e, wlocal(fn, st->local));
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_RETURN:
        if (st->expr != PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE) {
            if (emit_wasm_expr(e, fn, st->expr) != 0) {
                return -1;
            }
            wwiden(e, fn, st->expr);
        } else {
            wi64_const(e, 0u);
        }
        wput(e, 0x0Bu); /* end the function body */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_WHILE: {
        /* block (the exit target) { loop { !cond -> br 2 (out);
         * body; br 0 (continue) } } — the wasm loop law. The
         * parser's condition says TRUE = continue: the exit is
         * the INVERTED comparison (the x86 path inverts with je;
         * wasm inverts by comparing the other way). */
        wput(e, 0x02u); wput(e, 0x40u); /* block void */
        wput(e, 0x03u); wput(e, 0x40u); /* loop void */
        /* the inverted condition: evaluate both sides then the
         * flipped comparison */
        if (st->expr >= fn->nnodes) {
            return -1;
        }
        const pymergetic_rxf_intrinsic_compiler_node_t *cond = &fn->nodes[st->expr];
        if (cond->left != PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE) {
            if (emit_wasm_expr(e, fn, cond->left) != 0) {
                return -1;
            }
        }
        if (cond->right != PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE) {
            if (emit_wasm_expr(e, fn, cond->right) != 0) {
                return -1;
            }
        }
        /* the flipped comparison: lt<->ge, gt<->le, eq<->ne */
        switch (cond->kind) {
        case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_LT:
            wput(e, 0x59u); break; /* i >= n exits */
        case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GT:
            wput(e, 0x57u); break; /* i <= n */
        case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_LE:
            wput(e, 0x55u); break; /* i > n */
        case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GE:
            wput(e, 0x53u); break; /* i < n */
        case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_EQ:
            wput(e, 0x52u); break; /* i != n */
        case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NE:
            wput(e, 0x51u); break; /* i == n */
        default:
            /* a non-comparison condition: emit it and test eq 0 */
            if (emit_wasm_expr(e, fn, st->expr) != 0) {
                return -1;
            }
            wi64_const(e, 0u);
            wput(e, 0x51u); /* eq 0: true -> false -> exit */
            break;
        }
        wput(e, 0x04u); wput(e, 0x40u); /* if void */
        wput(e, 0x0Cu); wleb(e, 2u);      /* br 2 (out) */
        wput(e, 0x0Bu);                   /* end if */
        if (emit_wasm_stmts_range(e, fn, st->body_start, st->body_end) != 0) {
            return -1;
        }
        wput(e, 0x0Cu); wleb(e, 0u);      /* br 0 (continue) */
        wput(e, 0x0Bu);                   /* end loop */
        wput(e, 0x0Bu);                   /* end block */
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF: {
        if (emit_wasm_expr(e, fn, st->expr) != 0) {
            return -1;
        }
        wput(e, 0x04u); wput(e, 0x40u); /* if void */
        if (emit_wasm_stmts_range(e, fn, st->body_start, st->body_end) != 0) {
            return -1;
        }
        if (st->else_start != st->else_end) {
            wput(e, 0x05u); /* else */
            if (emit_wasm_stmts_range(e, fn, st->else_start, st->else_end) != 0) {
                return -1;
            }
        }
        wput(e, 0x0Bu); /* end if */
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_STORE:
        return -1; /* linear memory loads/stores: the next round */
    default:
        return -1;
    }
}

static int emit_wasm_stmts_range(wasm_t *e,
                                 const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                                 unsigned start, unsigned end) {
    unsigned i = start;
    while (i < end) {
        if (emit_wasm_stmt(e, fn, i) != 0) {
            return -1;
        }
        const pymergetic_rxf_intrinsic_compiler_stmt_t *st = &fn->stmts[i];
        if (st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_WHILE
            || st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF) {
            unsigned next = i + 1u;
            if (st->body_end > next) {
                next = st->body_end;
            }
            if (st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF
                && st->else_end > next) {
                next = st->else_end;
            }
            i = next;
        } else {
            ++i;
        }
    }
    return 0;
}

static int pymergetic_rxf_intrinsic_compiler_emit_wasm(
    const pymergetic_rxf_intrinsic_compiler_function_t *fn,
    pymergetic_rxf_intrinsic_compiler_bridge_t bridge,
    pymergetic_rxf_intrinsic_compiler_emitted_t *out
) {
    (void)bridge;
    wasm_t e;
    e.code = out->code;
    e.len = 0u;
    e.cap = sizeof(out->code);
    e.err = 0;

    /* the module magic */
    wput(&e, 0x00u); wput(&e, 0x61u); wput(&e, 0x73u); wput(&e, 0x6Du);
    wput(&e, 0x01u); wput(&e, 0x00u); wput(&e, 0x00u); wput(&e, 0x00u);

    /* the type section: one type (i64 x nparams -> i64) */
    {
        size_t at = wsection_open(&e, 0x01u);
        wleb(&e, 1u);       /* one type */
        wput(&e, 0x60u);     /* func */
        wleb(&e, fn->nparams);
        for (unsigned i = 0; i < fn->nparams; ++i) {
            wput(&e, 0x7Eu); /* i64 */
        }
        wleb(&e, 1u);       /* one result */
        wput(&e, 0x7Eu);     /* i64 */
        wsection_close(&e, at);
    }
    /* the function section */
    {
        size_t at = wsection_open(&e, 0x03u);
        wleb(&e, 1u);   /* one function */
        wleb(&e, 0u);  /* type 0 */
        wsection_close(&e, at);
    }
    /* the export section: "f" */
    {
        size_t at = wsection_open(&e, 0x07u);
        wleb(&e, 1u);                     /* one export */
        wput(&e, 0x01u);                   /* the name length */
        wput(&e, (uint8_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_WASM_NAME);
        wput(&e, 0x00u);                   /* kind: function */
        wleb(&e, 0u);                      /* index 0 */
        wsection_close(&e, at);
    }
    /* the code section */
    {
        size_t at = wsection_open(&e, 0x0Au);
        wleb(&e, 1u);   /* one body */
        /* the body: locals group (the user locals after the
         * params), the statements, the implicit return 0 */
        /* measure the body first? round 5 keeps it simple: the
         * body size placeholder (one byte — small functions) */
        size_t body_at = e.len;
        wput(&e, 0u);
        /* the locals: one group of nlocals i64 when any */
        if (fn->nlocals != 0u) {
            wleb(&e, 1u);
            wleb(&e, fn->nlocals);
            wput(&e, 0x7Eu);
        } else {
            wleb(&e, 0u);
        }
        /* the statements; a RETURN ends the body (its 0x0b
         * closes the function) — the implicit return only when
         * the body never returned. A compound statement owns its
         * body (and else) ranges: the linear walk skips what the
         * compound already emitted (the x86 law). */
        int returned = 0;
        unsigned i = 0u;
        while (i < fn->nstmts) {
            if (emit_wasm_stmt(&e, fn, i) != 0) {
                return -1;
            }
            if (fn->stmts[i].kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_RETURN) {
                returned = 1;
            }
            const pymergetic_rxf_intrinsic_compiler_stmt_t *st = &fn->stmts[i];
            if (st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_WHILE
                || st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF) {
                unsigned next = i + 1u;
                if (st->body_end > next) {
                    next = st->body_end;
                }
                if (st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF
                    && st->else_end > next) {
                    next = st->else_end;
                }
                i = next;
            } else {
                ++i;
            }
        }
        if (!returned) {
            /* the implicit return: the stack must hold the answer */
            wi64_const(&e, 0u);
            wput(&e, 0x0Bu); /* end */
        }
        /* patch the body size */
        e.code[body_at] = (uint8_t)(e.len - body_at - 1u);
        wsection_close(&e, at);
    }
    if (e.err != 0) {
        return -1;
    }
    out->code_len = e.len;
    out->entry = 0u;       /* the export IS the entry */
    out->nslots = 0u;      /* round 5: no calls on wasm32 */
    return 0;
}

int pymergetic_rxf_intrinsic_compiler_emit(
    uint64_t arch_id, const pymergetic_rxf_intrinsic_compiler_function_t *fn,
    pymergetic_rxf_intrinsic_compiler_bridge_t bridge,
    pymergetic_rxf_intrinsic_compiler_emitted_t *out
) {
    if (arch_id == PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_WASM32) {
        return pymergetic_rxf_intrinsic_compiler_emit_wasm(fn, bridge, out);
    }
    if (arch_id != PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_X86_64) {
        return -1; /* round 5 knows x86_64 and wasm32; aarch64 is to come */
    }
    emitter_t e;
    e.code = out->code;
    e.len = 0u;
    e.cap = sizeof(out->code);
    e.err = 0;
    e.bridge = bridge;
    fixups_t f;
    f.n = 0u;
    f.err = 0;

    out->entry = 0u; /* the entry is the payload start (round 2) */

    /* the prologue: the frame with room for the locals AND the
     * parameter spills. The parameters live in the SysV
     * registers; the body may use those registers as scratch
     * (the byte loads/stores take rcx/rdx), so the prologue
     * spills every parameter into its own frame slot first —
     * the body reads parameters only through the slots. The
     * spill slots sit BEHIND the user locals:
     * [rbp-8*(i+1)] for user local i, then the params below. */
    emit_prologue(&e, fn->nlocals + fn->nparams);
    for (unsigned i = 0; i < fn->nparams && i < 6u; ++i) {
        /* mov [rbp - disp], reg — the slot i at -8*(nlocals+i+1) */
        unsigned slot = fn->nlocals + i;
        put(&e, 0x48u);
        put(&e, 0x89u);
        put(&e, 0x45u);
        put(&e, (uint8_t)(256u - 8u * (slot + 1u)));
        /* fix: the reg operand rides the modrm: 48 89 <45|modrm>
         * reg<<3 — rebuild per register */
        e.code[e.len - 2u] = (uint8_t)(0x45u | (ARG_REGS[i] << 3u));
    }

    /* the body */
    if (emit_stmts(&e, fn, &f, 0u, fn->nstmts) != 0) {
        return -1;
    }

    /* the implicit return: rax stays whatever the body left —
     * round 2 functions end with their own return; an implicit
     * 0 keeps the ABI honest */
    emit_mov_rax_imm(&e, 0u);
    emit_epilogue(&e);
    if (e.err != 0 || f.err != 0) {
        return -1;
    }

    /* the second pass: patch every rel32 */
    for (unsigned i = 0; i < f.n; ++i) {
        if (!f.items[i].has_target) {
            return -1; /* a jump that never landed */
        }
        size_t at = f.items[i].at;
        int64_t rel = (int64_t)f.items[i].target - (int64_t)(at + 4u);
        out->code[at + 0u] = (uint8_t)((uint64_t)rel & 0xFFu);
        out->code[at + 1u] = (uint8_t)(((uint64_t)rel >> 8u) & 0xFFu);
        out->code[at + 2u] = (uint8_t)(((uint64_t)rel >> 16u) & 0xFFu);
        out->code[at + 3u] = (uint8_t)(((uint64_t)rel >> 24u) & 0xFFu);
    }
    out->code_len = e.len;
    out->nslots = fn->ncalls; /* the alias table the caller writes */
    return 0;
}
