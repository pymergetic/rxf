/* pymergetic.rxf.intrinsic.compiler.link — write the code Impl
 * of a function: the source object, the alias table, the binary
 * pairs — the floor's own face on the band.
 *
 * The job (docs/specs/architecture/code.md — Compiler, the
 * program flow): "Write the Source and Header objects,
 * code.source.text on the Impl. For each architecture: write the
 * Binary, write the code.binary.count pair." The Impl's words
 * (object/caps/code.md — a function Impl of init):
 *
 *   type.face, type.impl, both inherit counters,
 *   version.impl.prev/next/bind, code.source.text → Source,
 *   code.alias.count → N pairs of (slot, Impl id),
 *   code.binary.count → N pairs of (arch id, binary id)
 *
 * The pair lists ride after the last word in bit order
 * (bit-map.md): the include ids, then the binary pairs, then
 * the alias pairs. Round 4 carries the source + alias + binary
 * triple (include lists are a later round — the headers ride the
 * same law when the floor compiles its own units).
 *
 * The bridge law (round 3): the emitted CALLs hold only slot
 * numbers. The alias table maps slots to Impls; link writes the
 * pairs so the band-side caller resolves them — code.md's "the
 * unit calls slot 0, 1, 2 …" made traceable on the band.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_COMPILER_LINK_H
#define PYMERGETIC_RXF_INTRINSIC_COMPILER_LINK_H

#include "pymergetic/rxf/intrinsic/compiler/__init__.h"
#include "pymergetic/rxf/intrinsic/compiler/emit.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the link answers: the Impl, the Source, the Binary */
typedef struct {
    uint64_t impl_id;    /* the Impl link wrote */
    size_t impl_off;     /* where it landed */
    uint64_t source_id;  /* the Source object */
    size_t source_off;   /* where it landed */
    uint64_t binary_id;  /* the Binary object */
    size_t binary_off;   /* where it landed */
    size_t entry;        /* code.binary.entry */
    size_t code_len;     /* the PIC bytes in the Binary's payload */
    unsigned nslots;     /* the alias table's size (slot -> impl id) */
} pymergetic_rxf_intrinsic_compiler_linked_t;

/* Link one function: parse + emit the unit text, write the
 * Source object (the text as payload), the Impl (identity, both
 * inherit counters, version.impl.prev/next/bind self-closed,
 * code.source.text → the Source, the alias pairs from the parse's
 * call table, code.binary.arch/entry/use.count, the binary pair
 * (arch id, binary id) after the last word in bit order), and
 * the Binary object (the PIC payload). Everything lands on fresh
 * space; the index pairs for the three objects ride the root's
 * table (the same law as edition.make).
 *
 * alias_impls: for every slot the parse named (in slot order),
 * the Impl id the slot points at — code.md's alias table: every
 * slot names exactly one Impl. nalias must equal the parse's call
 * count; 0 slots need no array.
 *
 * The version.impl.prev/next words self-close (round 4: the
 * edition ring insert is edition.make's job when the Face
 * already stands; link's Impl is the FIRST edition — prev/next
 * point at itself until the ring hangs it).
 *
 * Returns 0 on success; -1 when the text does not parse, the
 * arch is not known, a slot has no Impl, or the band lacks
 * room. */
int pymergetic_rxf_intrinsic_compiler_link(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t arch_id,
    const uint8_t *text, size_t text_len, const uint64_t *alias_impls, unsigned nalias,
    pymergetic_rxf_intrinsic_compiler_bridge_t bridge, pymergetic_rxf_intrinsic_compiler_linked_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::compiler {
using linked_t = pymergetic_rxf_intrinsic_compiler_linked_t;

static inline int link(uint8_t *band, size_t band_len, size_t &frontier, uint64_t arch_id,
                        const uint8_t *text, size_t text_len, const uint64_t *alias_impls,
                        unsigned nalias, bridge_t bridge, linked_t &out) {
    return pymergetic_rxf_intrinsic_compiler_link(band, band_len, &frontier, arch_id, text,
                                                  text_len, alias_impls, nalias, bridge, &out);
}
} /* namespace pymergetic::rxf::intrinsic::compiler */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_COMPILER_LINK_H */
