/* pymergetic.rxf.intrinsic.flow.lower — the read door of the
 * rxf language: .rx text to band objects (language.md — the
 * lowering: "one loop, two doors, one truth on the band").
 *
 * THE FULL TOUR (round 16 — docs/samples/echo.rx, the whole
 * sample; everything outside REFUSES with a word naming the
 * construct):
 *
 *   """docstring lines"""    a doc object under the module (ONE
 *                            object, MULTI-LINE: the docstring's
 *                            lines join with '\n' — embedded
 *                            blank lines included; the printer
 *                            writes them back between the same
 *                            """ marks)
 *   ## note line             a note object, unnamed, a child in
 *                            bag order (language.md: # is
 *                            presentation, ## is an object)
 *   from PATH import n1, n2  an import object PER NAME: the name
 *                            rides the object's name, the
 *                            resolved Face id rides type.face —
 *                            referring, never a copy. A path
 *                            the band's tree does not hold
 *                            refuses with REFUSE_NAME (the honest
 *                            law: the import IS the version
 *                            requirement). The import NAME
 *                            resolves through the tree's
 *                            LOWERCASE spelling (round 17 — the
 *                            naming law: Option in text,
 *                            pymergetic.rxf.templates.option in
 *                            the band). Round 16's net.slip note
 *                            retires: the round 17 sample no
 *                            longer names net.slip; the door
 *                            keeps refusing an unresolved
 *                            import.
 *   TYPE NAME = NUMBER       a named value object under the
 *                            module (type.face = the scalar's
 *                            Face, the number as the payload
 *                            word)
 *   enum NAME:               a type Face + its first Impl (the
 *                            naming law: lowercase band path);
 *                            each member `NAME = NUMBER` lays a
 *                            NAMED VALUE OBJECT under the enum's
 *                            Impl — enum members are value
 *                            objects (language.md), the member
 *                            object's type.face = the enum's own
 *                            Face (Dir.upstream resolves to the
 *                            member object; the value rides the
 *                            payload word, the same law as a
 *                            const)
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
 *   Fn<SIG> NAME = DEF_NAME  a bare fn BINDING: a named value
 *                            object under the module whose
 *                            payload word references the
 *                            function's FACE id — never an
 *                            instantiation (Fn<> in a TYPE
 *                            position still refuses; template
 *                            instantiation is the later round)
 *   u32 tmp = self.src       a local declaration: field reads
 *                            lower to field.get call steps
 *   self.src = self.dst      a field assignment: a field.get into
 *                            a translator temporary, a field.set
 *   self.a.b = EXPR          a DOUBLE member path: the path
 *                            resolves through the fields — the
 *                            base's field object names the
 *                            member, the member's own fields
 *                            resolve the attribute; lower chains
 *                            the field.get of the path's head,
 *                            the field.set of the tail
 *   if EXPR OP EXPR:         branch steps (then / else indices)
 *   elif EXPR OP EXPR:       the BRANCH CHAIN: if/elif/else lowers
 *                            to NESTED BRANCH steps — each elif
 *                            is the previous branch's else path;
 *                            the chain's arms emit in source
 *                            order, the else arm last (print
 *                            reconstructs the chain)
 *   else:                    the chain's last arm
 *   while EXPR OP EXPR:      THE LOOP: the exit IS a branch back
 *                            (flow.md) — the stream spells the
 *                            C compiler's shape: cond steps,
 *                            branch(cond, body, exit); the body;
 *                            JUMP back to the condition. No new
 *                            step kind: BRANCH back + JUMP are
 *                            the loop.
 *   refuse WORD              a value.copy call step landing in
 *                            the status object, then RETURN —
 *                            the refusal word is a named value
 *                            object under the module when the
 *                            text does not define it
 *   return [EXPR]            the answer word, then RETURN; a
 *                            NUMBER literal (0x00, 1500) is an
 *                            inline word — the lowering lays a
 *                            LITERAL VALUE OBJECT under the def's
 *                            Impl (a translator constant, unnamed
 *                            in the frame bag) and value.copies
 *                            it (numbers in conditions lower the
 *                            same way: `if p.length == 0:` reads
 *                            the field and compares against the
 *                            literal object)
 *   return hop(a + 1, b)     a CALL STEP to another def of the
 *                            module: the target = the callee's
 *                            Face id (the live bind — flow.md),
 *                            the arguments are value objects of
 *                            the def's frame; TAIL RECURSION
 *                            rides the continuation (the run's
 *                            chain parks the caller's frame at
 *                            the call, the callee's RETURN
 *                            resumes it — the machine stack never
 *                            grows; the runner's continuation
 *                            array IS the chain's storage, one
 *                            entry per live call, popped at the
 *                            return — run.h)
 *
 * REFUSED (the status word names the construct): unknown
 * statements, unknown types, unknown names, syntax errors,
 * overflows of the fixed caps, a module without bag words, and
 * room. ROUND 17 GREW THE SUBSET — class, template
 * instantiation, the constructor call and the copy builtin all
 * LOWER now (the laws below); the honest refusals that remain
 * name the shape that spelled them.
 *
 * ROUND 17 — THE CLASS LAW: `class Name:` lays a type Face (the
 * lowercase name) + its first Impl carrying layout.width +
 * layout.field.count + the field pairs, and the Impl's
 * type.face prefix names pymergetic.rxf.types.class (the seed's
 * catalog Face — what an object IS). The fields: markers
 * (const 1 / static 2 / weak 4 on layout.marker) and DEFAULTS
 * (a `default.<field>` value object under the Impl holds the
 * declared word — the constructor-as-make data; a `none`
 * default carries the none value object's word). The width law:
 * a scalar field rides its width, a class/struct-typed field is
 * a REFERENCE (an id word of 8 bytes — the reference law: a
 * typed slot holds the instance's id). A NESTED `class N:` lays
 * a Face under the OUTER class's Impl (the tree law), its Impl
 * carrying the class pin too; methods (`def`) lay as def Faces
 * under the class Impl — the method's `self` types to the class
 * Face and rides the argv bind like every parameter. A nested
 * `def` inside a def body pre-mints its Face (the id order)
 * and lays under the OUTER def's Impl.
 *
 * ROUND 17 — THE TEMPLATE LAW (language.md — the template
 * doors): `Option<Packet>` in a TYPE position (a field, a param)
 * resolves through the shared type resolver: the first use lays
 * the INSTANTIATED type — a Face named by the argument types
 * (option<packet>, the lowercase spelling) whose Impl carries
 * the parameter type's Face id in layout.ref.face — the second
 * use finds the SAME object (same arguments, same object; the
 * lowering's spelling table pins it). The import
 * pymergetic.rxf.templates resolves against the band's tree
 * (the band-lays-it law: the tour band carries the templates
 * module with option/list stub Faces; the seed's templates tree
 * ships the same shape). `none` in an expression lowers as the
 * none VALUE OBJECT — a module child auto-laid on first use
 * (the empty Option the genesis ships; its word carries the
 * high-bit marker, never an id).
 *
 * ROUND 17 — THE INSTANCE LAW (the constructor-as-make): a
 * constructor call `Type(args)` whose callee names a module
 * type lowers to an INSTANCE OBJECT — a value object under the
 * def's Impl whose payload IS the type's field defaults (the
 * type.face prefix names the constructed type's Face) — plus
 * field.set steps writing the ARGS into the instance's fields
 * at run time; the stream speaks a HOLDER literal temp (its
 * word IS the instance's id — the reference law), the DECL's
 * value.copy lands the id in the local. `copy(x)` — the copy
 * BUILTIN — lowers to a value.copy slot call (the shallow
 * copy: the words copied, the refs shared). A METHOD CALL
 * `self.method(args)` lowers to a call step on the method's
 * Face with the BASE as the first argv word (self rides the
 * argv bind — flow.md). A bare call line (an expression
 * statement) lowers its call and drops the answer.
 *
 * ROUND 17 — THE REFERENCE CAP (run.h's law): a field typed to
 * a class/struct holds the INSTANCE ID — the runner caps every
 * field read/write at 8 bytes (an id word); the type Impl's
 * layout.width names the INSTANCE's width, never the
 * reference's.
 *
 * ROUND 17 — THE BLOCK NOTE (language.md — the owner's law):
 * `### <first line>` opens a block, a line of only `###`
 * closes it; the block lowers to ONE note object whose payload
 * is the trimmed block text (leading/trailing blank lines
 * drop, the content's relative indentation stays as written, a
 * `##` line inside an open block is content — blocks never
 * nest; an empty block is an empty note). The print door
 * spells the canonical form: opener, content verbatim, closer.
 *
 * ROUND 17 — THE STRINGS/ARRAYS CUT (language.md — Open 4):
 * the string and array LITERALS stay out this round (the tour's
 * arithmetic is u64 — an operator on a non-word refuses). The
 * PAYLOAD-SHAPE DECISION, settled for the implementation: a
 * string literal lowers to a value object whose payload IS the
 * bytes (type.face = the string Face of the seed's catalog),
 * an array of T lowers to a payload of T-shaped words (the
 * width from T's layout.width); the arithmetic on them stays a
 * later round's operator work.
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
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_ADD 0u    /* a + b */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_SUB 1u    /* a - b */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_MUL 2u    /* a * b */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_DIV 3u    /* a / b */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_MOD 4u    /* a % b */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_LT 5u     /* a < b */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_GT 6u     /* a > b */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_LE 7u     /* a <= b */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_GE 8u     /* a >= b */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_EQ 9u     /* a == b */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_NE 10u    /* a != b */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_NOT 11u   /* not a */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_NEG 12u   /* -a */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET 13u  /* the field word at a place */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_SET 14u  /* the word into a field's place */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY 15u /* the shallow copy of a value object's word */

/* the refusal words of the door: the construct the text names
 * that the subset does not carry */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NONE 0u     /* no refusal: the text lowered */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TEMPLATE 1u /* a template construct the subset carries not */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_CLASS 2u    /* a class shape the subset carries not */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_WHILE 3u    /* a loop shape the subset carries not */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ELIF 4u     /* an elif shape the subset carries not */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ENUM 5u     /* an enum shape the subset carries not */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT 6u     /* an unknown statement */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE 7u     /* an unknown type */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME 8u     /* an unresolvable name (an import the tree does not hold) */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX 9u   /* a syntax error */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW 10u /* a fixed cap overflown */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_MODULE 11u /* a module without its bag words */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM 12u   /* the band lacks room */

/* the recursion clause words (language.md — the recursion
 * declaration): none 0, tail 1, unbounded the word max, N the
 * number itself */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_RECURSION_NONE 0u                /* `recursion none`: the graph never calls itself */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_RECURSION_TAIL 1u                 /* `recursion tail`: the self-call rides the continuation */
#define PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_RECURSION_UNBOUNDED 0xFFFFFFFFFFFFFFFFu /* `recursion unbounded`: the declared bound is the word max */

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
