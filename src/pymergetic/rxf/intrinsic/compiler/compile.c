/* pymergetic.rxf.intrinsic.compiler.compile — the unit.
 *
 * The header is the ABI (compile.h); this unit includes it and
 * the doors it calls through their headers — lex, parse, emit
 * (the stages), make and write (the Binary lands as an object).
 */
#include "pymergetic/rxf/intrinsic/compiler/compile.h"

#include "pymergetic/rxf/intrinsic/band/write.h"
#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"
#include "pymergetic/rxf/intrinsic/compiler/parse.h"
#include "pymergetic/rxf/intrinsic/core/make.h"
#include "pymergetic/rxf/intrinsic/index/next.h"
#include "pymergetic/rxf/types/object.h"
#include <stddef.h>
#include <stdint.h>

int pymergetic_rxf_intrinsic_compiler_compile(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t arch_id,
    const uint8_t *text, size_t text_len, pymergetic_rxf_intrinsic_compiler_compiled_t *out
) {
    /* the stages (intrinsics.md: the floor offers its stages as
     * Faces so upgrades re-point one at a time) */
    pymergetic_rxf_intrinsic_compiler_function_t fn;
    if (pymergetic_rxf_intrinsic_compiler_parse(text, text_len, &fn) != 0) {
        return -1; /* the text does not parse */
    }
    /* ROUND S6 — THE EMIT READS THE NAME: the arch id resolves to
     * its object, the object's identity.name decides the emit
     * branch (code.md — Compiler). The seed's 40/41/42 are
     * mint answers, never the dispatch's truth; a band whose
     * arch objects carry shifted ids compiles the same. */
    uint8_t arch_name[64];
    size_t arch_name_len = 0u;
    int target = pymergetic_rxf_intrinsic_compiler_emit_target_of_arch(
        band, band_len, arch_id, arch_name, sizeof(arch_name), &arch_name_len
    );
    if (target < 0) {
        return -1; /* the arch id has no named object, or the arch
                      is not known: <name> (the resolver named it) */
    }
    pymergetic_rxf_intrinsic_compiler_emitted_t emitted;
    if (pymergetic_rxf_intrinsic_compiler_emit(
            (uint64_t)target, &fn, 0, 0, 0, 0, 0, &emitted
        )
        != 0) {
        return -1; /* the arch is not known (the name spelled a
                      target the emit has none), or the unit calls
                      and the band-side compile has no bridge yet
                      (the alias table resolves in a later round) */
    }

    /* the Binary object (code.md — Binary): identity.me (mint),
     * code.binary.arch (the same id the caller handed), code.
     * binary.entry (the offset of the entry in the payload),
     * code.use.count 0, code.edition.bind 0 (round 1 binds
     * nothing back), the PIC bytes as the payload */
    uint64_t binary_id = 0u;
    if (pymergetic_rxf_intrinsic_index_mint(band, band_len, &binary_id) != 0) {
        return -1;
    }
    pymergetic_rxf_intrinsic_core_make_t spec;
    unsigned w = 0u;
    pymergetic_rxf_intrinsic_core_make_len_t empty_len;
    empty_len.type_face = 0u;
    empty_len.type_impl = 0u;
    empty_len.face_is_set = 0u;
    empty_len.impl_is_set = 0u;
    empty_len.size_short = 0u;
    empty_len.size_long = 0u;
    empty_len.payload_short = 0u;
    empty_len.payload_long = 0u;
    empty_len.trash_short = 0u;
    empty_len.trash_long = 0u;
    empty_len.name_len_is_set = 0u;
    empty_len.payload = 0;
    empty_len.payload_bytes = 0u;
    empty_len.name = 0;
    empty_len.name_bytes = 0u;
    empty_len.trash_bytes = 0u;
    spec.len = empty_len;
    spec.words[w].caps_k = 2u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS2_IDENTITY_ME;
    spec.words[w].value = binary_id;
    ++w;
    spec.words[w].caps_k = 7u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ARCH;
    spec.words[w].value = arch_id;
    ++w;
    spec.words[w].caps_k = 7u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_BINARY_ENTRY;
    spec.words[w].value = (uint64_t)emitted.entry;
    ++w;
    spec.words[w].caps_k = 7u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_USE_COUNT;
    spec.words[w].value = 0u;
    ++w;
    spec.words[w].caps_k = 7u;
    spec.words[w].bit = PYMERGETIC_RXF_TYPES_OBJECT_CAPS7_EDITION_BIND;
    spec.words[w].value = 0u;
    ++w;
    spec.nwords = w;
    spec.pairs = 0;
    spec.pairs_bytes = 0u;
    spec.len.payload = emitted.code;
    spec.len.payload_bytes = emitted.code_len;
    if (emitted.code_len < 256u) {
        spec.len.payload_short = 1;
    } else {
        spec.len.payload_long = 1;
    }

    uint8_t obj[512];
    size_t obj_len = 0u;
    if (pymergetic_rxf_intrinsic_core_make_measure(&spec, &obj_len) != 0) {
        return -1;
    }
    if (obj_len > sizeof(obj)) {
        return -1;
    }
    if (pymergetic_rxf_intrinsic_core_make_write(&spec, obj, sizeof(obj)) != 0) {
        return -1;
    }
    size_t off = 0u;
    if (pymergetic_rxf_intrinsic_band_write(band, band_len, io_frontier, obj, obj_len, &off) != 0) {
        return -1; /* the room is missing */
    }
    out->binary_off = off;
    out->binary_id = binary_id;
    out->entry = emitted.entry;
    out->code_len = emitted.code_len;
    return 0;
}
