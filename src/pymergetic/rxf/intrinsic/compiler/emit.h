/* pymergetic.rxf.intrinsic.compiler.emit — the tree to PIC
 * bytes for one arch.
 *
 * The job (docs/specs/architecture/intrinsics.md — The
 * compiler): the third stage. The Binary stores PIC bytes
 * (docs/specs/architecture/code.md — Binary: "The bytes hold no
 * absolute address... Moving the object in the band leaves the
 * bytes unchanged"). Round 1 emits x86_64 machine code through
 * the SysV calling convention (the first 6 arguments in rdi,
 * rsi, rdx, rcx, r8, r9, the answer in rax); aarch64 and wasm32
 * are the cross-emit rounds to come. The entry is a relative
 * offset into the payload (code.binary.entry), so the bytes run
 * wherever the object sits.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_H
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_H

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the arch ids of the seed (code.md — Compiler: id 40 is
 * x86_64, 41 aarch64, 42 wasm32) */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_X86_64 40u   /* the SysV floor: rdi rsi rdx rcx r8 r9, the answer in rax */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_AARCH64 41u  /* the arm floor: the cross-emit round's target */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_WASM32 42u  /* the wasm floor: a module payload, the export names the entry */

/* the wasm32 emission: a WASM MODULE is the Binary's payload —
 * the PIC law of the wasm arch (code.md — Binary: "the bytes
 * hold no absolute address"; wasm enforces it by design: the
 * module is position-independent by construction, the linear
 * memory base is the runtime's). The emitted_t.code holds the
 * module bytes; the entry is 0 (the module's single exported
 * function IS the entry — the seat's wasm runtime resolves
 * the export, not a word in the payload).
 *
 * Round 5 carried the module envelope: type (i64 x params ->
 * i64), function, export "f", code. Round W2 grew the memory
 * section (one memory, min 1 page — the honest minimum) and
 * the byte shapes: the pointer doors' at[i] lowers to
 * i32.load8_u/i32.store8 on linear memory (a pointer is a u64
 * whose wasm meaning is an i32 offset), the memory rides the
 * export "mem" so the seat seeds and reads it. The node runtime
 * executes the proof. */
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_WASM_NAME 'f'  /* the wasm export the module names its single function */


/* the emit buffer: the PIC bytes and where the entry sits. The
 * slot count names how many distinct callees the unit calls —
 * the caller writes the alias table (code.alias.count pairs of
 * slot number and Impl id) on the Impl; the binary holds only
 * the slot numbers (code.md — the alias table). */
typedef struct {
    /* the payload bytes. Round 8: the seat (the floor's smallest
     * unit) emits past 512 — the scan's nested whiles fold eight
     * byte loads per window and the root validation walks the
     * whole header. 8192 holds the seat and the door bodies with
     * room; the binary's payload length field carries whatever
     * the unit needs. */
    uint8_t code[8192]; /* the emitted PIC bytes */
    size_t code_len;   /* how many bytes were emitted */
    size_t entry;      /* the entry offset into the payload (code.binary.entry) */
    unsigned nslots;   /* how many slots the unit calls */
} pymergetic_rxf_intrinsic_compiler_emitted_t;

/* the call bridge of the host seats: the emitted CALL loads the
 * slot number into rdi and the arguments into the SysV registers
 * and jumps here — the bridge (the test's dispatcher) resolves
 * the slot through the alias table and jumps to the target's
 * entry. The firmware seat resolves through the band itself
 * (core.call's law); the bridge is the host proof of the same
 * law: the binary holds no address, only the slot. */
typedef uint64_t (*pymergetic_rxf_intrinsic_compiler_bridge_t)(
    uint64_t slot, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6
);

/* A member-offset registration: the caller names where a field
 * sits (round 12b — the layout-aware emit). The unit text keeps
 * slot.field symbolic (round 10's law); the Binary law forbids
 * baking a guess, so the offset must be REGISTERED by the caller
 * — the seed/self-build reads the layout the way the header
 * walk spells it, the host tests register the struct's truth. */
typedef struct {
    const char *name; /* the field's spelling (the member table's) */
    uint32_t offset;  /* the byte offset inside the struct value */
} pymergetic_rxf_intrinsic_compiler_member_t;

/* A type-size registration (round 12c — the room round): the
 * caller names each typedef's SIZE. A struct local reserves its
 * type's room in the frame (a plain value local holds 8); the
 * member offsets then read inside the local's OWN room — the
 * slot-width boundary of round 12b dissolves: the frame grows
 * to the struct's honest size. The offsets are relative to the
 * local's room start. */
typedef struct {
    const char *name;  /* the typedef's spelling (the local_types table's) */
    uint32_t size;      /* the struct's size in bytes (8-aligned) */
} pymergetic_rxf_intrinsic_compiler_type_t;

/* Emit the function for an arch. The bridge carries the calls:
 * every CALL loads its slot and the arguments and enters the
 * bridge; the bridge answers the callee's result. A NULL bridge
 * refuses a unit that calls. members/members_len register the
 * field offsets of the unit's struct values (NULL refuses a
 * member-reading unit — round 10's default stays). Returns 0 on
 * success; -1 when the arch is not one the emitter knows, a call
 * has no bridge, a member has no registered offset, or the tree
 * does not fit the buffer. out answers the bytes and the slot
 * count (the alias table the caller writes on the Impl). */
int pymergetic_rxf_intrinsic_compiler_emit(
    uint64_t arch_id, const pymergetic_rxf_intrinsic_compiler_function_t *fn,
    pymergetic_rxf_intrinsic_compiler_bridge_t bridge,
    const pymergetic_rxf_intrinsic_compiler_member_t *members, size_t members_len,
    const pymergetic_rxf_intrinsic_compiler_type_t *types, size_t types_len,
    pymergetic_rxf_intrinsic_compiler_emitted_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::compiler {
using emitted_t = pymergetic_rxf_intrinsic_compiler_emitted_t;
using bridge_t = pymergetic_rxf_intrinsic_compiler_bridge_t;

inline constexpr uint64_t arch_x86_64 = PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_X86_64;
inline constexpr uint64_t arch_aarch64 = PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_AARCH64;
inline constexpr uint64_t arch_wasm32 = PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_WASM32;

static inline int emit(uint64_t arch_id, const function_t &fn, emitted_t &out) {
    return pymergetic_rxf_intrinsic_compiler_emit(arch_id, &fn, 0, nullptr, 0, nullptr, 0, &out);
}
} /* namespace pymergetic::rxf::intrinsic::compiler */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_H */
