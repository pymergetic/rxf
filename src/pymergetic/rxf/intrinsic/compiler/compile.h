/* pymergetic.rxf.intrinsic.compiler.compile — the one-shot:
 * sources + include list of an Impl → binaries for arch ids.
 *
 * The job (docs/specs/architecture/intrinsics.md — The
 * compiler; docs/specs/architecture/code.md — Compiler): the
 * compiler takes one architecture id, resolves that id to the
 * arch object, reads the name of that object, and builds the
 * Binary for that name (code.md: in the seed, id 40 is x86_64).
 * On the band alone: read the function Impl's code.source.text,
 * lex, parse, emit, lay the Binary, write the code.binary.count
 * pair on the Impl.
 *
 * Round 1 carries the band-side half: the source sits in a
 * Source object's payload, the Binary lands on fresh space
 * (band.write), the pair rewrites under the caller's lock.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_COMPILER_COMPILE_H
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_COMPILE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the compile answers: where the Binary landed and its entry */
typedef struct {
    size_t binary_off; /* where band.write laid the Binary */
    uint64_t binary_id; /* the id minted for it */
    size_t entry;       /* code.binary.entry of the Binary */
    size_t code_len;    /* how many PIC bytes the payload holds */
} pymergetic_rxf_intrinsic_compiler_compiled_t;

/* Compile the unit text for an arch and lay the Binary onto the
 * band: lex + parse + emit + make (the Binary object: identity,
 * code words, the PIC payload) + write.
 *
 * ROUND S6 — THE EMIT READS THE NAME (code.md — Compiler: "It
 * resolves that id to the arch object, reads the name of that
 * object, and builds the Binary for that name"): the arch id
 * resolves to its object (the flat identity walk), the object's
 * identity.name decides the emit branch (emit.c —
 * emit_target_of_arch, the ONE name mapping through
 * emit_target_of_name). A band whose arch objects carry SHIFTED
 * ids compiles the same — the name decides; an arch object with
 * no name refuses; an unknown name refuses ("the arch is not
 * known: <name>"). The Binary still stores the CALLER'S id in
 * code.binary.arch (code.md: "The Binary stores the same id in
 * code.binary.arch" — the band word is the id, the emit branch
 * is the name; the two laws do not collide). The mint/bag/index
 * upkeep is the caller's (the test wires it the writer's way).
 *
 * Returns 0 on success; -1 when the text does not parse, the
 * arch is not known, or the band lacks the room. */
int pymergetic_rxf_intrinsic_compiler_compile(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t arch_id,
    const uint8_t *text, size_t text_len, pymergetic_rxf_intrinsic_compiler_compiled_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::compiler {
using compiled_t = pymergetic_rxf_intrinsic_compiler_compiled_t;

static inline int compile(uint8_t *band, size_t band_len, size_t &frontier, uint64_t arch_id,
                          const uint8_t *text, size_t text_len, compiled_t &out) {
    return pymergetic_rxf_intrinsic_compiler_compile(band, band_len, &frontier, arch_id, text,
                                                     text_len, &out);
}
} /* namespace pymergetic::rxf::intrinsic::compiler */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_COMPILER_COMPILE_H */
