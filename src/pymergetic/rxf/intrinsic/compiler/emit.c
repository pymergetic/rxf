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
 *   - EXPR (round 10): evaluate, drop the answer (a bare call
 *     statement — the door helpers' status ints)
 *
 * The byte loads (INDEX_PARAM/INDEX_LOCAL): movzx rax, byte
 * [base+index]. A pointer is a u64 — no absolute address sits in
 * the bytes (code.md — Binary), the base comes from a parameter
 * or a local at run time.
 *
 * Round 10 (the struct round): the MEMBER node REFUSES (the
 * default case). The tree keeps slot.field symbolic (the
 * member-name table on the function) because the unit text
 * cannot say where a field sits — that is header knowledge the
 * compiler never reads (code.md) — and the Binary law forbids
 * baking a guess: no offset registered, no bytes. A unit that
 * reads a member parses but does not compile until the
 * layout-aware round registers the offsets.
 *
 * The byte loads (INDEX_PARAM/INDEX_LOCAL): movzx rax, byte
 * [base+index]. A pointer is a u64 — no absolute address sits in
 * the bytes (code.md — Binary), the base comes from a parameter
 * or a local at run time.
 */
#include "pymergetic/rxf/intrinsic/compiler/emit.h"

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include "pymergetic/rxf/intrinsic/core/__init__.h"
#include "pymergetic/rxf/intrinsic/core/bytes_get.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* the SysV argument registers (the register numbers of the
 * r/m encoding: rdi=7, rsi=6, rdx=2, rcx=1, r8=8, r9=9) */
static const uint8_t ARG_REGS[6] = {7u, 6u, 2u, 1u, 8u, 9u};

/* ------------------------------------------------------------------ */
/* ROUND S6 — THE NAME RESOLUTION (the emit reads the name)            */
/* ------------------------------------------------------------------ */

/* THE ONE NAME->BRANCH MAPPING (emit.h's law): the spellings
 * the arch objects carry as identity.name. The dispatch reads
 * only the target this door answers — never a mint number. */
int pymergetic_rxf_intrinsic_compiler_emit_target_of_name(const uint8_t *name, size_t name_len) {
    static const struct {
        const char *spelling;
        size_t len;
        uint64_t target;
    } known[3] = {
        {"x86_64", 6u, PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64},
        {"aarch64", 7u, PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_AARCH64},
        {"wasm32", 6u, PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_WASM32},
    };
    if (name == 0) {
        return (int)PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_NONE;
    }
    for (unsigned i = 0u; i < 3u; ++i) {
        if (name_len != known[i].len) {
            continue;
        }
        size_t j = 0u;
        while (j < name_len && (uint8_t)known[i].spelling[j] == name[j]) {
            ++j;
        }
        if (j == name_len) {
            return (int)known[i].target;
        }
    }
    return (int)PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_NONE;
}

/* the arch object's identity.name, read the way find.c reads a
 * name: the layout walk places it, bytes_get copies it. Answers
 * 0 on success; -1 when the object carries no name (the S5 law:
 * the Face names the type, the object's name is the arch — an
 * arch object without one refuses). */
static int arch_name_of(const uint8_t *band, size_t arch_off, uint8_t *dst, size_t dst_cap,
                        size_t *out_len) {
    pymergetic_rxf_intrinsic_core_layout_t lay;
    if (pymergetic_rxf_intrinsic_core_layout_read(
            pymergetic_rxf_intrinsic_core_ptr_add(band, arch_off), &lay) != 0) {
        return -1;
    }
    if (lay.name_len == 0u || lay.name_bytes == 0u) {
        return -1; /* the arch object has no name */
    }
    if (lay.name_bytes > dst_cap) {
        return -1; /* an honest cap: arch spellings are short */
    }
    int64_t got = pymergetic_rxf_intrinsic_core_bytes_get(
        pymergetic_rxf_intrinsic_core_ptr_add(band, arch_off),
        pymergetic_rxf_intrinsic_core_bytes_name, dst, dst_cap);
    if (got < 0 || (size_t)got != lay.name_bytes) {
        return -1;
    }
    *out_len = (size_t)got;
    return 0;
}

/* ROUND S6 — THE ARCH-ID RESOLUTION: the id is a seed-build
 * detail (code.md — Compiler: the id resolves to the arch
 * object, the object's NAME decides the Binary). The door walks
 * the band FLAT (the identity.me scan — the same walk
 * bootstrap/setup.c spells): a band the doctor shifted ids in
 * carries no index pairs the resolver may trust, and a fresh
 * band mid-build has none — the object's own word is the
 * truth. Answers 0 on success; -1 when no object carries the
 * id, the object has no name, or the name is not one the emit
 * knows (out_name/out_name_len answer the refused word so the
 * caller's refusal can name it: "the arch is not known:
 * <name>"). */
int pymergetic_rxf_intrinsic_compiler_emit_target_of_arch(const uint8_t *band, size_t band_len,
                                                          uint64_t arch_id, uint8_t *out_name,
                                                          size_t out_name_cap,
                                                          size_t *out_name_len) {
    size_t at = 0u;
    while (at < band_len) {
        pymergetic_rxf_intrinsic_core_layout_t lay;
        if (pymergetic_rxf_intrinsic_core_layout_read(
                pymergetic_rxf_intrinsic_core_ptr_add(band, at), &lay) != 0) {
            return -1; /* a malformed object refuses the walk */
        }
        if (lay.total_len == 0u || at + lay.total_len > band_len) {
            return -1;
        }
        uint8_t c2 = pymergetic_rxf_intrinsic_core_caps_get(&lay.header, 2u);
        if ((c2 & PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME) != 0u) {
            size_t place = 0u;
            if (pymergetic_rxf_intrinsic_core_word_place(
                    &lay, 2u, PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME, &place) == 0) {
                uint64_t id = pymergetic_rxf_intrinsic_core_word_read(
                    pymergetic_rxf_intrinsic_core_ptr_add(band, at + place), 8u);
                if (id == arch_id) {
                    /* the object: its NAME decides (S6) */
                    size_t name_len = 0u;
                    if (arch_name_of(band, at, out_name, out_name_cap, &name_len) != 0) {
                        return -1; /* an arch object with no name refuses */
                    }
                    int target =
                        pymergetic_rxf_intrinsic_compiler_emit_target_of_name(out_name, name_len);
                    if (out_name_len != 0) {
                        *out_name_len = name_len;
                    }
                    if (target == (int)PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_NONE) {
                        return -1; /* the arch is not known: <name> — out_name carries it */
                    }
                    return target;
                }
            }
        }
        at += lay.total_len;
    }
    return -1; /* the id is not in the band */
}

typedef struct {
    uint8_t *code;
    size_t len;
    size_t cap;
    int err;
    pymergetic_rxf_intrinsic_compiler_bridge_t bridge;         /* the call resolver */
    const pymergetic_rxf_intrinsic_compiler_member_t *members; /* round 12b */
    size_t members_len;
    const pymergetic_rxf_intrinsic_compiler_type_t *types; /* round 12c */
    size_t types_len;
    unsigned slot_base; /* ROUND DS — the bridge table's base: the
                         * unit's slots are BAKED as slot_base + the
                         * parse's index, so several units share ONE
                         * bridge table (the python seat's one-holder
                         * law: mint_pool's 0..2 stand beside the
                         * trampolines' 3..4) */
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
    put(e, 0x55u); /* push rbp */
    put(e, 0x48u); /* mov rbp, rsp */
    put(e, 0x89u);
    put(e, 0xE5u);
    /* the room rounds up to 16: at a call the stack pointer must
     * sit 16-aligned (SysV) — the return address rides on top.
     * Without the round a bridge that uses aligned SSE loads
     * (the python seat's eval loop) faults on movaps. A deep
     * frame (round 8: the seat's 42 locals) needs the imm32
     * form — the imm8 sub truncates at 127. */
    unsigned room = nlocals * 8u;
    room = (room + 15u) & ~15u;
    if (room != 0u) {
        if (room <= 127u) {
            put(e, 0x48u); /* sub rsp, imm8 */
            put(e, 0x83u);
            put(e, 0xECu);
            put(e, (uint8_t)room);
        } else {
            put(e, 0x48u); /* sub rsp, imm32 */
            put(e, 0x81u);
            put(e, 0xECu);
            for (unsigned b = 0; b < 4u; ++b) {
                put(e, (uint8_t)(room >> (8u * b)));
            }
        }
    }
}

/* mov rsp, rbp; pop rbp; ret */
static void emit_epilogue(emitter_t *e) {
    put(e, 0x48u);
    put(e, 0x89u);
    put(e, 0xECu); /* mov rsp, rbp */
    put(e, 0x5Du); /* pop rbp */
    put(e, 0xC3u); /* ret */
}

/* Round 12c (the room round): the room of local i — 8 for a plain
 * value local; the registered type size for a struct local. Returns
 * 0 when a struct local's type has no registered size (the Binary
 * law: no guess bakes into the bytes). */
static uint32_t local_room_of(const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                              const pymergetic_rxf_intrinsic_compiler_type_t *types,
                              size_t types_len, unsigned i) {
    uint32_t r = fn->local_rooms[i];
    if (r != 0u) {
        return r; /* a plain local: 8 */
    }
    if (fn->local_types[i][0] == '\0') {
        return 0u; /* unreachable: add_local set 8 */
    }
    const char *tname = fn->local_types[i];
    for (size_t k = 0u; k < types_len; ++k) {
        size_t j = 0u;
        while (tname[j] != '\0' && types[k].name[j] != '\0' && tname[j] == types[k].name[j]) {
            ++j;
        }
        if (tname[j] == '\0' && types[k].name[j] == '\0') {
            return types[k].size;
        }
    }
    return 0u; /* no registered size */
}

/* Round BX — the member-offset lookup: the registered offset of
 * the member-name table's n-th field (the Binary law: no
 * registered offset, no bytes — the caller refuses). Answers 0
 * with the offset; -1 when the registry is absent or the field
 * has no registered entry. The x86 and aarch64 ADDR_MEMBER arms
 * share this one walk. */
static int member_offset_of(const pymergetic_rxf_intrinsic_compiler_member_t *members,
                            size_t members_len,
                            const pymergetic_rxf_intrinsic_compiler_function_t *fn, unsigned number,
                            uint32_t *out_off) {
    if (members == 0 || members_len == 0u) {
        return -1; /* no registry: the member address refuses */
    }
    const char *fname = fn->members[number];
    for (size_t i = 0u; i < members_len; ++i) {
        size_t j = 0u;
        while (fname[j] != '\0' && members[i].name[j] != '\0' && fname[j] == members[i].name[j]) {
            ++j;
        }
        if (fname[j] == '\0' && members[i].name[j] == '\0') {
            *out_off = members[i].offset;
            return 0;
        }
    }
    return -1; /* the field has no registered offset */
}

