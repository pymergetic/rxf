/* pymergetic.rxf.intrinsic.flow.lower — the read door of the
 * rxf language: .rx text to band objects (language.md — the
 * lowering: "one loop, two doors, one truth on the band").
 *
 * THE MVP SUBSET (the tour sample's echo_subset.rx — the brief's
 * cut, everything outside REFUSES with a word naming the
 * construct):
 *
 *   """docstring"""          a doc object under the module (one
 *                            line; multi-line docstrings refuse)
 *   ## note line             a note object, unnamed, a child in
 *                            bag order (language.md: # is
 *                            presentation, ## is an object)
 *   from PATH import n1, n2  an import object PER NAME: the name
 *                            rides the object's name, the
 *                            resolved Face id rides type.face —
 *                            referring, never a copy
 *   TYPE NAME = NUMBER       a named value object under the
 *                            module (type.face = the scalar's
 *                            Face, the number as the payload
 *                            word)
 *   struct S:                a type Face + its first Impl
 *                            (layout.width, layout.field.count
 *                            + the field pairs) and one field
 *                            object per line (layout.offset,
 *                            layout.ref.face, layout.ref.impl,
 *                            layout.marker), children of the
 *                            Impl
 *   def [TYPE] NAME(TYPE p, ...) [recursion CLAUSE]:
 *                            a function Face + its first Impl
 *                            whose payload IS the step stream
 *                            (flow.md's format); the parameters,
 *                            locals, translator temporaries, the
 *                            recursion value and the status
 *                            object are value objects under the
 *                            Impl, in that bag order
 *   u32 tmp = self.src       a local declaration: field reads
 *                            lower to field.get call steps
 *   self.src = self.dst      a field assignment: a field.get into
 *                            a translator temporary, a field.set
 *   if EXPR OP EXPR:         branch steps (then / else indices)
 *   refuse WORD              a value.copy call step landing in
 *                            the status object, then RETURN —
 *                            the refusal word is a named value
 *                            object under the module when the
 *                            text does not define it
 *   return [EXPR]            the answer word, then RETURN
 *
 * REFUSED (the status word names the construct): templates
 * (Option<List>), class, while, elif, enum, bare fn bindings,
 * unknown statements, unknown types, unknown names, syntax
 * errors, overflows of the fixed caps, a module without bag
 * words, and room.
 *
 * THE OPERATOR SLOTS (language.md — the operator doors): the
 * body's operators lower to call steps whose target word carries
 * the SLOT INDEX — the alias-table law answers it (code.md:
 * code.alias.count pairs of slot number and Impl id on the
 * composed Impl; the runner binds the door's Impl, picks its
 * binary for the running arch and CALLS it — round 15). The
 * slot order is language.md's operator list: word.add 0 …
 * value.copy 15. A field step's argv names the base object and
 * THE FIELD OBJECT (the offset rides the field's layout.offset —
 * resolved at translate time, referenced by id).
 *
 * THE ALIAS WIRING (round 15): for every slot the stream uses,
 * the lowering resolves the op cluster's door through the
 * band's tree — pymergetic.rxf.intrinsic.op.<door> — and lays
 * the (slot, door Impl id) pair on the composed function's
 * Impl beside code.alias.count. The door Impls are ordinary
 * band citizens: the caller's tree carries them (the seed's
 * op cluster, or the test's wiring) with a binary for the
 * running arch; a door the tree does not hold refuses the
 * lowering (REFUSE_NAME — a slot must name exactly one Impl).
 *
 * THE ID ORDER (the writer's law): objects mint and lay in the
 * same rising order — the source order. A function's Impl id is
 * reserved beside its Face (compose.make's reservation law) and
 * laid before its children; the children mint as the stream
 * build needs them and lay in mint order. The lowering is
 * deterministic: the same band state and the same text lay the
 * same ids and offsets (round D's round-trip proof depends on
 * it).
 *
 * THE RESERVED NAMES: doc, recursion, status — the lowering's
 * own convention objects; a text that declares a local of these
 * names refuses.
 *
 * Naming (docs/specs/architecture/module-layout.md): the file is
 * the path — every name below carries the prefix of this folder.
 */
#ifndef PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_H
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the operator slots (language.md — the operator doors; the
 * order is the list's) */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_ADD 0u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_SUB 1u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_MUL 2u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_DIV 3u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_MOD 4u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_LT 5u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_GT 6u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_LE 7u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_GE 8u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_EQ 9u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_NE 10u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_NOT 11u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_NEG 12u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET 13u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_SET 14u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY 15u

/* the refusal words of the door: the construct the text names
 * that the subset does not carry */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NONE 0u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TEMPLATE 1u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_CLASS 2u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_WHILE 3u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ELIF 4u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ENUM 5u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT 6u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE 7u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME 8u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX 9u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW 10u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_MODULE 11u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM 12u

/* the recursion clause words (language.md — the recursion
 * declaration): none 0, tail 1, unbounded the word max, N the
 * number itself */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_RECURSION_NONE 0u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_RECURSION_TAIL 1u
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_RECURSION_UNBOUNDED 0xFFFFFFFFFFFFFFFFu

/* the answer of a lowering */
typedef struct {
    uint64_t nobjects;        /* how many objects the lowering laid */
    uint64_t refuse;          /* 0: lowered; else the construct word above */
    uint64_t doc_id;          /* the module docstring object (0 when the text has none) */
    uint64_t struct_face_id;  /* the struct Face (0 when the text has none) */
    uint64_t struct_impl_id;  /* its Impl */
    uint64_t first_fn_face_id; /* the first function Face (0 when none) */
    uint64_t first_fn_impl_id; /* its Impl */
    size_t frontier;           /* the band frontier after laying */
} pymergetic_rxf_intrinsic_flow_lowered_t;

/* Lower the .rx text onto the band: every construct of the
 * subset above lays its objects under the module the caller
 * names (module_id — an object with tree.bag words; the file has
 * no module line, the place is the path). The ids mint in rising
 * order from band.world.mint; band.write lays onto fresh space
 * at *io_frontier. The index pairs are the caller's save (the
 * same law as every writer round).
 *
 * The text's imports resolve against the band's tree (core.find
 * — the door refuses the first name the band does not hold); the
 * scalar type names resolve through the imported names; a struct
 * name resolves against the module's own children laid earlier
 * in this text.
 *
 * Returns 0 with out->refuse naming the construct when the text
 * steps outside the subset (nothing is laid on a refusal);
 * -1 only on malformed arguments. */
int pymergetic_rxf_intrinsic_flow_lower(
    uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t module_id,
    const uint8_t *text, size_t text_len, pymergetic_rxf_intrinsic_flow_lowered_t *out
);

#ifdef __cplusplus
} /* extern "C" */

namespace pymergetic::rxf::intrinsic::flow {
using lowered_t = pymergetic_rxf_intrinsic_flow_lowered_t;

inline constexpr uint64_t slot_field_get = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET;
inline constexpr uint64_t slot_field_set = PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_SET;

static inline int lower(uint8_t *band, size_t band_len, size_t &frontier, uint64_t module_id,
                        const uint8_t *text, size_t text_len, lowered_t &out) {
    return pymergetic_rxf_intrinsic_flow_lower(
        band, band_len, &frontier, module_id, text, text_len, &out
    );
}
} /* namespace pymergetic::rxf::intrinsic::flow */
#endif /* __cplusplus */

#endif /* PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_H */
