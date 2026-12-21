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
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_X86_64 40u
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_AARCH64 41u
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_WASM32 42u

/* the emit buffer: the PIC bytes and where the entry sits */
typedef struct {
    uint8_t code[256]; /* the payload bytes (round 1's functions are small) */
    size_t code_len;   /* how many bytes were emitted */
    size_t entry;      /* the entry offset into the payload (code.binary.entry) */
} pymergetic_rxf_intrinsic_compiler_emitted_t;

/* Emit the function for an arch. Returns 0 on success; -1 when
 * the arch is not one the emitter knows (round 1: x86_64) or the
 * tree does not fit the buffer. out answers the bytes. */
int pymergetic_rxf_intrinsic_compiler_emit(
    uint64_t arch_id, const pymergetic_rxf_intrinsic_compiler_function_t *fn,
    pymergetic_rxf_intrinsic_compiler_emitted_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::compiler {
using emitted_t = pymergetic_rxf_intrinsic_compiler_emitted_t;

inline constexpr uint64_t arch_x86_64 = PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_X86_64;
inline constexpr uint64_t arch_aarch64 = PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_AARCH64;
inline constexpr uint64_t arch_wasm32 = PYMERGETIC_RXF_INTRINSIC_COMPILER_ARCH_WASM32;

static inline int emit(uint64_t arch_id, const function_t &fn, emitted_t &out) {
    return pymergetic_rxf_intrinsic_compiler_emit(arch_id, &fn, &out);
}
} /* namespace pymergetic::rxf::intrinsic::compiler */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_H */