/* Round 12c: the base displacement of local i — the frame keeps the
 * plain 8-stride for the plain locals; a struct local's base drops
 * by the EXTRA room of the struct locals at or below it, so the
 * member reads [base, base+room) stay inside the frame:
 *   disp_i = 8*(i+1) + sum_{k<=i} (room_k - 8)   (all extras below rbp)
 * plus its own extra? The struct's room rides BELOW its 8-slot:
 * the base = rbp - 8*(i+1) - extra_leq_i, where extra_leq_i sums
 * (room_k - 8) for every struct k <= i. */
static int local_disp_of(const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                         const pymergetic_rxf_intrinsic_compiler_type_t *types, size_t types_len,
                         unsigned i, uint32_t *out_disp) {
    uint32_t disp = 8u * (i + 1u);
    for (unsigned k = 0u; k <= i; ++k) {
        uint32_t room = local_room_of(fn, types, types_len, k);
        if (room == 0u) {
            return -1;
        }
        if (room > 8u) {
            disp += room - 8u;
        }
    }
    *out_disp = disp;
    return 0;
}

/* the local slot i lives at [rbp-8*(i+1)]. Round 8: a deep frame
 * (the seat's 42 locals) pushes the spill slots past disp8's
 * ±127 reach — the lea takes the disp32 form there. */
static void emit_local_addr_rax(emitter_t *e, unsigned slot) {
    unsigned disp = 8u * (slot + 1u);
    if (disp <= 127u) {
        put(e, 0x48u); /* lea rax, [rbp - disp8] */
        put(e, 0x8Du);
        put(e, 0x45u);
        put(e, (uint8_t)(256u - disp));
    } else {
        put(e, 0x48u); /* lea rax, [rbp - disp32] */
        put(e, 0x8Du);
        put(e, 0x85u);
        for (unsigned i = 0; i < 4u; ++i) {
            put(e, (uint8_t)((0u - disp) >> (8u * i)));
        }
    }
}

/* mov rax, [rax] — load the local's value */
static void emit_load_local_rax(emitter_t *e, unsigned slot) {
    emit_local_addr_rax(e, slot);
    put(e, 0x48u);
    put(e, 0x8Bu);
    put(e, 0x00u); /* mov rax, [rax] */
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
    put(e, 0x48u); /* add rax, rcx */
    put(e, 0x01u);
    put(e, 0xC8u);
}

static void emit_sub(emitter_t *e) {
    put(e, 0x48u); /* sub rax, rcx */
    put(e, 0x29u);
    put(e, 0xC8u);
}

static void emit_mul(emitter_t *e) {
    put(e, 0x48u); /* imul rax, rcx */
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
    put(e, 0xF9u); /* idiv rcx: rax = quotient, rdx = remainder */
}

/* mod: div then take rdx (the remainder) */
static void emit_mod(emitter_t *e) {
    put(e, 0x31u);
    put(e, 0xD2u);
    put(e, 0x48u);
    put(e, 0xF7u);
    put(e, 0xF9u);
    put(e, 0x48u); /* mov rax, rdx — the remainder */
    put(e, 0x89u);
    put(e, 0xD0u);
}

/* and/or over the 0/1 answers: both sides evaluated (round 3's
 * honest form), the bitwise op on the answers */
static void emit_and(emitter_t *e) {
    put(e, 0x48u); /* and rax, rcx */
    put(e, 0x21u);
    put(e, 0xC8u);
}

static void emit_or(emitter_t *e) {
    put(e, 0x48u); /* or rax, rcx */
    put(e, 0x09u);
    put(e, 0xC8u);
}

/* not: the honest logical not — 0 becomes 1, everything else 0
 * (test; setz; movzx — not xor, which only inverts 0/1 words) */
static void emit_not(emitter_t *e) {
    put(e, 0x48u); /* test rax, rax */
    put(e, 0x85u);
    put(e, 0xC0u);
    put(e, 0x0Fu); /* setz al */
    put(e, 0x94u);
    put(e, 0xC0u);
    put(e, 0x0Fu); /* movzx eax, al */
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
    put(e, 0x48u); /* cmp rax, rcx */
    put(e, 0x39u);
    put(e, 0xC8u);
    put(e, 0x0Fu); /* setcc al — modrm C0 (al) */
    put(e, cc);
    put(e, 0xC0u);
    put(e, 0x0Fu); /* movzx eax, al */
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
    put(e, 0x0Fu); /* movzx eax, byte [rcx + rdx*1] */
    put(e, 0xB6u);
    put(e, 0x04u);
    put(e, 0x11u); /* mod=00 reg=000(rax) rm=100 sib: base=001(rcx) index=010(rdx) */
}

/* the byte store: mov [rcx + rdx*1], al — the value's low byte
 * in al (rax carries it), the base in rcx, the index in rdx.
 * No REX: al is the plain low byte of rax. */
static void emit_store_byte(emitter_t *e) {
    put(e, 0x88u); /* mov r/m8, r8 */
    put(e, 0x04u); /* mod=00 reg=000(al) rm=100 sib */
    put(e, 0x11u); /* sib: base=001(rcx) index=010(rdx) */
}

/* mov reg, rcx-family helpers for the store path */
static void emit_mov_rcx_local(emitter_t *e, unsigned slot) {
    emit_local_addr_rax(e, slot);
    put(e, 0x48u); /* mov rcx, [rax] */
    put(e, 0x8Bu);
    put(e, 0x08u);
}

/* mov [rbp - disp], rax — the slot store. Round 8: the disp32
 * form when the slot sits deeper than disp8 reaches. */
static void emit_store_local_rax(emitter_t *e, unsigned slot) {
    unsigned disp = 8u * (slot + 1u);
    if (disp <= 127u) {
        put(e, 0x48u); /* mov [rbp - disp8], rax */
        put(e, 0x89u);
        put(e, 0x45u);
        put(e, (uint8_t)(256u - disp));
    } else {
        put(e, 0x48u); /* mov [rbp - disp32], rax */
        put(e, 0x89u);
        put(e, 0x85u);
        for (unsigned i = 0; i < 4u; ++i) {
            put(e, (uint8_t)((0u - disp) >> (8u * i)));
        }
    }
}

/* mov rcx, [rbp - disp] — the slot load into rcx. */
static void emit_load_local_rcx(emitter_t *e, unsigned slot) {
    unsigned disp = 8u * (slot + 1u);
    if (disp <= 127u) {
        put(e, 0x48u); /* mov rcx, [rbp - disp8] */
        put(e, 0x8Bu);
        put(e, 0x4Du);
        put(e, (uint8_t)(256u - disp));
    } else {
        put(e, 0x48u); /* mov rcx, [rbp - disp32] */
        put(e, 0x8Bu);
        put(e, 0x8Du);
        for (unsigned i = 0; i < 4u; ++i) {
            put(e, (uint8_t)((0u - disp) >> (8u * i)));
        }
    }
}

/* ---- the jumps ----
 * jmp rel32 (E9) / jcc rel32 (0F 8x). The emitter writes 0
 * placeholders and records the fixups; a second pass patches. */

