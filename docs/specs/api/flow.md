# The `flow` cluster

The C face of the package pymergetic.rxf.intrinsic.flow
(docs/specs/architecture/module-layout.md): the composed-function runner of
docs/specs/architecture/flow.md. One door per file; this header holds the shared step
law. THE STEP STREAM (flow.md): a composed function's body is the payload of its Impl —
an array of fixed-width step records. Four kinds: call, branch, jump, return.
References are object ids; the continuation is an object; the runner is ONE intrinsic
(a run per call) and the steps are stackless.

## `pymergetic_rxf_intrinsic_flow_value_word`

```c
static inline int pymergetic_rxf_intrinsic_flow_value_word(const uint8_t *band, size_t band_len, uint64_t id, uint64_t *out_word)
```

read one payload word of the value object the id names. Returns 0 on success; -1 when
the id does not resolve or the payload is smaller than a word.

**Refusals.** Returns 0 on success; -1 when the id does not resolve or the payload is
smaller than a word.

## `pymergetic_rxf_intrinsic_flow_value_word_write`

```c
static inline int pymergetic_rxf_intrinsic_flow_value_word_write(uint8_t *band, size_t band_len, uint64_t id, uint64_t v)
```

write one payload word into the value object the id names. Returns 0 on success; -1
when the id does not resolve or the payload is smaller than a word.

**Refusals.** Returns 0 on success; -1 when the id does not resolve or the payload is
smaller than a word.

## `pymergetic_rxf_intrinsic_flow_step_words`

```c
static inline size_t pymergetic_rxf_intrinsic_flow_step_words(const pymergetic_rxf_intrinsic_flow_step_t *s)
```

the words one step of each kind rides in the stream (the flat word array of the Impl
payload): call = 4 + argc, branch = 4, jump = 2, return = 1. The pc walks in words.

## `pymergetic_rxf_intrinsic_flow_step_t`

one step record: fixed-width (a call with argc arguments rides argc+4 words; the stream
is a flat word array and the runner walks it with the pc)

| member | says |
|---|---|
| `kind` | STEP_*: which of the four kinds this is |
| `target` | CALL: the Face id or slot |
| `cond` | BRANCH: the condition object id |
| `then_idx` | BRANCH |
| `else_idx` | BRANCH |
| `idx` | JUMP: the target pc |
| `argc` | CALL: how many arguments |
| `result` | CALL: where the answer lands |

## The constants of `pymergetic.rxf.intrinsic.flow`

| constant | value | says |
|---|---|---|
| `PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CALL` | `0u` | the step kinds (flow.md — the step stream) |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_BRANCH` | `1u` | call: bind a function, run it, store the answer. word 0: kind; word 1: the target (a Face id for a live bind or a slot index when the runner's alias table resolves it — the two binds of code.md's Run table at the step level); word 2: argc; words 3..3+argc-1: the argument object ids; word 3+argc: the result object id (the callee's answer lands there). |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_JUMP` | `2u` | branch: word 0: kind; word 1: the condition object id; word 2: then_idx; word 3: else_idx. The condition object's payload word answers 0 or non-0; the pc becomes then_idx or else_idx. |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_RETURN` | `3u` | jump: word 0: kind; word 1: idx. The pc becomes idx. |

## `pymergetic.rxf.intrinsic.flow.compose`