typedef struct {
    size_t at;     /* where the rel32 sits */
    size_t target; /* where it jumps to (patched when known) */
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
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MEMBER: {
        /* slot.field (round 12b — the layout-aware emit): the tree
         * keeps the field symbolic; the caller registered its byte
         * offset (the Binary law forbids a guess). The struct value
         * sits in the slot; the member loads [slot + offset]. */
        if (e->members == 0 || e->members_len == 0u) {
            return -1; /* no registry: the member read refuses */
        }
        const char *fname = fn->members[n->number];
        uint32_t off = 0u;
        int found = 0;
        for (size_t i = 0u; i < e->members_len; ++i) {
            size_t j = 0u;
            while (fname[j] != '\0' && e->members[i].name[j] != '\0' &&
                   fname[j] == e->members[i].name[j]) {
                ++j;
            }
            if (fname[j] == '\0' && e->members[i].name[j] == '\0') {
                off = e->members[i].offset;
                found = 1;
                break;
            }
        }
        if (!found) {
            return -1; /* the field has no registered offset */
        }
        /* the struct lives IN the local's room (round 12c): the
         * callee filled it through &slot; the member reads through
         * the local's BASE — the room-aware displacement — then
         * [base + off] inside the room */
        if (n->param < PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS) {
            emit_local_addr_rax(e, fn->nlocals + n->param);
        } else {
            unsigned li = n->param - PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS;
            uint32_t disp = 0u;
            if (local_disp_of(fn, e->types, e->types_len, li, &disp) != 0) {
                return -1; /* the struct local's type has no registered size */
            }
            put(e, 0x48u);
            put(e, 0x8Du);
            if (disp <= 127u) {
                put(e, 0x45u);
                put(e, (uint8_t)(256u - disp));
            } else {
                put(e, 0x85u);
                for (unsigned b = 0; b < 4u; ++b) {
                    put(e, (uint8_t)((0u - disp) >> (8u * b)));
                }
            }
        }
        /* mov rax, [rax + off] — the registered offset. The modrm
         * 0x40 (mod01, reg=rax, rm=rax) carries the register law;
         * the disp rides behind it. */
        put(e, 0x48u);
        put(e, 0x8Bu);
        if (off <= 127u) {
            put(e, 0x40u); /* mod01 reg=000(rax) rm=000(rax), disp8 */
            put(e, (uint8_t)off);
        } else {
            put(e, 0x80u); /* mod10, disp32 */
            for (unsigned b = 0; b < 4u; ++b) {
                put(e, (uint8_t)(off >> (8u * b)));
            }
        }
        emit_push_rax(e);
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADDR: {
        /* &slot (round 7/12c): the address of the frame slot — a
         * pointer is a u64 (code.md). A struct local names its
         * ROOM base (the callee writes the struct through it);
         * the room-aware displacement carries the extras. */
        if (n->param < PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS) {
            put(e, 0x48u); /* lea rax, [rbp+disp8] */
            put(e, 0x8Du);
            put(e, 0x45u);
            put(e, (uint8_t)(256u - 8u * (fn->nlocals + n->param + 1u)));
        } else {
            unsigned li = n->param - PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS;
            uint32_t disp = 0u;
            if (local_disp_of(fn, e->types, e->types_len, li, &disp) != 0) {
                return -1;
            }
            put(e, 0x48u);
            put(e, 0x8Du);
            if (disp <= 127u) {
                put(e, 0x45u);
                put(e, (uint8_t)(256u - disp));
            } else {
                put(e, 0x85u);
                for (unsigned b = 0; b < 4u; ++b) {
                    put(e, (uint8_t)((0u - disp) >> (8u * b)));
                }
            }
        }
        emit_push_rax(e);
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADDR_MEMBER: {
        /* &slot.field (round BX): the member's address inside the
         * slot's room — lea rax, [rbp - disp] (the base's
         * room-aware displacement, the ADDR node's own law), then
         * add rax, the REGISTERED offset (the member registry —
         * the Binary law forbids a guess; a field with no
         * registered offset refuses). A PARAM base reads its
         * spill slot's address (the prologue's law). */
        uint32_t off = 0u;
        if (member_offset_of(e->members, e->members_len, fn, (unsigned)n->number, &off) != 0) {
            return -1; /* no registered offset: the address refuses */
        }
        if (n->param < PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS) {
            /* the param's spill slot: [rbp - 8*(nlocals + param + 1)]
             * — the ADDR node's own law for a param base */
            put(e, 0x48u); /* lea rax, [rbp+disp8] */
            put(e, 0x8Du);
            put(e, 0x45u);
            put(e, (uint8_t)(256u - 8u * (fn->nlocals + n->param + 1u)));
        } else {
            unsigned li = n->param - PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS;
            uint32_t disp = 0u;
            if (local_disp_of(fn, e->types, e->types_len, li, &disp) != 0) {
                return -1;
            }
            put(e, 0x48u);
            put(e, 0x8Du);
            if (disp <= 127u) {
                put(e, 0x45u);
                put(e, (uint8_t)(256u - disp));
            } else {
                put(e, 0x85u);
                for (unsigned b = 0; b < 4u; ++b) {
                    put(e, (uint8_t)((0u - disp) >> (8u * b)));
                }
            }
        }
        /* add rax, off — the registered offset. The imm32 form
         * covers every registered offset (the uniform law keeps
         * the bytes predictable). 48 05 <disp32> */
        put(e, 0x48u);
        put(e, 0x05u);
        for (unsigned b = 0; b < 4u; ++b) {
            put(e, (uint8_t)(off >> (8u * b)));
        }
        emit_push_rax(e);
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_DEREF: {
        /* *slot (round 7): load the u64 the pointer names */
        if (n->param < PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS) {
            emit_load_local_rax(e, fn->nlocals + n->param);
        } else {
            emit_load_local_rax(e, n->param - PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS);
        }
        put(e, 0x48u); /* mov rax, [rax] */
        put(e, 0x8Bu);
        put(e, 0x00u);
        emit_push_rax(e);
        return 0;
    }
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
        put(e, 0xCAu); /* mov rdx, rcx: the index */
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
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_BIT_AND:
        /* the value AND (round BX): both sides evaluated, the
         * bitwise word — the same machine op NODE_AND rides, the
         * tree's law differs (a value, never a 0/1 fold) */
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
        if (nargs > 6u) {
            return -1; /* the bridge carries six callee arguments
                        * (ROUND DS — take's own ABI: band, band_len,
                        * placeholder_id, dst_off, obj, obj_len —
                        * the trampoline's forward needs the sixth) */
        }
        /* ROUND DS — THE SIXTH ARGUMENT RIDES THE SYSV STACK: the
         * expression walk pushed all six (arg 0 deepest); the
         * spill takes arg 5 into rax FIRST (the last pushed, at
         * [rsp]), then the register pops below consume arg 4..0
         * in reverse, then ONE push puts arg 5 back as the
         * callee's first stack slot — the frame's own bottom sits
         * at rsp ≡ 8 (mod 16) (push rbp; sub rsp, 16k), the five
         * pops plus the one push land the call's rsp ≡ 0 (mod 16),
         * the ABI's alignment law holds with no pad word. The
         * cleanup after the call pops the one slot. */
        if (nargs == 6u) {
            put(e, 0x58u); /* pop rax — arg 5, the last pushed */
        }
        /* pop the arguments in reverse: the last first */
        for (unsigned k = nargs; k-- > 0u;) {
            switch (k) {
            case 0u:
                put(e, 0x5Eu);
                break; /* pop rsi — arg 0 */
            case 1u:
                put(e, 0x5Au);
                break; /* pop rdx — arg 1 */
            case 2u:
                put(e, 0x59u);
                break; /* pop rcx — arg 2 */
            case 3u:
                put(e, 0x41u);
                put(e, 0x58u);
                break; /* pop r8 — arg 3 */
            case 4u:
                put(e, 0x41u);
                put(e, 0x59u);
                break; /* pop r9 — arg 4 */
            case 5u:
                break; /* arg 5 rode the spill above */
            default:
                return -1;
            }
        }
        /* ROUND DS — THE ALIGNMENT PAD + ARG 5: after the
         * balanced pops rsp sits at the frame's 16-aligned bottom;
         * TWO pushes (the pad first — deepest — then arg 5) keep
         * the call's rsp ≡ 0 (mod 16), exactly where the five-arg
         * shape lands by its own arithmetic (the ABI's alignment
         * law — the python seat's bridge uses aligned SSE loads,
         * a misaligned call faults in Py_BuildValue). The callee
         * reads its stack argument at the call's [rsp]: arg 5 on
         * top, the pad free room beneath it; the cleanup pops
         * both words. */
        if (nargs == 6u) {
            put(e, 0x50u); /* push rax — the alignment pad */
            put(e, 0x50u); /* push rax — arg 5, the callee's stack slot */
        }
        /* the slot number into rdi: the bridge's first word
         * (ROUND DS: the unit's slot_base rides with the parse's
         * index — several units share one bridge table) */
        emit_mov_rax_imm(e, (uint64_t)e->slot_base + (uint64_t)n->param);
        put(e, 0x48u);
        put(e, 0x89u);
        put(e, 0xC7u); /* mov rdi, rax */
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
        put(e, 0xD2u); /* call r10 */
        /* ROUND DS — the spill's cleanup: the one stack slot the
         * push laid pops here (the caller-owned convention — the
         * callee does not clean caller-spilled words), so the
         * frame's push/pop balance holds (the expression walk's
         * own law). */
        if (nargs == 6u) {
            put(e, 0x48u);
            put(e, 0x83u);
            put(e, 0xC4u);
            put(e, 0x10u); /* add rsp, 16 — arg 5 and the pad */
        }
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
        if (st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_WHILE ||
            st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF) {
            unsigned next = i + 1u;
            if (st->body_end > next) {
                next = st->body_end;
            }
            if (st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF && st->else_end > next) {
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
        /* local = expr: evaluate into rax, store through the slot.
         * A PARAMETER assignment (round 15's field_set door:
         * v = v / 256) writes the spill slot — the prologue's law
         * (a parameter sits at [rbp-8*(nlocals+i+1)], a local at
         * [rbp-8*(i+1)]); without the branch the param's slot
         * index underflows and the store lands ABOVE rbp —
         * inside the CALLER's frame (the door corrupts the
         * runner's locals: the bug the pure-band swap proof
         * caught, O3-only in the host seats' stack layout). */
        if (eval_to_rax(e, fn, st->expr) != 0) {
            return -1;
        }
        if (st->local < PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS) {
            emit_store_local_rax(e, fn->nlocals + st->local);
        } else {
            emit_store_local_rax(e, st->local - PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS);
        }
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_PSTORE: {
        /* *ptr = expr (round 7): the value into rax, the pointer
         * slot into rcx, mov [rcx], rax */
        if (eval_to_rax(e, fn, st->expr) != 0) {
            return -1;
        }
        /* the pointer's slot value into rcx — the prologue's law:
         * a parameter sits at [rbp-8*(nlocals+i+1)] (the spill),
         * a local at [rbp-8*(i+1)]; the disp32 law when deep */
        if (st->local < PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS) {
            emit_load_local_rcx(e, fn->nlocals + st->local);
        } else {
            emit_load_local_rcx(e, st->local - PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS);
        }
        put(e, 0x48u);
        put(e, 0x89u);
        put(e, 0x01u); /* mov [rcx], rax */
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_STORE: {
        /* base[index] = value: the value into rax (stays), the
         * index into rdx, the base into rcx, then mov [rcx+rdx],
         * al. The order matters: rax (the value) must survive —
         * the index/base loads may not touch it.
         * ROUND BX — THE WORD STORE: when the base slot's
         * declared POINTEE is a u64 kind (a pointer PARAM whose
         * type is uint64_t/size_t/int — the parse's param_is_ptr
         * table), the store writes the full u64:
         * mov [rcx+rdx*8], rax. A byte pointee (uint8_t and the
         * fixed widths — field_set's at[i]) keeps the byte-store
         * law. */
        int is_word_store = 0;
        if (st->base_is_param && st->base_local < PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS &&
            fn->param_is_ptr[st->base_local] != 0u) {
            is_word_store = 1;
        }
        if (eval_to_rax(e, fn, st->expr2) != 0) { /* the value */
            return -1;
        }
        /* stash the value in r10 (a caller-saved the loads do
         * not touch): mov r10, rax — 49 89 C2 */
        put(e, 0x49u);
        put(e, 0x89u);
        put(e, 0xC2u);
        if (eval_to_rax(e, fn, st->expr) != 0) { /* the index */
            return -1;
        }
        put(e, 0x48u);
        put(e, 0x89u);
        put(e, 0xC2u); /* mov rdx, rax: the index */
        if (st->base_is_param) {
            emit_mov_rcx_local(e, fn->nlocals + st->base_local);
        } else {
            emit_mov_rcx_local(e, st->base_local - PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS);
        }
        /* the value back: mov rax, r10 — 4C 89 D0 */
        put(e, 0x4Cu);
        put(e, 0x89u);
        put(e, 0xD0u);
        if (is_word_store) {
            /* mov [rcx+rdx*8], rax — 48 89 04 D1 (SIB: scale 3,
             * base rcx, index rdx) */
            put(e, 0x48u);
            put(e, 0x89u);
            put(e, 0x04u);
            put(e, 0xD1u);
        } else {
            emit_store_byte(e);
        }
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
        put(e, 0x48u); /* test rax, rax */
        put(e, 0x85u);
        put(e, 0xC0u);
        emit_jcc(e, f, 0x84u); /* je -> else/after */
        unsigned skip = f->n - 1u;
        if (emit_stmts(e, fn, f, st->body_start, st->body_end) != 0) {
            return -1;
        }
        if (st->else_start != st->else_end) {
            emit_jmp(e, f); /* then jumps over the else */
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
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_EXPR: {
        /* expr; (round 10): evaluate, drop the answer — a bare
         * call statement (the door helpers answer status ints
         * the unit trusts here) */
        if (eval_to_rax(e, fn, st->expr) != 0) {
            return -1;
        }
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
 * envelope: one function (i64 params -> i64), one export "f",
 * one memory (round W2 — the byte shapes need linear memory),
 * the code with the locals group. The value stack carries the
 * expressions (wasm's own law: the machine stack IS the value
 * stack); the statements walk in order.
 *
 * Round W2 — the memory section. The pointer doors (field_get's
 * at[i] load, field_set's at[i] store) read and write LINEAR
 * MEMORY: a pointer is a u64 (code.md — Binary) whose wasm
 * meaning is an i32 offset, and at[i] lowers to
 * i32.load8_u/i32.store8 at base+i. Every wasm value is a
 * u64/i64 (the parser's law), so the byte loads/stores wrap:
 * i32.wrap_i64 before the address arithmetic, i64.extend_i32_u
 * after a load. The section lays one memory, min 1 page
 * (65536 bytes — the doors need a handful; the honest minimum),
 * no max: the runtime owns the growth. */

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

/* a section: id, size (patched after), content. Round W2: the
 * size placeholder takes up to 5 bytes — the module grew past one
 * byte's reach when the memory section landed (the field doors'
 * code bodies run ~160 bytes) — the patch writes the real LEB and
 * shifts what follows. The reserve guards the worst case (the
 * emitted payload stays under 8192 — emitted_t's cap). */
static size_t wsection_open(wasm_t *e, uint8_t id) {
    wput(e, id);
    /* the size placeholder: 5 bytes — every section fits (the
     * emitted buffer caps at 8192, a 2-byte LEB in truth, but the
     * uniform 5 keeps the patch law simple) */
    for (unsigned i = 0u; i < 5u; ++i) {
        wput(e, 0u);
    }
    return e->len - 5u; /* where the size LEB starts */
}

/* patch a 5-byte LEB placeholder at `at`: encode the real size
 * (e->len - at - 5: the content after the placeholder), shift
 * the content back over the unused placeholder bytes */
static void wpatch_leb(wasm_t *e, size_t at) {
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

static void wsection_close(wasm_t *e, size_t size_at) {
    wpatch_leb(e, size_at);
}

/* the i64 constants */
static void wi64_const(wasm_t *e, uint64_t v) {
    wput(e, 0x42u); /* i64.const */
    /* signed LEB128 */
    for (;;) {
        uint8_t b = (uint8_t)(v & 0x7Fu);
        v >>= 7;
        int done =
            ((v == 0u && (b & 0x40u) == 0u) || (v == 0x7FFFFFFFFFFFFFFFull && (b & 0x40u) != 0u));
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
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_INDEX_PARAM:
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_INDEX_LOCAL:
        /* at[i] (round W2): the walker already pushed the index
         * child's i64; the node wraps it, loads the base's u64,
         * wraps that too, adds (i32: the wasm address law), then
         * loads the byte and extends it back to the u64 the
         * tree's consumers expect.
         *   [.., index_i64] -> wrap -> [.., index_i32]
         *   -> local.get base, wrap -> [.., index_i32, base_i32]
         *   -> i32.add -> [.., offset] -> i32.load8_u -> [.., byte]
         *   -> i64.extend_i32_u -> [.., byte_u64] */
        wput(e, 0xA7u); /* i32.wrap_i64 — the index */
        wput(e, 0x20u); /* local.get — the base */
        wleb(e, wlocal(fn, n->param));
        wput(e, 0xA7u); /* i32.wrap_i64 — the base */
        wput(e, 0x6Au); /* i32.add — the offset = base + index */
        wput(e, 0x2Du); /* i32.load8_u */
        wput(e, 0x00u); /* alignment: 2^0 (a byte) */
        wput(e, 0x00u); /* static offset: 0 — the address is dynamic */
        wput(e, 0xADu); /* i64.extend_i32_u — the byte zero-extends */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_OR:
        wput(e, 0x72u); /* i64.or */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_AND:
        /* round BX — the missing arm: the honest && lowers to the
         * bitwise i64.and over the two evaluated answers (the
         * x86/aarch64 arms' own law — both sides already hold
         * 0/1 words from the comparison nodes) */
        wput(e, 0x71u); /* i64.and */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_BIT_AND:
        /* round BX — the value AND: the same opcode, the tree's
         * value law (never a 0/1 fold) */
        wput(e, 0x71u); /* i64.and */
        return 0;
    /* ROUND BX — THE HONEST CUT: NODE_ADDR_MEMBER refuses on
     * wasm32 (the default case below) — the arch holds no
     * address-of frame slots in linear-memory terms and the
     * door units that need it (the index cluster) are
     * x86_64/aarch64 targets this round. The word store through
     * a pointer param keeps the byte law here too: a pointer is
     * a u64 whose wasm meaning is an i32 offset, and the
     * u64-granular store shape is a later round's. */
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
static int emit_wasm_stmts_range(wasm_t *e, const pymergetic_rxf_intrinsic_compiler_function_t *fn,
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
        wput(e, 0x02u);
        wput(e, 0x40u); /* block void */
        wput(e, 0x03u);
        wput(e, 0x40u); /* loop void */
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
            wput(e, 0x59u);
            break; /* i >= n exits */
        case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GT:
            wput(e, 0x57u);
            break; /* i <= n */
        case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_LE:
            wput(e, 0x55u);
            break; /* i > n */
        case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GE:
            wput(e, 0x53u);
            break; /* i < n */
        case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_EQ:
            wput(e, 0x52u);
            break; /* i != n */
        case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NE:
            wput(e, 0x51u);
            break; /* i == n */
        default:
            /* a non-comparison condition: emit it and test eq 0 */
            if (emit_wasm_expr(e, fn, st->expr) != 0) {
                return -1;
            }
            wi64_const(e, 0u);
            wput(e, 0x51u); /* eq 0: true -> false -> exit */
            break;
        }
        wput(e, 0x04u);
        wput(e, 0x40u); /* if void */
        wput(e, 0x0Cu);
        wleb(e, 2u);    /* br 2 (out) */
        wput(e, 0x0Bu); /* end if */
        if (emit_wasm_stmts_range(e, fn, st->body_start, st->body_end) != 0) {
            return -1;
        }
        wput(e, 0x0Cu);
        wleb(e, 0u);    /* br 0 (continue) */
        wput(e, 0x0Bu); /* end loop */
        wput(e, 0x0Bu); /* end block */
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF: {
        if (emit_wasm_expr(e, fn, st->expr) != 0) {
            return -1;
        }
        wput(e, 0x04u);
        wput(e, 0x40u); /* if void */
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
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_STORE: {
        /* at[i] = v (round W2): the memory store. The wasm law:
         * i32.store8 pops the ADDRESS (deeper) then the VALUE —
         * the address rides the stack first. The base's u64 and
         * the index's u64 both wrap to i32, add, then the value
         * expr evaluates and wraps. */
        /* the address: base + index, both i32 */
        wput(e, 0x20u); /* local.get — the base */
        wleb(e, wlocal(fn, st->base_local));
        wput(e, 0xA7u); /* i32.wrap_i64 — the base */
        if (st->expr != PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE) {
            if (emit_wasm_expr(e, fn, st->expr) != 0) {
                return -1;
            }
            wwiden(e, fn, st->expr);
        } else {
            wi64_const(e, 0u);
        }
        wput(e, 0xA7u); /* i32.wrap_i64 — the index */
        wput(e, 0x6Au); /* i32.add — the offset = base + index */
        /* the value: the expr, wrapped */
        if (st->expr2 != PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE) {
            if (emit_wasm_expr(e, fn, st->expr2) != 0) {
                return -1;
            }
            wwiden(e, fn, st->expr2);
        } else {
            wi64_const(e, 0u);
        }
        wput(e, 0xA7u); /* i32.wrap_i64 — the value's low byte */
        wput(e, 0x3Au); /* i32.store8 */
        wput(e, 0x00u); /* alignment: 2^0 (a byte) */
        wput(e, 0x00u); /* static offset: 0 */
        return 0;
    }
    default:
        return -1;
    }
}

static int emit_wasm_stmts_range(wasm_t *e, const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                                 unsigned start, unsigned end) {
    unsigned i = start;
    while (i < end) {
        if (emit_wasm_stmt(e, fn, i) != 0) {
            return -1;
        }
        const pymergetic_rxf_intrinsic_compiler_stmt_t *st = &fn->stmts[i];
        if (st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_WHILE ||
            st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF) {
            unsigned next = i + 1u;
            if (st->body_end > next) {
                next = st->body_end;
            }
            if (st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF && st->else_end > next) {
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
    const pymergetic_rxf_intrinsic_compiler_member_t *members, size_t members_len,
    const pymergetic_rxf_intrinsic_compiler_type_t *types, size_t types_len,
    pymergetic_rxf_intrinsic_compiler_emitted_t *out) {
    (void)members;
    (void)members_len;
    (void)types;
    (void)types_len;
    (void)bridge;
    wasm_t e;
    e.code = out->code;
    e.len = 0u;
    e.cap = sizeof(out->code);
    e.err = 0;

    /* the module magic */
    wput(&e, 0x00u);
    wput(&e, 0x61u);
    wput(&e, 0x73u);
    wput(&e, 0x6Du);
    wput(&e, 0x01u);
    wput(&e, 0x00u);
    wput(&e, 0x00u);
    wput(&e, 0x00u);

    /* the type section: one type (i64 x nparams -> i64) */
    {
        size_t at = wsection_open(&e, 0x01u);
        wleb(&e, 1u);    /* one type */
        wput(&e, 0x60u); /* func */
        wleb(&e, fn->nparams);
        for (unsigned i = 0; i < fn->nparams; ++i) {
            wput(&e, 0x7Eu); /* i64 */
        }
        wleb(&e, 1u);    /* one result */
        wput(&e, 0x7Eu); /* i64 */
        wsection_close(&e, at);
    }
    /* the function section */
    {
        size_t at = wsection_open(&e, 0x03u);
        wleb(&e, 1u); /* one function */
        wleb(&e, 0u); /* type 0 */
        wsection_close(&e, at);
    }
    /* the memory section (round W2): one memory, min 1 page —
     * the doors need a handful of bytes; the honest minimum.
     * No max: the runtime owns the growth. The section sits
     * between function and export (the module law's order). */
    {
        size_t at = wsection_open(&e, 0x05u);
        wleb(&e, 1u);    /* one memory */
        wput(&e, 0x00u); /* the limits flag: min only */
        wleb(&e, 1u);    /* min: 1 page (65536 bytes) */
        wsection_close(&e, at);
    }
    /* the export section: "f" and the memory (round W2: the seat
     * seeds and reads the linear memory through the export —
     * the aarch64 twin's data page pattern) */
    {
        size_t at = wsection_open(&e, 0x07u);
        wleb(&e, 2u);    /* two exports */
        wput(&e, 0x01u); /* the name length */
        wput(&e, (uint8_t)PYMERGETIC_RXF_INTRINSIC_COMPILER_WASM_NAME);
        wput(&e, 0x00u); /* kind: function */
        wleb(&e, 0u);    /* index 0 */
        wput(&e, 0x03u); /* the name length: "mem" */
        wput(&e, 'm');
        wput(&e, 'e');
        wput(&e, 'm');
        wput(&e, 0x02u); /* kind: memory */
        wleb(&e, 0u);    /* index 0 */
        wsection_close(&e, at);
    }
    /* the code section */
    {
        size_t at = wsection_open(&e, 0x0Au);
        wleb(&e, 1u); /* one body */
        /* the body: locals group (the user locals after the
         * params), the statements, the implicit return 0. The
         * body size placeholder takes the 5-byte LEB law (the
         * W2 shapes run past 127 — wpatch_leb writes it after) */
        size_t body_at = e.len;
        for (unsigned i = 0u; i < 5u; ++i) {
            wput(&e, 0u);
        }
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
            if (st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_WHILE ||
                st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF) {
                unsigned next = i + 1u;
                if (st->body_end > next) {
                    next = st->body_end;
                }
                if (st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF && st->else_end > next) {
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
        wpatch_leb(&e, body_at);
        wsection_close(&e, at);
    }
    if (e.err != 0) {
        return -1;
    }
    out->code_len = e.len;
    out->entry = 0u;  /* the export IS the entry */
    out->nslots = 0u; /* round 5: no calls on wasm32 */
    return 0;
}

/* ------------------------------------------------------------------ */
/* the aarch64 emitter (round 6)                                      */
/* ------------------------------------------------------------------ */

/* The arm law: fixed-width 4-byte instructions, 31 general registers,
 * the answer in x0, the first 8 arguments in x0..x7, the frame pointer
 * x29, the link register x30. The proof rides llvm-objdump: the emitted
 * bytes disassemble (and clang -target aarch64 cross-checks the shapes).
 *
 * The frame: stp x29, x30, [sp, #-N]! opens, ldp closes; the locals
 * live at [sp, #8*(i+1)]... this round: the params spill to x19.. no —
 * round 6 keeps the x86 law: the prologue spills every param to a
 * stack slot below the frame, the body reads params through the slots.
 * The expression stack rides the REAL machine stack: str/ldr [sp, #-8]!
 * push, ldr x, [sp], #8 pop. */

typedef struct {
    uint8_t *code;
    size_t len;
    size_t cap;
    int err;
    pymergetic_rxf_intrinsic_compiler_bridge_t bridge;         /* the call resolver */
    const pymergetic_rxf_intrinsic_compiler_member_t *members; /* round 12b */
    size_t members_len;
    const pymergetic_rxf_intrinsic_compiler_type_t *types; /* round 12c */
    size_t types_len;
    unsigned slot_base; /* ROUND DS — the bridge table's base (the
                         * x86 arm's own law; the arm stays 0 until
                         * an arm door needs a shared table) */
} a64_t;

static void aput(a64_t *e, uint32_t insn) {
    if (e->len + 4u <= e->cap) {
        e->code[e->len++] = (uint8_t)(insn & 0xFFu);
        e->code[e->len++] = (uint8_t)((insn >> 8) & 0xFFu);
        e->code[e->len++] = (uint8_t)((insn >> 16) & 0xFFu);
        e->code[e->len++] = (uint8_t)((insn >> 24) & 0xFFu);
    } else {
        e->err = -1;
    }
}

/* instruction builders (the encodings verified via llvm-mc) */

/* movz/movk: a 64-bit immediate */
static void a64_mov_imm(a64_t *e, unsigned rd, uint64_t v) {
    /* movz: sf=1 opc=10 100101 — the low 16, then movk the rest.
     * The MOVK opcode is sf(1) opc(11) 100101 hw(2): the plain base
     * 0xF2800000 carries NO hw — the field rides bits 22..21 per
     * part (1=<<16, 2=<<32, 3=<<48). The four stamp parts verified
     * against llvm-mc (movk x0, #0x3066, lsl #16 = c0 0c a6 f2). */
    aput(e, 0xD2800000u | ((uint32_t)(v & 0xFFFFu) << 5) | (uint32_t)rd);
    for (uint32_t hw = 1u; hw < 4u; ++hw) {
        uint32_t part = (uint32_t)((v >> (16 * hw)) & 0xFFFFu);
        if (part == 0u) {
            continue;
        }
        aput(e, 0xF2800000u | (part << 5) | (hw << 21) | (uint32_t)rd);
    }
}

/* add rd, rn, rm */
static void a64_add(a64_t *e, unsigned rd, unsigned rn, unsigned rm) {
    aput(e, 0x8B000000u | ((uint32_t)rm << 16) | ((uint32_t)rn << 5) | (uint32_t)rd);
}

/* sub rd, rn, rm */
static void a64_sub(a64_t *e, unsigned rd, unsigned rn, unsigned rm) {
    aput(e, 0xCB000000u | ((uint32_t)rm << 16) | ((uint32_t)rn << 5) | (uint32_t)rd);
}

/* mul rd, rn, rm */
static void a64_mul(a64_t *e, unsigned rd, unsigned rn, unsigned rm) {
    aput(e, 0x9B007C00u | ((uint32_t)rm << 16) | ((uint32_t)rn << 5) | (uint32_t)rd);
}

/* sdiv rd, rn, rm */
static void a64_sdiv(a64_t *e, unsigned rd, unsigned rn, unsigned rm) {
    aput(e, 0x9AC00C00u | ((uint32_t)rm << 16) | ((uint32_t)rn << 5) | (uint32_t)rd);
}

/* msub rd, rn, rm, ra: rd = ra - rn*rm. The data-processing form:
 * sf 00 11011 000 Rm o0 Ra Rn Rd with o0 = 1 (the subtract flag) —
 * llvm-mc: msub x0, x1, x2, x0 = 0x9B028020 (bit 15 set). Ra rides
 * bits 14..10. */
static void a64_msub(a64_t *e, unsigned rd, unsigned rn, unsigned rm, unsigned ra) {
    aput(e, 0x9B008000u | ((uint32_t)rm << 16) | ((uint32_t)ra << 10) | ((uint32_t)rn << 5) |
                (uint32_t)rd);
}

/* neg rd, rn */
static void a64_neg(a64_t *e, unsigned rd, unsigned rn) {
    aput(e, 0xCB0003E0u | ((uint32_t)rn << 5) | (uint32_t)rd);
}

/* and rd, rn, rm */
static void a64_and(a64_t *e, unsigned rd, unsigned rn, unsigned rm) {
    aput(e, 0x8A000000u | ((uint32_t)rm << 16) | ((uint32_t)rn << 5) | (uint32_t)rd);
}

/* orr rd, rn, rm */
static void a64_orr(a64_t *e, unsigned rd, unsigned rn, unsigned rm) {
    aput(e, 0xAA000000u | ((uint32_t)rm << 16) | ((uint32_t)rn << 5) | (uint32_t)rd);
}

/* cmp rn, rm: subs xzr, rn, rm */
static void a64_cmp(a64_t *e, unsigned rn, unsigned rm) {
    aput(e, 0xEB00001Fu | ((uint32_t)rm << 16) | ((uint32_t)rn << 5));
}

/* cset rd, cond: csinc rd, xzr, xzr, inv(cond) */
static void a64_cset(a64_t *e, unsigned rd, uint32_t cond) {
    /* cset rd, cond = csinc rd, xzr, xzr, inv(cond): when inv holds the
     * answer is xzr, else xzr + 1 — 0 or 1. The CSINC encoding:
     * 1 00 11010 110 Rm inv 01 Rn Rd with Rm = Rn = 31 (xzr); the six
     * answers verified against llvm-mc (cset x0, lt = 0x9A9FA7E0). */
    uint32_t inv = cond ^ 1u;
    aput(e, 0x9A9F0000u | (31u << 16) | (inv << 12) | (1u << 10) | (31u << 5) | (uint32_t)rd);
}

/* the b.cond: imm19 in units of 4 (the fixup law) */
typedef struct {
    size_t at; /* where the imm19 sits */
    size_t target;
    int has_target;
} a64_fixup_t;

#define A64_MAX_FIXUPS 64
typedef struct {
    a64_fixup_t items[A64_MAX_FIXUPS];
    unsigned n;
    int err;
} a64_fixups_t;

static int a64_add_fixup(a64_fixups_t *f, size_t at) {
    if (f->n >= A64_MAX_FIXUPS) {
        f->err = -1;
        return -1;
    }
    f->items[f->n].at = at;
    f->items[f->n].target = 0u;
    f->items[f->n].has_target = 0;
    ++f->n;
    return (int)(f->n - 1u);
}

static void a64_set_fixup(a64_fixups_t *f, unsigned idx, size_t target) {
    f->items[idx].target = target;
    f->items[idx].has_target = 1;
}

/* b.cond with a placeholder imm19 (0) — the fixup patches */
static void a64_bcond(a64_t *e, a64_fixups_t *f, uint32_t cond) {
    aput(e, 0x54000000u | (cond << 0)); /* b.cond: bits 23..5 = imm19 */
    a64_add_fixup(f, e->len);           /* the imm19 sits AFTER the instruction */
}

/* b (unconditional) */
static void a64_b(a64_t *e, a64_fixups_t *f) {
    aput(e, 0x14000000u);
    a64_add_fixup(f, e->len);
}

/* push x0: str x0, [sp, #-8]! — pre-index, imm9 = -8 (0x1F8), Rn = 31 */
static void a64_push_x0(a64_t *e) {
    aput(e, 0xF8000000u | (0x1F8u << 12) | (3u << 10) | (31u << 5) | 0u);
}

/* pop x0: ldr x0, [sp], #8 — post-index: 11111000 01 0 imm9 01 Rn Rt */
static void a64_pop_x0(a64_t *e) {
    aput(e, 0xF8400000u | (8u << 12) | (1u << 10) | (31u << 5) | 0u);
}

/* pop x1: ldr x1, [sp], #8 */
static void a64_pop_x1(a64_t *e) {
    aput(e, 0xF8400000u | (8u << 12) | (1u << 10) | (31u << 5) | 1u);
}

/* mov rd, rn (register, orr rd, rn, xzr) */
static void a64_mov(a64_t *e, unsigned rd, unsigned rn) {
    aput(e, 0xAA0003E0u | ((uint32_t)rn << 5) | (uint32_t)rd);
}

/* the conditions of b.cond/cset */
#define A64_EQ 0u
#define A64_NE 1u
#define A64_GE 10u /* a >= b: after cmp a, b — ge */
#define A64_LT 11u
#define A64_GT 12u
#define A64_LE 13u

/* the frame layout: stp x29, x30, [sp, #-room]! then the params spill.
 * Round 6: the room = 16 (the frame pair) + 8*(nparams + nlocals); the
 * params spill at [sp, #16 + 8*i], the locals at [sp, #16 + 8*(nparams+i)].
 * The expression stack rides BELOW the frame: each push str [sp, #-8]!.
 * The prologue must move sp first — but then the param slots shift! The
 * honest order: stp opens the frame at the FINAL sp, the params spill
 * into it, the expression pushes go below. */
/* the aarch64 expression walker: the answer in x0, the stack machine
 * (the x86 law: a leaf loads x0 and pushes; an op pops x1 (right) and
 * x0 (left), computes into x0, pushes) */
static int emit_a64_expr(a64_t *e, a64_fixups_t *f,
                         const pymergetic_rxf_intrinsic_compiler_function_t *fn, unsigned root,
                         size_t frame_base, unsigned nparams);

/* the slot place (the parser's numbering): a parameter is its own
 * index (0..5), a local is MAX_PARAMS + its own index. The frame lays
 * TWO windows: the params first, then the locals — so a param lands at
 * frame_base + 8*param, a local at frame_base + 8*(nparams + local).
 * The x86 emitter keeps the same law through its rbp windows.
 *
 * Round 12c (the room round): a struct local's BASE drops by the
 * extra room of the struct locals at or below it — this helper
 * takes the room walk (the aarch64 emitter's frame keeps the same
 * law the x86 one spells). */
static size_t a64_slot_place(size_t frame_base, unsigned nparams, unsigned slot,
                             const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                             const pymergetic_rxf_intrinsic_compiler_type_t *types,
                             size_t types_len) {
    if (slot < PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS) {
        return frame_base + 8u * (size_t)slot;
    }
    unsigned local = slot - PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS;
    size_t place = frame_base + 8u * ((size_t)nparams + (size_t)local);
    /* the room extras: every struct local at or below this one adds
     * its extra (room - 8) ABOVE the frame window */
    for (unsigned k = 0u; k <= local; ++k) {
        uint32_t room = 8u;
        if (fn->local_rooms[k] == 0u && fn->local_types[k][0] != '\0') {
            const char *tname = fn->local_types[k];
            for (size_t i = 0u; i < types_len; ++i) {
                size_t j = 0u;
                while (tname[j] != '\0' && types[i].name[j] != '\0' &&
                       tname[j] == types[i].name[j]) {
                    ++j;
                }
                if (tname[j] == '\0' && types[i].name[j] == '\0') {
                    room = types[i].size;
                    break;
                }
            }
        }
        if (room > 8u) {
            place += room - 8u;
        }
    }
    return place;
}

/* ldr x0, [x29, #imm]: opc=01 V=0 111001 size=11, imm12 = imm/8,
 * Rn = 29 (x29, bits 9..5), Rt = 0 */
static void a64_ldr_x0_x29(a64_t *e, uint32_t imm) {
    aput(e, 0xF9400000u | ((imm / 8u) << 10) | (29u << 5));
}

/* str x1, [x29, #imm] — the frame slots are x29-relative (the parser's
 * two-window numbering rides above the frame pair) */
static void a64_str_x1_x29(a64_t *e, uint32_t imm) {
    aput(e, 0xF9000000u | ((imm / 8u) << 10) | (29u << 5) | 1u);
}

/* ldr x1, [x29, #imm] — the pointer load of the PSTORE path */
static void a64_ldr_x1_x29(a64_t *e, uint32_t imm) {
    aput(e, 0xF9400000u | ((imm / 8u) << 10) | (29u << 5) | 1u);
}

/* ldrb w0, [x0, x1] */
static void a64_ldrb_reg(a64_t *e) {
    aput(e, 0x38616800u);
}

/* strb w2, [x0, x1] */
static void a64_strb_reg(a64_t *e) {
    aput(e, 0x38216802u);
}

static int emit_a64_node(a64_t *e, a64_fixups_t *f,
                         const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                         const pymergetic_rxf_intrinsic_compiler_node_t *n, size_t frame_base,
                         unsigned nparams) {
    (void)f;
    switch (n->kind) {
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NUMBER:
        a64_mov_imm(e, 0u, n->number);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_PARAM:
        a64_ldr_x0_x29(
            e, (uint32_t)a64_slot_place(frame_base, nparams, n->param, fn, e->types, e->types_len));
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADD:
        a64_pop_x1(e);
        a64_pop_x0(e);
        a64_add(e, 0u, 0u, 1u);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_SUB:
        a64_pop_x1(e);
        a64_pop_x0(e);
        a64_sub(e, 0u, 0u, 1u);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MUL:
        a64_pop_x1(e);
        a64_pop_x0(e);
        a64_mul(e, 0u, 0u, 1u);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_DIV:
        a64_pop_x1(e);
        a64_pop_x0(e);
        a64_sdiv(e, 0u, 0u, 1u);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MOD:
        /* x0 % x1 = x0 - x1 * (x0 / x1) — msub x0, x1, x2, x0 with x2=quot */
        a64_pop_x1(e);
        a64_pop_x0(e);
        a64_sdiv(e, 2u, 0u, 1u);     /* x2 = x0 / x1 */
        a64_msub(e, 0u, 1u, 2u, 0u); /* x0 = x0 - x1*x2 */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_LT:
        a64_pop_x1(e);
        a64_pop_x0(e);
        a64_cmp(e, 0u, 1u);      /* cmp x0, x1 */
        a64_cset(e, 0u, A64_LT); /* x0 = (x0 < x1) */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GT:
        a64_pop_x1(e);
        a64_pop_x0(e);
        a64_cmp(e, 0u, 1u);
        a64_cset(e, 0u, A64_GT);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_LE:
        a64_pop_x1(e);
        a64_pop_x0(e);
        a64_cmp(e, 0u, 1u);
        a64_cset(e, 0u, A64_LE);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GE:
        a64_pop_x1(e);
        a64_pop_x0(e);
        a64_cmp(e, 0u, 1u);
        a64_cset(e, 0u, A64_GE);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_EQ:
        a64_pop_x1(e);
        a64_pop_x0(e);
        a64_cmp(e, 0u, 1u);
        a64_cset(e, 0u, A64_EQ);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NE:
        a64_pop_x1(e);
        a64_pop_x0(e);
        a64_cmp(e, 0u, 1u);
        a64_cset(e, 0u, A64_NE);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_AND:
        a64_pop_x1(e);
        a64_pop_x0(e);
        a64_and(e, 0u, 0u, 1u);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_BIT_AND:
        /* the value AND (round BX): the same register law AND
         * rides, the tree's value law (never a 0/1 fold) */
        a64_pop_x1(e);
        a64_pop_x0(e);
        a64_and(e, 0u, 0u, 1u);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_OR:
        a64_pop_x1(e);
        a64_pop_x0(e);
        a64_orr(e, 0u, 0u, 1u);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NOT:
        /* !x: pop the child, cmp x0, xzr, cset x0, eq */
        a64_pop_x0(e);
        a64_cmp(e, 0u, 31u);
        a64_cset(e, 0u, A64_EQ);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NEG:
        a64_pop_x0(e);
        a64_neg(e, 0u, 0u);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_INDEX_PARAM:
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_INDEX_LOCAL:
        /* the index child sits on the stack (the walker pushed it):
         * pop it into x1, load the base into x0, ldrb w0, [x0, x1] */
        a64_pop_x1(e);
        a64_ldr_x0_x29(
            e, (uint32_t)a64_slot_place(frame_base, nparams, n->param, fn, e->types, e->types_len));
        a64_ldrb_reg(e);
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MEMBER: {
        /* slot.field (round 12b): the registered offset loads the
         * u64 the struct value holds at [x0, #off] */
        if (e->members == 0 || e->members_len == 0u) {
            return -1;
        }
        const char *fname = fn->members[n->number];
        uint32_t off = 0u;
        int found = 0;
        for (size_t i = 0u; i < e->members_len; ++i) {
            size_t j = 0u;
            while (fname[j] != '\0' && e->members[i].name[j] != '\0' &&
                   fname[j] == e->members[i].name[j]) {
                ++j;
            }
            if (fname[j] == '\0' && e->members[i].name[j] == '\0') {
                off = e->members[i].offset;
                found = 1;
                break;
            }
        }
        if (!found) {
            return -1;
        }
        a64_ldr_x0_x29(
            e, (uint32_t)a64_slot_place(frame_base, nparams, n->param, fn, e->types, e->types_len));
        /* ldr x0, [x0, #off] — imm12 = off/8 (the u64 words stay
         * aligned; a non-multiple offset refuses) */
        if ((off & 7u) != 0u || off > 32760u) {
            return -1;
        }
        aput(e, 0xF9400000u | ((off / 8u) << 10) | (0u << 5) | 0u);
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADDR: {
        /* &slot (round 7): the frame slot's address — x29 plus the
         * slot place (a pointer is a u64, code.md) */
        size_t place = a64_slot_place(frame_base, nparams, n->param, fn, e->types, e->types_len);
        a64_mov_imm(e, 0u, (uint64_t)place);
        /* add x0, x29, x0: ADD (shifted register) sf=1 — the Rn
         * field is x29 (29): 0x8B000000 | rm<<16 | rn<<5 | rd with
         * rm = x0, rn = x29, rd = x0 (llvm: 00 03 00 8b) */
        aput(e, 0x8B000000u | (0u << 16) | (29u << 5) | 0u);
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADDR_MEMBER: {
        /* &slot.field (round BX): the member's address — the slot's
         * place plus the REGISTERED offset (member_offset_of's own
         * walk; a field with no registered offset refuses). add
         * x0, x0, #off carries the imm12 (the wider offsets pay
         * movz/movk first). */
        uint32_t off = 0u;
        if (member_offset_of(e->members, e->members_len, fn, (unsigned)n->number, &off) != 0) {
            return -1; /* no registered offset: the address refuses */
        }
        size_t place = a64_slot_place(frame_base, nparams, n->param, fn, e->types, e->types_len);
        a64_mov_imm(e, 0u, (uint64_t)place);
        aput(e, 0x8B000000u | (0u << 16) | (29u << 5) | 0u); /* add x0, x29, x0 */
        if (off <= 4095u) {
            /* add x0, x0, #off: 0x91000000 | imm12<<10 | rn<<5 | rd */
            aput(e, 0x91000000u | ((uint32_t)off << 10) | (0u << 5) | 0u);
        } else {
            a64_mov_imm(e, 9u, off);
            a64_add(e, 0u, 0u, 9u);
        }
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_DEREF: {
        /* *slot (round 7): load the pointer's u64, then the u64 it
         * names: ldr x0, [x0] */
        a64_ldr_x0_x29(
            e, (uint32_t)a64_slot_place(frame_base, nparams, n->param, fn, e->types, e->types_len));
        aput(e, 0xF9400000u | (0u << 10) | (0u << 5) | 0u); /* ldr x0, [x0] */
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_CALL: {
        /* the call (code.md — the alias table): the binary holds only
         * the slot number. The walker already evaluated and pushed the
         * flat arguments left to right (the call_args table); the last
         * pushed is the last argument. The AAPCS64 bridge law:
         *   x0 = the slot, x1..x5 = the arguments (the bridge's face
         *   carries six words: slot, then five arguments), the answer
         *   in x0. The arguments live in the frame slots (the prologue
         * spilled them); x19 holds the caller-saved expression depth:
         * no — the pushes and pops balanced before this point, so sp
         * sits at the frame bottom; the args pop straight into the
         * argument registers. */
        if (e->bridge == 0) {
            return -1; /* a call without a bridge: refused */
        }
        unsigned nargs = n->right;
        if (nargs > 5u) {
            return -1; /* the bridge carries five callee arguments.
                        * ROUND DS grew the x86 arm to six (take's
                        * trampoline); the AAPCS64 sixth-arg stack
                        * slot is a later round's emit law — the
                        * arm's door bodies carry at most five
                        * today, the honest cut the refusal
                        * names. */
        }
        /* pop the arguments in reverse: the last pushed first —
         * arg k lands in x(1+k): ldr x(1+k), [sp], #8 */
        for (unsigned k = nargs; k-- > 0u;) {
            /* post-index ldr x(1+k), [sp], #8: 0xF8400000 | 8<<12 | 01<<10
             * | 31<<5 | (1+k) */
            aput(e, 0xF8400000u | (8u << 12) | (1u << 10) | (31u << 5) | (1u + k));
        }
        /* the slot number into x0 (the bridge's first word) */
        a64_mov_imm(e, 0u, n->param);
        /* the bridge address into x10: movz/movk the 64-bit word */
        {
            uint64_t addr = (uint64_t)(uintptr_t)e->bridge;
            a64_mov_imm(e, 10u, addr);
        }
        /* AAPCS: sp 16-aligned at the call — the pushes and pops
         * balanced before this point, so sp sits at the frame bottom
         * (a 16-multiple). blr x10 */
        aput(e, 0xD63F0140u); /* blr x10 */
        /* the answer stays in x0 — the parent walker pushes it (the
         * uniform law: every node leaves its answer in x0) */
        return 0;
    }
    default:
        return -1;
    }
}

static int emit_a64_expr(a64_t *e, a64_fixups_t *f,
                         const pymergetic_rxf_intrinsic_compiler_function_t *fn, unsigned root,
                         size_t frame_base, unsigned nparams) {
    if (root >= fn->nnodes) {
        return -1;
    }
    const pymergetic_rxf_intrinsic_compiler_node_t *n = &fn->nodes[root];
    /* the CALL special case (the x86 walker's law): a CALL's `right`
     * is the ARGUMENT COUNT, not a child — the arguments come from the
     * flat call_args table and evaluate here, left to right, pushing
     * their answers; the handler pops them in reverse. */
    if (n->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_CALL) {
        unsigned first = (unsigned)n->number;
        unsigned nargs = n->right;
        for (unsigned i = 0; i < nargs; ++i) {
            if (emit_a64_expr(e, f, fn, fn->call_args[first + i], frame_base, nparams) != 0) {
                return -1;
            }
            a64_push_x0(e);
        }
        return emit_a64_node(e, f, fn, n, frame_base, nparams);
    }
    if (n->left != PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE) {
        if (emit_a64_expr(e, f, fn, n->left, frame_base, nparams) != 0) {
            return -1;
        }
        a64_push_x0(e);
    }
    if (n->right != PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE) {
        if (emit_a64_expr(e, f, fn, n->right, frame_base, nparams) != 0) {
            return -1;
        }
        a64_push_x0(e);
    }
    return emit_a64_node(e, f, fn, n, frame_base, nparams);
}

/* the statement walker (the owned-range law) */
static int emit_a64_stmt(a64_t *e, a64_fixups_t *f,
                         const pymergetic_rxf_intrinsic_compiler_function_t *fn, unsigned s,
                         size_t frame_base, unsigned nparams);

static int emit_a64_stmts_range(a64_t *e, a64_fixups_t *f,
                                const pymergetic_rxf_intrinsic_compiler_function_t *fn,
                                unsigned start, unsigned end, size_t frame_base, unsigned nparams) {
    unsigned i = start;
    while (i < end) {
        if (emit_a64_stmt(e, f, fn, i, frame_base, nparams) != 0) {
            return -1;
        }
        const pymergetic_rxf_intrinsic_compiler_stmt_t *st = &fn->stmts[i];
        if (st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_WHILE ||
            st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF) {
            unsigned next = i + 1u;
            if (st->body_end > next) {
                next = st->body_end;
            }
            if (st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF && st->else_end > next) {
                next = st->else_end;
            }
            i = next;
        } else {
            ++i;
        }
    }
    return 0;
}

static int emit_a64_stmt(a64_t *e, a64_fixups_t *f,
                         const pymergetic_rxf_intrinsic_compiler_function_t *fn, unsigned s,
                         size_t frame_base, unsigned nparams) {
    const pymergetic_rxf_intrinsic_compiler_stmt_t *st = &fn->stmts[s];
    switch (st->kind) {
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_DECL:
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_ASSIGN:
        /* a DECL without an initialiser stores 0 (round 7: the
         * frame holds every local from the prologue) */
        if (st->expr != PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE) {
            if (emit_a64_expr(e, f, fn, st->expr, frame_base, nparams) != 0) {
                return -1;
            }
        } else {
            a64_mov_imm(e, 0u, 0u);
        }
        /* mov x1, x0; str x1, [sp, #slot] */
        a64_mov(e, 1u, 0u);
        a64_str_x1_x29(e, (uint32_t)a64_slot_place(frame_base, nparams, st->local, fn, e->types,
                                                   e->types_len));
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_RETURN:
        if (st->expr != PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE) {
            if (emit_a64_expr(e, f, fn, st->expr, frame_base, nparams) != 0) {
                return -1;
            }
        } else {
            a64_mov_imm(e, 0u, 0u);
        }
        /* the epilogue inline (the x86 law): a return LEAVES — it
         * never falls through to what follows */
        aput(e, 0xA8C17BFDu); /* ldp x29, x30, [sp], #16 */
        aput(e, 0xD65F03C0u); /* ret */
        return 0;
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_PSTORE: {
        /* *ptr = expr (round 7): the value into x0, the pointer
         * slot into x1, str x0, [x1] */
        if (st->expr != PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE) {
            if (emit_a64_expr(e, f, fn, st->expr, frame_base, nparams) != 0) {
                return -1;
            }
        } else {
            a64_mov_imm(e, 0u, 0u);
        }
        /* the pointer slot value into x1 through the two-window place */
        a64_ldr_x1_x29(e, (uint32_t)a64_slot_place(frame_base, nparams, st->local, fn, e->types,
                                                   e->types_len));
        /* str x0, [x1]: 11111001 00 imm12 00 Rn Rt — imm12 = 0 */
        aput(e, 0xF9000000u | (0u << 10) | (1u << 5) | 0u);
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_WHILE: {
        size_t top = e->len;
        if (emit_a64_expr(e, f, fn, st->expr, frame_base, nparams) != 0) {
            return -1;
        }
        /* the exit: continue while the condition holds — leave when it
         * is zero: cmp x0, xzr; b.eq out (the x86 je law) */
        a64_cmp(e, 0u, 31u);
        a64_bcond(e, f, A64_EQ);
        unsigned out_fix = f->n - 1u;
        if (emit_a64_stmts_range(e, f, fn, st->body_start, st->body_end, frame_base, nparams) !=
            0) {
            return -1;
        }
        /* b top */
        a64_b(e, f);
        a64_set_fixup(f, f->n - 1u, top);
        a64_set_fixup(f, out_fix, e->len);
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF: {
        if (emit_a64_expr(e, f, fn, st->expr, frame_base, nparams) != 0) {
            return -1;
        }
        /* b.eq skip (the condition false skips the then) */
        a64_cmp(e, 0u, 31u);
        a64_bcond(e, f, A64_EQ);
        unsigned skip = f->n - 1u;
        if (emit_a64_stmts_range(e, f, fn, st->body_start, st->body_end, frame_base, nparams) !=
            0) {
            return -1;
        }
        if (st->else_start != st->else_end) {
            a64_b(e, f);
            unsigned after = f->n - 1u;
            a64_set_fixup(f, skip, e->len);
            if (emit_a64_stmts_range(e, f, fn, st->else_start, st->else_end, frame_base, nparams) !=
                0) {
                return -1;
            }
            a64_set_fixup(f, after, e->len);
        } else {
            a64_set_fixup(f, skip, e->len);
        }
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_STORE: {
        /* base[index] = value: the value into x2 (evaluated first), the
         * index popped x1, the base x0, strb w2, [x0, x1].
         * ROUND BX — THE WORD STORE: when the base slot's declared
         * POINTEE is a u64 kind (a pointer PARAM whose type is
         * uint64_t/size_t/int — the parse's param_is_ptr table),
         * the store writes the full u64:
         * str x2, [x0, x1, lsl 3]. A byte pointee (uint8_t and
         * the fixed widths — field_set's at[i]) keeps the
         * byte-store law. */
        int is_word_store = 0;
        if (st->base_is_param && st->base_local < PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS &&
            fn->param_is_ptr[st->base_local] != 0u) {
            is_word_store = 1;
        }
        if (st->expr2 != PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE) {
            if (emit_a64_expr(e, f, fn, st->expr2, frame_base, nparams) != 0) {
                return -1;
            }
        } else {
            a64_mov_imm(e, 0u, 0u);
        }
        a64_mov(e, 2u, 0u); /* x2 = the value */
        if (st->expr != PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE) {
            if (emit_a64_expr(e, f, fn, st->expr, frame_base, nparams) != 0) {
                return -1;
            }
        } else {
            a64_mov_imm(e, 0u, 0u);
        }
        /* the index sits in x0 (the expr left it there — no push):
         * mov x1, x0; the base loads from its two-window slot */
        a64_mov(e, 1u, 0u); /* x1 = the index */
        a64_ldr_x0_x29(e, (uint32_t)a64_slot_place(frame_base, nparams, st->base_local, fn,
                                                   e->types, e->types_len));
        if (is_word_store) {
            /* str x2, [x0, x1, lsl 3]: the register-offset store —
             * opc(00) 1 Rm option(011) S(1) 10 Rn Rt, the same
             * option field a64_ldr_reg spells (its 0x00600000
             * carries opc 01 + the register-offset bit; the store
             * keeps the bit, drops opc to 00: base 0xF8200800) */
            aput(e, 0xF8200800u | (1u << 16) | (3u << 13) | (1u << 12) | (0u << 5) | 2u);
        } else {
            a64_strb_reg(e); /* strb w2, [x0, x1] */
        }
        return 0;
    }
    case PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_EXPR: {
        /* expr; (round BX — the aarch64 arm grows the bare call):
         * evaluate, drop the answer — a bare call statement (the
         * door helpers answer status ints the unit trusts here).
         * The x86 arm's own law (STMT_EXPR, round 10) mirrored;
         * before BX the aarch64 switch refused the kind (the
         * subset's door bodies had not reached the arm yet). */
        if (emit_a64_expr(e, f, fn, st->expr, frame_base, nparams) != 0) {
            return -1;
        }
        return 0;
    }
    default:
        return -1;
    }
}

static int pymergetic_rxf_intrinsic_compiler_emit_aarch64(
    const pymergetic_rxf_intrinsic_compiler_function_t *fn,
    pymergetic_rxf_intrinsic_compiler_bridge_t bridge,
    const pymergetic_rxf_intrinsic_compiler_member_t *members, size_t members_len,
    const pymergetic_rxf_intrinsic_compiler_type_t *types, size_t types_len,
    pymergetic_rxf_intrinsic_compiler_emitted_t *out) {
    a64_t e;
    e.code = out->code;
    e.len = 0u;
    e.cap = sizeof(out->code);
    e.err = 0;
    e.bridge = bridge;
    e.members = members;
    e.members_len = members_len;
    e.types = types;
    e.types_len = types_len;
    e.slot_base = 0u; /* ROUND DS: the arm keeps the plain slots */
    a64_fixups_t f;
    f.n = 0u;
    f.err = 0;

    out->entry = 0u;

    /* the frame (the honest AAPCS64 law):
     *   stp x29, x30, [sp, #-room]!   — room = 16 + 8*(nparams+nlocals),
     *                                   rounded to 16 (sp stays aligned)
     *   mov x29, sp                   — the frame pointer pins the base
     *   str x<i>, [x29, #16 + 8*i]    — the params spill into the frame
     *   [x29, #16 + 8*(nparams+i)]   — the locals
     * The x29-relative addressing: no slot ever collides with the x29/x30
     * pair; the epilogue loads x30 back before ret. The expression stack
     * rides below the frame (pre/post-index str/ldr), leaving the slots
     * untouched. */
    unsigned nslots_frame = fn->nparams + fn->nlocals;
    unsigned room16 = 16u + 8u * nslots_frame;
    room16 = (room16 + 15u) & ~15u; /* AAPCS: sp 16-aligned at public edges */
    if (room16 / 8u > 504u) {       /* imm7 top: 63*8 = 504 */
        return -1;
    }
    /* stp x29, x30, [sp, #-room]! — pre-index: opc(10) V(0) 101 0100 11
     * imm7 Rt2(30) Rn(31) Rt(29); the imm7 counts 8-byte units */
    aput(&e, 0xA9800000u | (((room16 / 8u) & 0x7Fu) << 15) | (30u << 10) | (31u << 5) | 29u);
    /* mov x29, sp: ADD x29, sp, #0 — 0x910003FD */
    aput(&e, 0x910003FDu);
    /* the params spill: the args arrive in x0..x7 */
    for (unsigned i = 0; i < fn->nparams && i < 8u; ++i) {
        /* str x<i>, [x29, #16 + 8*i] — Rn = 29 rides bits 9..5 */
        aput(&e, 0xF9000000u | (((16u + 8u * i) / 8u) << 10) | (29u << 5) | (uint32_t)i);
    }
    /* the frame base: the slots sit above the pair, x29-relative */
    size_t frame_base = 16u;

    /* the statements */
    int returned = 0;
    unsigned i = 0u;
    while (i < fn->nstmts) {
        if (emit_a64_stmt(&e, &f, fn, i, frame_base, fn->nparams) != 0) {
            return -1;
        }
        if (fn->stmts[i].kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_RETURN) {
            returned = 1;
        }
        const pymergetic_rxf_intrinsic_compiler_stmt_t *st = &fn->stmts[i];
        if (st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_WHILE ||
            st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF) {
            unsigned next = i + 1u;
            if (st->body_end > next) {
                next = st->body_end;
            }
            if (st->kind == PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF && st->else_end > next) {
                next = st->else_end;
            }
            i = next;
        } else {
            ++i;
        }
    }
    if (!returned) {
        a64_mov_imm(&e, 0u, 0u);
    }
    /* the epilogue: the expression stack is empty here (every push met
     * its pop); sp points at the x29/x30 pair — ldp restores both and
     * pops the frame in one go, ret answers x0. */
    aput(&e, 0xA8C17BFDu); /* ldp x29, x30, [sp], #16 */
    aput(&e, 0xD65F03C0u); /* ret */

    if (e.err != 0 || f.err != 0) {
        return -1;
    }
    /* the fixups: the b.cond imm19 = (target - insn_addr)/4; the b imm26 */
    for (unsigned k = 0; k < f.n; ++k) {
        if (!f.items[k].has_target) {
            return -1;
        }
        /* the fixup's `at` names the byte AFTER the 4-byte instruction;
         * the instruction starts at at-4. The deltas may run backward
         * (the loop's b to its top): imm19/imm26 are signed. */
        size_t insn_at = f.items[k].at - 4u;
        int64_t delta = (int64_t)f.items[k].target - (int64_t)insn_at;
        if (delta % 4 != 0) {
            return -1;
        }
        int64_t off = delta / 4;
        /* b.cond (0x54...) or b (0x14...)? read the opcode */
        uint32_t op = (uint32_t)e.code[insn_at] | ((uint32_t)e.code[insn_at + 1u] << 8) |
                      ((uint32_t)e.code[insn_at + 2u] << 16) |
                      ((uint32_t)e.code[insn_at + 3u] << 24);
        if ((op & 0xFF000000u) == 0x54000000u) {
            /* b.cond: signed imm19 at bits 23..5 */
            if (off < -0x40000 || off > 0x3FFFF) {
                return -1;
            }
            uint32_t field = (uint32_t)(((uint64_t)off) & 0x7FFFFu);
            uint32_t patched = (op & 0xFF00001Fu) | (field << 5);
            e.code[insn_at] = (uint8_t)(patched & 0xFFu);
            e.code[insn_at + 1u] = (uint8_t)((patched >> 8) & 0xFFu);
            e.code[insn_at + 2u] = (uint8_t)((patched >> 16) & 0xFFu);
            e.code[insn_at + 3u] = (uint8_t)((patched >> 24) & 0xFFu);
        } else if ((op & 0xFC000000u) == 0x14000000u) {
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
        } else {
            return -1;
        }
    }
    out->code_len = e.len;
    out->nslots = fn->ncalls; /* the alias table the caller writes */
    return 0;
}

int pymergetic_rxf_intrinsic_compiler_emit_base(
    uint64_t emit_target, const pymergetic_rxf_intrinsic_compiler_function_t *fn,
    pymergetic_rxf_intrinsic_compiler_bridge_t bridge, unsigned slot_base,
    const pymergetic_rxf_intrinsic_compiler_member_t *members, size_t members_len,
    const pymergetic_rxf_intrinsic_compiler_type_t *types, size_t types_len,
    pymergetic_rxf_intrinsic_compiler_emitted_t *out) {
    /* S6: the dispatch reads the NAME's target — the caller
     * resolved it (emit_target_of_name here, emit_target_of_arch
     * in the band-side doors); the raw seed ids are never
     * compared. */
    if (emit_target == PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_WASM32) {
        return pymergetic_rxf_intrinsic_compiler_emit_wasm(fn, bridge, members, members_len, types,
                                                           types_len, out);
    }
    if (emit_target == PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_AARCH64) {
        return pymergetic_rxf_intrinsic_compiler_emit_aarch64(fn, bridge, members, members_len,
                                                              types, types_len, out);
    }
    if (emit_target != PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64) {
        return -1; /* the arch is not known (the name spelled a target the emit has none) */
    }
    emitter_t e;
    e.code = out->code;
    e.len = 0u;
    e.cap = sizeof(out->code);
    e.err = 0;
    e.bridge = bridge;
    e.members = members;
    e.members_len = members_len;
    e.types = types;
    e.types_len = types_len;
    e.slot_base = slot_base; /* ROUND DS: the bridge table's base */
    fixups_t f;
    f.n = 0u;
    f.err = 0;

    out->entry = 0u; /* the entry is the payload start (round 2) */

    /* the prologue: the frame with room for the locals AND the
     * parameter spills. Round 12c (the room round): a struct
     * local reserves its TYPE's registered size (the type table);
     * a plain value local holds 8. The frame room is the sum —
     * the locals' slots walk their own rooms apart, the member
     * offsets read inside the local's own room. The slot ADDRESS
     * helpers take the room stride into account (below). */
    {
        size_t room = 0u;
        for (unsigned i = 0u; i < fn->nlocals; ++i) {
            uint32_t r = fn->local_rooms[i];
            if (r == 0u) {
                /* the type decides: look it up in the table */
                if (fn->local_types[i][0] == '\0') {
                    return -1; /* a plain local must carry its 8 */
                }
                const char *tname = fn->local_types[i];
                int found = 0;
                for (size_t k = 0u; k < e.types_len; ++k) {
                    size_t j = 0u;
                    while (tname[j] != '\0' && e.types[k].name[j] != '\0' &&
                           tname[j] == e.types[k].name[j]) {
                        ++j;
                    }
                    if (tname[j] == '\0' && e.types[k].name[j] == '\0') {
                        r = e.types[k].size;
                        found = 1;
                        break;
                    }
                }
                if (!found || r == 0u) {
                    return -1; /* the Binary law: no registered size, no bytes */
                }
                room += r;
            } else {
                room += r;
            }
        }
        room += 8u * fn->nparams;                        /* the spills */
        emit_prologue(&e, (unsigned)((room + 7u) / 8u)); /* the slot count the helpers stride on */
    }
    for (unsigned i = 0; i < fn->nparams && i < 6u; ++i) {
        /* mov [rbp - disp], reg — the slot i at -8*(nlocals+i+1);
         * the disp32 law when the frame is deep (round 8: the
         * seat's 42 locals pushed the spill slots past disp8).
         * ROUND LX — THE R8/R9 SPILL: the fifth and sixth
         * argument registers (r8, r9 — ARG_REGS 8/9) are REX
         * registers: their mov needs the B-bit prefix (49 89)
         * and the low three modrm bits name the rbp base
         * (45/4d), never the 45|reg<<3 shape the low registers
         * ride. The doors before this round never took a fifth
         * argument, so the spill never exercised its last two
         * slots — band.write's six-argument ABI (the lay door)
         * is the first unit past the seam. */
        unsigned slot = fn->nlocals + i;
        unsigned disp = 8u * (slot + 1u);
        if (ARG_REGS[i] >= 8u) {
            /* the REX.R form: the source register is the r8/r9
             * half — REX 4C (W=1, R=1) plus the register's LOW
             * bits in the modrm reg field (r8: 45, r9: 4d — the
             * base bits stay 101, rbp; REX.B would turn the
             * base into an r8..r15 base, the segfault the first
             * cut laid) */
            if (disp <= 127u) {
                put(&e, 0x4cu);
                put(&e, 0x89u);
                put(&e, (uint8_t)(0x45u | ((ARG_REGS[i] - 8u) << 3u)));
                put(&e, (uint8_t)(256u - disp));
            } else {
                put(&e, 0x4cu);
                put(&e, 0x89u);
                put(&e, (uint8_t)(0x85u | ((ARG_REGS[i] - 8u) << 3u)));
                for (unsigned b = 0; b < 4u; ++b) {
                    put(&e, (uint8_t)((0u - disp) >> (8u * b)));
                }
            }
        } else if (disp <= 127u) {
            put(&e, 0x48u);
            put(&e, 0x89u);
            put(&e, (uint8_t)(0x45u | (ARG_REGS[i] << 3u)));
            put(&e, (uint8_t)(256u - disp));
        } else {
            put(&e, 0x48u);
            put(&e, 0x89u);
            put(&e, (uint8_t)(0x85u | (ARG_REGS[i] << 3u)));
            for (unsigned b = 0; b < 4u; ++b) {
                put(&e, (uint8_t)((0u - disp) >> (8u * b)));
            }
        }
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

/* the plain entry (the old signature): slot_base 0 — the emitted
 * bytes stay byte-identical for every existing caller (the alias
 * pairs the caller lays are the plain parse slots). */
int pymergetic_rxf_intrinsic_compiler_emit(
    uint64_t emit_target, const pymergetic_rxf_intrinsic_compiler_function_t *fn,
    pymergetic_rxf_intrinsic_compiler_bridge_t bridge,
    const pymergetic_rxf_intrinsic_compiler_member_t *members, size_t members_len,
    const pymergetic_rxf_intrinsic_compiler_type_t *types, size_t types_len,
    pymergetic_rxf_intrinsic_compiler_emitted_t *out) {
    return pymergetic_rxf_intrinsic_compiler_emit_base(emit_target, fn, bridge, 0u, members,
                                                       members_len, types, types_len, out);
}