pymergetic.rxf.intrinsic.flow.compose — lay a composed function onto the band (flow.md
— the doors this needs). A composed function has no source and no binary (code.md —
Intrinsic and function: "a composed function carries none" of the code objects): its
body is the STEP STREAM in the payload of its Impl. This door lays the two objects:
Face — the name's carrier (version.face.current -> the Impl) Impl — version.impl.bind
-> the Face; the steps as payload The steps are caller-owned words (the translator
builds them); this door is the writer primitive of composition, the same law as
core.make for objects and compiler.link for intrinsics. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_flow_compose_make`

```c
int pymergetic_rxf_intrinsic_flow_compose_make(uint8_t *band, size_t band_len, size_t *io_frontier, const uint8_t *name, size_t name_len, const uint64_t *steps, size_t steps_words, pymergetic_rxf_intrinsic_flow_composed_t *out)
```

Lay a composed function: a Face (the name bytes ride as the object's name — find walks
them) and its first Impl, bound to the Face (version.impl.bind), current on the Face
(version.face.current), the step stream as the Impl's payload. The ids come from the
mint; the index upkeep is the caller's. Returns 0 on success; -1 when the band lacks
room.

**Refusals.** Returns 0 on success; -1 when the band lacks room.

### `pymergetic_rxf_intrinsic_flow_composed_t`

the answer: the two objects of the function

| member | says |
|---|---|
| `face_id` | the Face's id |
| `face_off` | where it landed |
| `impl_id` | the Impl's id |
| `impl_off` | where it landed |

**C++** — `pymergetic::rxf::intrinsic::flow::compose_make`:

```cpp
static inline int compose_make(uint8_t *band, size_t band_len, size_t &frontier, const uint8_t *name, size_t name_len, const uint64_t *steps, size_t steps_words, composed_t &out)
```

**Python** — `from pymergetic.rxf.intrinsic.flow import compose_make`.

## `pymergetic.rxf.intrinsic.flow.lower`

pymergetic.rxf.intrinsic.flow.lower — the read door of the rxf language: .rx text to
band objects (language.md — the lowering: "one loop, two doors, one truth on the
band"). THE FULL TOUR (round 16 — docs/samples/echo.rx, the whole sample; everything
outside REFUSES with a word naming the construct): """docstring lines""" a doc object
under the module (ONE object, MULTI-LINE: the docstring's lines join with '\n' —
embedded blank lines included; the printer writes them back between the same """ marks)
## note line a note object, unnamed, a child in bag order (language.md: # is
presentation, ## is an object) from PATH import n1, n2 an import object PER NAME: the
name rides the object's name, the resolved Face id rides type.face — referring, never a
copy. A path the band's tree does not hold refuses with REFUSE_NAME (the honest law:
the import IS the version requirement). The import NAME resolves through the tree's
LOWERCASE spelling (round 17 — the naming law: Option in text,
pymergetic.rxf.templates.option in the band). Round 16's net.slip note retires: the
round 17 sample no longer names net.slip; the door keeps refusing an unresolved import.
TYPE NAME = NUMBER a named value object under the module (type.face = the scalar's
Face, the number as the payload word) enum NAME: a type Face + its first Impl (the
naming law: lowercase band path); each member `NAME = NUMBER` lays a NAMED VALUE OBJECT
under the enum's Impl — enum members are value objects (language.md), the member
object's type.face = the enum's own Face (Dir.upstream resolves to the member object;
the value rides the payload word, the same law as a const) struct S: a type Face + its
first Impl (layout.width, layout.field.count + the field pairs) and one field object
per line (layout.offset, layout.ref.face, layout.ref.impl, layout.marker), children of
the Impl def [TYPE] NAME(TYPE p, ...) [recursion CLAUSE]: a function Face + its first
Impl whose payload IS the step stream (flow.md's format); the parameters, locals,
translator temporaries, the recursion value and the status object are value objects
under the Impl, in that bag order Fn<SIG> NAME = DEF_NAME a bare fn BINDING: a named
value object under the module whose payload word references the function's FACE id —
never an instantiation (Fn<> in a TYPE position still refuses; template instantiation
is the later round) u32 tmp = self.src a local declaration: field reads lower to
field.get call steps self.src = self.dst a field assignment: a field.get into a
translator temporary, a field.set self.a.b = EXPR a DOUBLE member path: the path
resolves through the fields — the base's field object names the member, the member's
own fields resolve the attribute; lower chains the field.get of the path's head, the
field.set of the tail if EXPR OP EXPR: branch steps (then / else indices) elif EXPR OP
EXPR: the BRANCH CHAIN: if/elif/else lowers to NESTED BRANCH steps — each elif is the
previous branch's else path; the chain's arms emit in source order, the else arm last
(print reconstructs the chain) else: the chain's last arm while EXPR OP EXPR: THE LOOP:
the exit IS a branch back (flow.md) — the stream spells the C compiler's shape: cond
steps, branch(cond, body, exit); the body; JUMP back to the condition. No new step
kind: BRANCH back + JUMP are the loop. refuse WORD a value.copy call step landing in
the status object, then RETURN — the refusal word is a named value object under the
module when the text does not define it return [EXPR] the answer word, then RETURN; a
NUMBER literal (0x00, 1500) is an inline word — the lowering lays a LITERAL VALUE
OBJECT under the def's Impl (a translator constant, unnamed in the frame bag) and
value.copies it (numbers in conditions lower the same way: `if p.length == 0:` reads
the field and compares against the literal object) return hop(a + 1, b) a CALL STEP to
another def of the module: the target = the callee's Face id (the live bind — flow.md),
the arguments are value objects of the def's frame; TAIL RECURSION rides the
continuation (the run's chain parks the caller's frame at the call, the callee's RETURN
resumes it — the machine stack never grows; the runner's continuation array IS the
chain's storage, one entry per live call, popped at the return — run.h) REFUSED (the
status word names the construct): unknown statements, unknown types, unknown names,
syntax errors, overflows of the fixed caps, a module without bag words, and room. ROUND
17 GREW THE SUBSET — class, template instantiation, the constructor call and the copy
builtin all LOWER now (the laws below); the honest refusals that remain name the shape
that spelled them. ROUND 17 — THE CLASS LAW: `class Name:` lays a type Face (the
lowercase name) + its first Impl carrying layout.width + layout.field.count + the field
pairs, and the Impl's type.face prefix names pymergetic.rxf.types.class (the seed's
catalog Face — what an object IS). The fields: markers (const 1 / static 2 / weak 4 on
layout.marker) and DEFAULTS (a `default.<field>` value object under the Impl holds the
declared word — the constructor-as-make data; a `none` default carries the none value
object's word). The width law: a scalar field rides its width, a class/struct-typed
field is a REFERENCE (an id word of 8 bytes — the reference law: a typed slot holds the
instance's id). A NESTED `class N:` lays a Face under the OUTER class's Impl (the tree
law), its Impl carrying the class pin too; methods (`def`) lay as def Faces under the
class Impl — the method's `self` types to the class Face and rides the argv bind like
every parameter. A nested `def` inside a def body pre-mints its Face (the id order) and
lays under the OUTER def's Impl. ROUND 17 — THE TEMPLATE LAW (language.md — the
template doors): `Option<Packet>` in a TYPE position (a field, a param) resolves
through the shared type resolver: the first use lays the INSTANTIATED type — a Face
named by the argument types (option<packet>, the lowercase spelling) whose Impl carries
the parameter type's Face id in layout.ref.face — the second use finds the SAME object
(same arguments, same object; the lowering's spelling table pins it). The import
pymergetic.rxf.templates resolves against the band's tree (the band-lays-it law: the
tour band carries the templates module with option/list stub Faces; the seed's
templates tree ships the same shape). `none` in an expression lowers as the none VALUE
OBJECT — a module child auto-laid on first use (the empty Option the genesis ships; its
word carries the high-bit marker, never an id). ROUND 17 — THE INSTANCE LAW (the
constructor-as-make): a constructor call `Type(args)` whose callee names a module type
lowers to an INSTANCE OBJECT — a value object under the def's Impl whose payload IS the
type's field defaults (the type.face prefix names the constructed type's Face) — plus
field.set steps writing the ARGS into the instance's fields at run time; the stream
speaks a HOLDER literal temp (its word IS the instance's id — the reference law), the
DECL's value.copy lands the id in the local. `copy(x)` — the copy BUILTIN — lowers to a
value.copy slot call (the shallow copy: the words copied, the refs shared). A METHOD
CALL `self.method(args)` lowers to a call step on the method's Face with the BASE as
the first argv word (self rides the argv bind — flow.md). A bare call line (an
expression statement) lowers its call and drops the answer. ROUND 17 — THE REFERENCE
CAP (run.h's law): a field typed to a class/struct holds the INSTANCE ID — the runner
caps every field read/write at 8 bytes (an id word); the type Impl's layout.width names
the INSTANCE's width, never the reference's. ROUND 17 — THE BLOCK NOTE (language.md —
the owner's law): `### <first line>` opens a block, a line of only `###` closes it; the
block lowers to ONE note object whose payload is the trimmed block text
(leading/trailing blank lines drop, the content's relative indentation stays as
written, a `##` line inside an open block is content — blocks never nest; an empty
block is an empty note). The print door spells the canonical form: opener, content
verbatim, closer. ROUND 17 — THE STRINGS/ARRAYS CUT (language.md — Open 4): the string
and array LITERALS stay out this round (the tour's arithmetic is u64 — an operator on a
non-word refuses). The PAYLOAD-SHAPE DECISION, settled for the implementation: a string
literal lowers to a value object whose payload IS the bytes (type.face = the string
Face of the seed's catalog), an array of T lowers to a payload of T-shaped words (the
width from T's layout.width); the arithmetic on them stays a later round's operator
work. THE OPERATOR SLOTS (language.md — the operator doors): the body's operators lower
to call steps whose target word carries the SLOT INDEX — the alias-table law answers it
(code.md: code.alias.count pairs of slot number and Impl id on the composed Impl; the
runner binds the door's Impl, picks its binary for the running arch and CALLS it —
round 15). The slot order is language.md's operator list: word.add 0 … value.copy 15. A
field step's argv names the base object and THE FIELD OBJECT (the offset rides the
field's layout.offset — resolved at translate time, referenced by id). THE ALIAS WIRING
(round 15): for every slot the stream uses, the lowering resolves the op cluster's door
through the band's tree — pymergetic.rxf.intrinsic.op.<door> — and lays the (slot, door
Impl id) pair on the composed function's Impl beside code.alias.count. The door Impls
are ordinary band citizens: the caller's tree carries them (the seed's op cluster, or
the test's wiring) with a binary for the running arch; a door the tree does not hold
refuses the lowering (REFUSE_NAME — a slot must name exactly one Impl). THE ID ORDER
(the writer's law): objects mint and lay in the same rising order — the source order. A
function's Impl id is reserved beside its Face (compose.make's reservation law) and
laid before its children; the children mint as the stream build needs them and lay in
mint order. The lowering is deterministic: the same band state and the same text lay
the same ids and offsets (round D's round-trip proof depends on it). THE RESERVED
NAMES: doc, recursion, status — the lowering's own convention objects; a text that
declares a local of these names refuses. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_flow_lower`

```c
int pymergetic_rxf_intrinsic_flow_lower(uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t module_id, const uint8_t *text, size_t text_len, pymergetic_rxf_intrinsic_flow_lowered_t *out)
```

Lower the .rx text onto the band: every construct of the subset above lays its objects
under the module the caller names (module_id — an object with tree.bag words; the file
has no module line, the place is the path). The ids mint in rising order from
band.world.mint; band.write lays onto fresh space at *io_frontier. The index pairs are
the caller's save (the same law as every writer round). The text's imports resolve
against the band's tree (core.find — the door refuses the first name the band does not
hold); the scalar type names resolve through the imported names; a struct name resolves
against the module's own children laid earlier in this text. Returns 0 with out->refuse
naming the construct when the text steps outside the subset (nothing is laid on a
refusal); -1 only on malformed arguments.

**Refusals.** Returns 0 with out->refuse naming the construct when the text steps
outside the subset (nothing is laid on a refusal); -1 only on malformed arguments.

### `pymergetic_rxf_intrinsic_flow_lowered_t`

the answer of a lowering

| member | says |
|---|---|
| `nobjects` | how many objects the lowering laid |
| `refuse` | 0: lowered; else the construct word above |
| `doc_id` | the module docstring object (0 when the text has none) |
| `struct_face_id` | the struct Face (0 when the text has none) |
| `struct_impl_id` | its Impl |
| `first_fn_face_id` | the first function Face (0 when none) |
| `first_fn_impl_id` | its Impl |
| `frontier` | the band frontier after laying |

### The constants of `pymergetic.rxf.intrinsic.flow.lower`

| constant | value | says |
|---|---|---|
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_ADD` | `0u` | a + b |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_SUB` | `1u` | a - b |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_MUL` | `2u` | a * b |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_DIV` | `3u` | a / b |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_MOD` | `4u` | a % b |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_LT` | `5u` | a < b |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_GT` | `6u` | a > b |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_LE` | `7u` | a <= b |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_GE` | `8u` | a >= b |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_EQ` | `9u` | a == b |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_NE` | `10u` | a != b |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_NOT` | `11u` | not a |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_WORD_NEG` | `12u` | -a |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_GET` | `13u` | the field word at a place |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_FIELD_SET` | `14u` | the word into a field's place |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_SLOT_VALUE_COPY` | `15u` | the shallow copy of a value object's word |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NONE` | `0u` | no refusal: the text lowered |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TEMPLATE` | `1u` | a template construct the subset carries not |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_CLASS` | `2u` | a class shape the subset carries not |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_WHILE` | `3u` | a loop shape the subset carries not |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ELIF` | `4u` | an elif shape the subset carries not |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ENUM` | `5u` | an enum shape the subset carries not |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_STMT` | `6u` | an unknown statement |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_TYPE` | `7u` | an unknown type |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_NAME` | `8u` | an unresolvable name (an import the tree does not hold) |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_SYNTAX` | `9u` | a syntax error |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_OVERFLOW` | `10u` | a fixed cap overflown |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_MODULE` | `11u` | a module without its bag words |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_REFUSE_ROOM` | `12u` | the band lacks room |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_RECURSION_NONE` | `0u` | `recursion none`: the graph never calls itself |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_RECURSION_TAIL` | `1u` | `recursion tail`: the self-call rides the continuation |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_LOWER_RECURSION_UNBOUNDED` | `0xFFFFFFFFFFFFFFFFu` | `recursion unbounded`: the declared bound is the word max |

**C++** — `pymergetic::rxf::intrinsic::flow::lower`:

```cpp
static inline int lower(uint8_t *band, size_t band_len, size_t &frontier, uint64_t module_id, const uint8_t *text, size_t text_len, lowered_t &out)
```

**Python** — `from pymergetic.rxf.intrinsic.flow import lower`.

## `pymergetic.rxf.intrinsic.flow.print`

pymergetic.rxf.intrinsic.flow.print — the print door of the rxf language: band objects
back to .rx text (language.md — the lowering: "one loop, two doors, one truth on the
band"). The mirror of lower: the same constructs, the same order. THE CANONICAL FORM
(the owner's law, settled): the printer emits ONE canonical spelling, documented here —
- indentation: 4 spaces per level - blank lines: one blank line BETWEEN top-level
constructs; none inside a def body or a struct's field list - construct order: the
module's bag order (the lay order) - docstrings: `"""…"""` on one line, right after the
head they document — multi-line docstrings print their embedded newlines inside the
same marks (one doc object, its lines joined) - notes: `## …` one per line, at their
bag place - imports: `from PATH import n1, n2` — one line per path - consts: `TYPE NAME
= NUMBER` - enums: `enum Name:` + the members ` name = value` (the member value objects
under the enum's Impl) - structs: `struct Name:` + the fields ` TYPE name` - defs: `def
[TYPE] NAME(params) [recursion WORD]:` + the statements - fn bindings: `Fn<RET(PARAMS)>
name = defname` (a named value object whose payload word names the function's Face id)
- statements: the while line (`while left OP right:`), the elif chain (`elif` arms
reconstructed from the nested branch steps), the numbers (the literal's word rides the
value object; the printer spells it decimal — the round trip holds on the OBJECTS) The
printer never reproduces a hand-written text's whitespace — presentation (whitespace,
blank lines, `#` comments) is the printer's choice (language.md: `#` vanishes in the
round trip). THE ROUND-TRIP LAW (the corrected proof, language.md): 1. THE STRONG PROOF
— objects: lower(print(O)) == O: the printed text, lowered again, lays the SAME objects
— same count, kinds, names, values, words, step streams. The exactness lives ON THE
BAND. 2. THE TEXT SIDE — print(lower(T)) is the CANONICAL spelling of T: equivalent,
never byte-identical to a hand-written sample. The object mirror asserts it:
lower(print(lower(T))) == lower(T). 3. THE PRINTER'S IDEMPOTENCE —
print(lower(print(O))) == print(O) AS TEXT, byte for byte: the printer versus itself.
THE REFUSED CONSTRUCTS: everything lower refuses, print refuses too — an object shape
outside the subset (a binary-carrying Impl, an unknown statement kind in a stream)
refuses with the word that names it. Naming (docs/specs/architecture/module-layout.md):
the file is the path — every name below carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_flow_print`

```c
int pymergetic_rxf_intrinsic_flow_print(const uint8_t *band, size_t band_len, uint64_t module_id, uint8_t *out_text, size_t out_len, pymergetic_rxf_intrinsic_flow_printed_t *out)
```

Print the module's laid objects back to .rx text (the canon-ical form above). module_id
names the module node whose bag the lowering filled; the text lands in out_text (room
for out_len bytes; the caller owns the buffer — the streaming law: the printer never
slurps, it writes what fits and refuses with REFUSE_ROOM when it does not). The
recursion clause prints when the def's recursion frame object carries a non-0 word;
`recursion none` prints when the word is the NONE constant. Returns 0 with out->refuse
naming the construct on a refusal (nothing is written); -1 on malformed arguments.

**Refusals.** Returns 0 with out->refuse naming the construct on a refusal (nothing is
written); -1 on malformed arguments.

### `pymergetic_rxf_intrinsic_flow_printed_t`

the answer of a print

| member | says |
|---|---|
| `refuse` | 0: printed; else the word above |
| `text_len` | how many bytes the text holds |

### The constants of `pymergetic.rxf.intrinsic.flow.print`

| constant | value | says |
|---|---|---|
| `PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_NONE` | `0u` | the refusal words of the door (mirroring lower's) |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_SHAPE` | `1u` | an object the subset does not carry |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_STREAM` | `2u` | an unknown step kind |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_PRINT_REFUSE_ROOM` | `3u` | the text does not fit |

**C++** — `pymergetic::rxf::intrinsic::flow::print`:

```cpp
static inline int print(const uint8_t *band, size_t band_len, uint64_t module_id, uint8_t *out_text, size_t out_len, printed_t &out)
```

**Python** — `from pymergetic.rxf.intrinsic.flow import print`.

## `pymergetic.rxf.intrinsic.flow.run`

pymergetic.rxf.intrinsic.flow.run — the runner loop (flow.md — the runner): ONE
intrinsic that walks a composed function's step stream. Machine code can only call
machine code; a composed function has none — this door is the floor's answer. The loop
is the step door in a circle. THE BIND LAW (code.md — Run; flow.md — The bind law: one
step 10| * kind, two resolutions). Round 12 keeps the answer_for parameter UNCHANGED
and resolves the LIVE BIND FIRST, inside the runner: a call target that resolves as a
composed Face (lookup -> version.face.current -> Impl -> payload IS the stream) runs
THROUGH the band, in the SAME runner call (flow.md: "no nesting of runners"); a target
that does not resolve live falls to the SLOT PATH, answered two ways: - ROUND 15, THE
OPERATOR SLOTS: the CURRENT Impl (the one whose stream the runner is walking) carries
code.alias. count pairs (slot, Impl id) — the alias-table law of code.md. The runner
reads the pair of the target slot, binds the door's Impl LIVE (version.face.current of
the Impl's bind names the door's current edition — a re-point changes the answer with
the bytes unchanged), picks the binary for the running arch from code.binary.count,
pins the Binary (code.use.count +1), CALLS the entry with the resolved words, unpins on
the way back. The operator argument doors take WORDS (word.add: a, b) or PLACES
(field.get: at, width — the body-split law of the op cluster): the runner resolves the
argument OBJECTS through the index pairs and the field objects' layout words, the
door's binary does the arithmetic. - the answer_for stand-in stays for the callers that
mix in NON-operator intrinsics (the tests' python answers, the doors not yet on the
band). THE SLOT-VS-FACE DISAMBIGUATION LAW (the fork the docs leave open, one reading
picked): a call target is a SLOT when the CURRENT Impl's alias table carries that slot
number; the live lookup refuses a slot word (a slot is a small number, the index pairs
never hold it — the pair table walks real ids), so the order is honest: live bind
first, then the alias pair of the target, then answer_for. A Face id that happens to
collide with a slot number cannot shadow: the alias pairs on the composed Impl are laid
for the slots ITS stream uses, and the stream's slot words are exactly the lowering's
operator slots (lower.h — the operator slots), never Face ids. THE ARGV BIND (round 16
— the composed call's argument law): a composed call's argv words name the CALLER'S
argument objects; the callee's parameters are the first N named frame objects under its
Impl (after the reserved recursion/status pair — lower.h's convention, hold.inst.count
carries N). The runner reads each argument object's payload word and writes it into the
callee's param frame object at the SAME position, at the moment of the live bind — the
caller's words cross the call through the band, never a machine register. TAIL
RECURSION (language.md — `recursion tail`): a self-call rides the SAME continuation
chain — every call parks one frame, every return pops it; the machine stack never
grows. The chain's depth cap (FLOW_MAX_CONTINUATIONS) is the honest limit a
tail-recursive graph respects by its declared bound. THE CONTINUATION (flow.md —
Continuation: composition parks, it does not recurse): a composed callee does not grow
a machine frame per call. THIS round keeps the continuation chain in the runner's own
frame: a fixed array of frames (caller stream, pc after the call, result id), pushed at
a composed call, popped at the return step. The law's letter — "the frame of the callee
is a continuation object, not a machine frame" — names the parkable shape a later round
lays on the band; the C array is that chain's storage this round, one entry per
composed call, refused when the depth passes FLOW_MAX_CONTINUATIONS (the honest cap: a
composed graph declaring `recursion none` never reaches it). ROUND P2B — THE
CONTINUATION POOL (flow.md — The continuation pool): the chain's frames are a POOL in
the run context, not a fresh mint per call — the push at a composed call TAKES a pooled
frame, the pop at the return GIVES it back, the next call takes the same storage again
(a frame below the pool's high-water mark is a reused frame). The depth cap keeps its
exact semantics and every answer stays byte-identical: the pool is a performance law,
never a semantics change. ROUND P2B — THE EXECUTABLE PAGE CACHE (flow.md — the runner;
run.c's header comment spells the premise): the operator jump's host half copies a
Binary's payload to an executable page; the run context CACHES those pages keyed by the
Binary id — a Binary's payload never changes while it stands, so a cached page holds
exactly the bytes the band names, and a re-point binds a different Binary (a different
id, a different page; the repoint proof passes through the cache). THE PIN LAW IS
UNTOUCHED: code.use.count +1 before the jump, -1 after, every call — the cache never
absorbs the pin. The pages die with the run: the run context is stack in the runner's
frame (the thread law) and every loop exit releases them — no page outlives the run.
THE ARCH OF THE RUN (round 15): the runner calls the door binaries for the arch the
caller names (arch 40, x86_64, this round; the band's arch objects are the later
wiring). The entry word of the Binary is an offset into its payload — the runner copies
the payload bytes to a fresh executable page, enters at the entry, and calls the SysV
signature u64(u64, u64, u64) the door binaries carry (emit.h — the emitted entry takes
its arguments in rdi, rsi, rdx). ROUND T1 — THE TIER: THE PROMOTION RECOGNITION. A
composed Impl may carry BOTH a step-stream payload AND a binary pair for the running
arch — the promotion driver's shape (flow.md — The tier): tier.code.word names it (caps
8 bit 2: 0 stream, 1 native, 2 auto — bit-map.md, commit dafc8a9). The live bind reads
that Impl: when the binary pair names the arch AND the tier word says 1 (native), the
runner does NOT walk the stream — it enters the promoted body through the operator
doors' own mechanics (pin, page, call, unpin): the same u64(band, band_len, impl_off,
arch_id, ctx) entry the tier emit lays (compiler/tier.h). THE FACE RESOLVES LIVE, THE
BODY IS NATIVE — the hybrid the bind law promises: a current move back to the stream
Impl (tier 0) walks the stream again on the very next call; the bytes of neither Impl
change. The body runs OUTSIDE the continuation pool (its own machine frame), so the
argv bind crosses first and the last word comes back in rax. ROUND T2 — THE PROMOTED
BODY CALLS COMPOSED CALLEES (flow.md — The tier): the emit's CALL steps no longer
refuse a Face-id target — every CALL steps back through the BRIDGE, the bridge reads
the target and forks: a slot 0..15 resolves through the CURRENT Impl's alias table
(T1's law), a Face id resolves through the LIVE BIND (version.face.current read EVERY
call — the re-point law holds through the promotion), binds the argv words through the
callee's param frames and runs the callee's own shape — a stream edition through the
runner's own loop, a promoted edition through the native entry. THE BRIDGE-PER-CALL
COST IS THE HONEST FLOOR (the perf record's T2 row): a composed callee pays one C hop
more than a slot callee; the answers stay byte-identical through any re-point of the
callee, in both directions. ROUND DS — THE DOOR SHAPE: the third callee shape. After
the Face -> current-Impl hop, an Impl that carries a binary pair, NO tier word (not the
native edition) and code.door.argv set (caps 8 bit 4) is a DOOR: the runner calls the
door's OWN C ABI, driven by the four shape words on the Impl (bit-map.md — The door
shape): - code.door.argv: how many CALL-argv words cross as value words, positionally
into rdx, rcx, r8, r9 — rdi/rsi are ALWAYS the band and its length, the runner's own; -
code.door.scratch: 0 a fixed ONE-word scratch out-pointer rides the register after the
value words; a nonzero value names the 1-based argv position holding the ELEMENT COUNT
(the runner answers a stack buffer, capped 16 words); - code.door.inout: the 1-based
argv position whose value word is written BACK after the call (0 none); -
code.door.answer: 0 the door's rax lands in the CALL's result object; 1 Scratch[0]
lands there and a nonzero rax REFUSES the call (the same refusal any refused hop
answers). The pin law holds (use.count +1/-1 around the jump, the operator doors' own
mechanics); the runner IS the caller — no bridge for this hop. The door binary's
INTERNAL calls still ride the baked bridge (the seat's service). The tier bridge's
composed fork mirrors the recognition, so a promoted caller also resolves doors. The
answer_for stand-in stays for the doors whose shapes are not on the band (a stream
callee that needs it keeps the old path). ROUND T1 — THE HEAT: every run_of of a
COMPOSED body counts — code.use.count +1 on the stream Impl at the run's start,
MONOTONIC, never unpinned (the +1/-1 pin pair is the BINARY's holder count; this word
is the RUN count — the heat signal the promotion driver reads, use.md's word under the
tier's policy). A use.count word ABSENT means no heat is counted (bands whose composed
Impls carry no word keep their answers; the promote door refuses them). Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_flow_promote`

```c
int pymergetic_rxf_intrinsic_flow_promote(uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t face_id, uint64_t arch_id, pymergetic_rxf_intrinsic_flow_promoted_t *out)
```

ROUND T2 — THE PROMOTION DRIVER (flow.md — The tier): run the tier's whole law for one
Face: read the current Impl, refuse when it is not a hot composed body (code.use.count
>= the threshold — AUTO NEVER BYPASSES HEAT — a step-stream payload, no binary yet,
tier word not 1: the word names who may pull the trigger, 0/absent the stream, 2 AUTO —
the driver's pass may fire without an explicit caller's intent, 1 the already-native
mark the driver never re-promotes); refuse an arch the stream-emit does not lay
(x86_64, aarch64 and wasm32 — T3 grew the second back end, W3 the third: the wasm arm's
Binary payload is a WASM module, the cuts the module arm carries are flow.md's own);
emit the stream to the arch's bytes (compiler/tier.h — the arch fork, the step chain as
native dispatch); lay a Binary carrying the bytes; edition.make a new Impl (pair list:
the binary pair, tier word 1, use.count 0 — the stream Impl keeps its bytes); move
version.face. current. The NEXT run enters the promoted body; the answers stay
byte-identical. Returns 0 on success; -1 on any refused hop (not hot, no stream,
already promoted, the arch has no stream-emit back end, the band lacks room).

**Refusals.** Returns 0 on success; -1 on any refused hop (not hot, no stream, already
promoted, the arch has no stream-emit back end, the band lacks room).

### `pymergetic_rxf_intrinsic_flow_run`

```c
int pymergetic_rxf_intrinsic_flow_run(uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words, uint64_t(*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx), void *ctx, size_t max_steps, pymergetic_rxf_intrinsic_flow_ran_t *out)
```

Run the stream from pc 0. The bind order (the law above): a call target that resolves
as a composed Face runs THROUGH the band (the continuation chain carries the caller's
frame); a target the CURRENT Impl's alias table carries as a slot runs through the
OPERATOR DOOR'S BINARY (bind live, pin, call, unpin — code.md's four steps, the arch
the caller names); anything else falls to answer_for — the caller's stand-in for the
intrinsics not yet on the band. answer_for NULL names a pure composition: an unresolved
target refuses the run. A step cap (max_steps) keeps a malformed stream from spinning
forever. Returns 0 on success; -1 on a malformed step, a missing object, the cap or the
continuation depth.

**Refusals.** Returns 0 on success; -1 on a malformed step, a missing object, the cap
or the continuation depth.

### `pymergetic_rxf_intrinsic_flow_run_arch`

```c
int pymergetic_rxf_intrinsic_flow_run_arch(uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words, uint64_t(*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx), void *ctx, size_t max_steps, uint64_t arch_id, pymergetic_rxf_intrinsic_flow_ran_t *out)
```

Run the stream for a named arch — the operator-door bind of the law above (round 15):
the slot targets call their door's binary for this arch. Same law, same answers, same
refusals as pymergetic_rxf_intrinsic_flow_run.

### `pymergetic_rxf_intrinsic_flow_run_of`

```c
int pymergetic_rxf_intrinsic_flow_run_of(uint8_t *band, size_t band_len, uint64_t impl_id, uint64_t(*answer_for)(uint64_t target, const uint64_t *args, unsigned argc, void *ctx), void *ctx, size_t max_steps, uint64_t arch_id, pymergetic_rxf_intrinsic_flow_ran_t *out)
```

Run a lowered function FROM THE BAND (round 15 — the whole program door): the Impl's
payload IS the stream, its alias table IS the top-level table — the slot calls resolve
through the operator doors for the arch the caller names, a target that names a DOOR
Face resolves through the runner's own door path (round DS — the shape words on the
door's Impl), the non-operator, non-door targets fall to answer_for. This is the door a
lowered .rx module runs through: no stand-in, the whole thing on the band. Returns 0 on
success; -1 on a malformed Impl, a refused hop, the cap or the depth.

**Refusals.** Returns 0 on success; -1 on a malformed Impl, a refused hop, the cap or
the depth.

### `pymergetic_rxf_intrinsic_flow_promoted_t`

the answer of a promotion: the pieces the driver laid

| member | says |
|---|---|
| `impl_id` | the new native Impl's id |
| `impl_off` | where it landed |
| `binary_id` | the Binary the emit produced |
| `binary_off` | where it landed |
| `frontier` | the band's frontier after the lay |

### `pymergetic_rxf_intrinsic_flow_ran_t`

the answer of a run

| member | says |
|---|---|
| `steps_run` | how many steps executed |
| `ended` | 1 when the stream returned |
| `last_word` | the last result word that landed |

### The constants of `pymergetic.rxf.intrinsic.flow.run`

| constant | value | says |
|---|---|---|
| `PYMERGETIC_RXF_INTRINSIC_FLOW_MAX_CONTINUATIONS` | `32u` | the depth cap of the continuation chain: a composed function declaring `recursion none` (language.md) never grows past a few frames; the cap refuses a malformed or runaway graph — the same law as max_steps. |
| `PYMERGETIC_RXF_INTRINSIC_FLOW_PROMOTE_HEAT` | `1000u` | ROUND T1 — the promotion's heat threshold: the use.count a composed Impl must show before the promote door emits. The tour's fold runs ~1500 steps per call — a thousand runs is the honest "hot" (the same magnitude a JIT tier picks for its first tier; the number is a policy word, not a format law — the driver is the only reader). |

**C++** — `pymergetic::rxf::intrinsic::flow::promote`:

```cpp
static inline int promote(uint8_t *band, size_t band_len, size_t &frontier, uint64_t face_id, uint64_t arch_id, promoted_t &out)
```

**C++** — `pymergetic::rxf::intrinsic::flow::run`:

```cpp
static inline int run(uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words, uint64_t(*answer_for)(uint64_t, const uint64_t *, unsigned, void *), void *ctx, size_t max_steps, ran_t &out)
```

**C++** — `pymergetic::rxf::intrinsic::flow::run_arch`:

```cpp
static inline int run_arch(uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words, uint64_t(*answer_for)(uint64_t, const uint64_t *, unsigned, void *), void *ctx, size_t max_steps, uint64_t arch_id, ran_t &out)
```

**C++** — `pymergetic::rxf::intrinsic::flow::run_of`:

```cpp
static inline int run_of(uint8_t *band, size_t band_len, uint64_t impl_id, uint64_t(*answer_for)(uint64_t, const uint64_t *, unsigned, void *), void *ctx, size_t max_steps, uint64_t arch_id, ran_t &out)
```

**Python** — `from pymergetic.rxf.intrinsic.flow import promote, run, run_of`.

## `pymergetic.rxf.intrinsic.flow.step`

pymergetic.rxf.intrinsic.flow.step — execute exactly one step of a composed function's
stream (flow.md — the proof door: "a step at a time, every kind checkable"). The runner
vocabulary (flow.md): branch reads the condition object and moves the pc; call binds
and runs; jump moves; return loads the continuation. This door executes ONE step and
answers the next pc — the same reason every door exists: the band walks one object at a
time. flow.run is this door in a loop; proving the step is proving the loop's body. The
call step's target resolution is round 12's business (the live bind through
version.face.current needs the tree walk); THIS round's step door carries the resolved
pieces: the callee answer arrives as a word (the test's stand-in for a run intrinsic),
so the four kinds are provable without the whole bind machinery underneath. ROUND D6 —
THE STEP CACHE (the find_cached precedent): the door's CALL and BRANCH kinds resolve an
object id per step — index_lookup then the header walk, the same per-step cost the
runner's own context caches already took off ITS hot path (P1). A caller that steps a
stream in a loop (a debugger, a tracer, a proof harness — the door's own tests) pays
the walk again on every step; step_cached rides the CALLER'S cache the same law
find_cached rides: id -> offset -> layout, a plain array in the CALLER'S frame, no
statics (the thread law), the same answers, the same refusals. THE PREMISE the cache
stands on: the objects' places and headers are immutable while the caller holds no
writer lock (the format's own law — the writer lays fresh objects, never edits a
standing header); the PAYLOAD WORDS stay uncached (the CALL writes the result word, the
BRANCH reads the condition word — both read fresh through the remembered place). The
old door stays, ABI unchanged (the runner may switch when it proves safe). Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_flow_step_cache_init`

```c
void pymergetic_rxf_intrinsic_flow_step_cache_init(pymergetic_rxf_intrinsic_flow_step_cache_t *cache)
```

Zero the cache (a fresh stepping pass).

### `pymergetic_rxf_intrinsic_flow_step`

```c
int pymergetic_rxf_intrinsic_flow_step(uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words, size_t pc, uint64_t answer, pymergetic_rxf_intrinsic_flow_stepped_t *out)
```

Execute one step of the stream at pc (a word index into the Impl's payload): CALL: the
answer word (answer param) lands in the result object (the resolved callee's word — the
bind is the caller's business this round); pc walks 4 + argc BRANCH: the condition
object's payload word answers 0 or non-0; the pc becomes then_idx or else_idx JUMP: the
pc becomes idx RETURN: ended = 1; the pc names the stream end steps is the stream
(flow.step_words words); value_off answers a value object's payload word place through
the band walk. Returns 0 on success; -1 on a malformed step or a missing object.

**Refusals.** Returns 0 on success; -1 on a malformed step or a missing object.

### `pymergetic_rxf_intrinsic_flow_step_cached`

```c
int pymergetic_rxf_intrinsic_flow_step_cached(uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words, size_t pc, uint64_t answer, pymergetic_rxf_intrinsic_flow_step_cache_t *cache, pymergetic_rxf_intrinsic_flow_stepped_t *out)
```

ROUND D6 — the cache-aware step: the same law, the same answers, the same refusals as
pymergetic_rxf_intrinsic_flow_step — the id resolutions (the CALL's result object, the
BRANCH's condition object) consult the CALLER'S cache first; a miss walks the band and
fills a slot. A cache NULL names the plain door (the honest fallback). The payload
words stay fresh: the write and the read run through the remembered place, never a
remembered word.

### `pymergetic_rxf_intrinsic_flow_stepped_t`

the answer of one step

| member | says |
|---|---|
| `pc` | the next pc (in words); == end after return |
| `ended` | 1 when the step was a return (the stream ended) |
| `result` | CALL: the answer that landed in the result object |

### `pymergetic_rxf_intrinsic_flow_step_entry_t`

| member | says |
|---|---|
| `id` | the remembered object id (UINT64_MAX: unused) |
| `off` | its band offset |
| `payload_off` | its payload word's place: off + the layout's own answer |
| `has_payload` | 0 when the object carries no 8-byte payload (never a hit) |

### `pymergetic_rxf_intrinsic_flow_step_cache_t`

| member | says |
|---|---|
| `entries` | — |
| `cursor` | the round-robin hand (the oldest parts first) |

### The constants of `pymergetic.rxf.intrinsic.flow.step`

| constant | value | says |
|---|---|---|
| `PYMERGETIC_RXF_INTRINSIC_FLOW_STEP_CACHE` | `16u` | ROUND D6 — THE STEP CACHE'S ROOM (the caller holds it, one per stepping pass; zero it — step_cache_init does it — then hand the same struct to every step_cached call of the pass). |

**C++** — `pymergetic::rxf::intrinsic::flow::step`:

```cpp
static inline int step(uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words, size_t pc, uint64_t answer, stepped_t &out)
```

**C++** — `pymergetic::rxf::intrinsic::flow::step_cache_init`:

```cpp
static inline void step_cache_init(step_cache_t &cache)
```

**C++** — `pymergetic::rxf::intrinsic::flow::step_cached`:

```cpp
static inline int step_cached(uint8_t *band, size_t band_len, const uint64_t *steps, size_t steps_words, size_t pc, uint64_t answer, step_cache_t &cache, stepped_t &out)
```

**Python** — `from pymergetic.rxf.intrinsic.flow import step, step_cached`.

## `pymergetic.rxf.intrinsic.flow.value`

pymergetic.rxf.intrinsic.flow.value — box a u64 as an object: the literal door of
composition (flow.md — the doors this needs). A variable IS an object (code.md —
Intrinsic and function: "its variables are objects in the band"). This door makes the
smallest value object: identity.me, one payload word. Literals, call results, branch
conditions — they are all value objects; word_get/word_set reach the payload word
through the place arithmetic, no new word doors. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_flow_value_make`

```c
int pymergetic_rxf_intrinsic_flow_value_make(uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t v, pymergetic_rxf_intrinsic_flow_value_made_t *out)
```

Make a value object: mint the id, lay the object (identity.me, the u64 as the one-word
payload) on fresh space. The index upkeep (the mint table) is index.build/save's
business — the caller wires it the writer's way. Returns 0 on success; -1 when the band
lacks room.

**Refusals.** Returns 0 on success; -1 when the band lacks room.

### `pymergetic_rxf_intrinsic_flow_value_made_t`

the answer: where the value landed

| member | says |
|---|---|
| `id` | the minted id |
| `off` | the band offset |

**C++** — `pymergetic::rxf::intrinsic::flow::value_make`:

```cpp
static inline int value_make(uint8_t *band, size_t band_len, size_t &frontier, uint64_t v, value_made_t &out)
```

**Python** — `from pymergetic.rxf.intrinsic.flow import value_make`.

