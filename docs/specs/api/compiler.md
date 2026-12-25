# The `compiler` cluster

pymergetic.rxf.intrinsic.compiler — the C face of the compiler. The cluster
(docs/specs/architecture/intrinsics.md — The compiler): compile, lex, parse, emit. The
compiler is code.md's compiler-as-intrinsic: it reads sources and writes new binaries.
Its parts are jobs of their own — the floor offers its stages as Faces so upgrades
re-point one at a time. This header is the package face: the shared shapes — the token
of the lexer, the tree and the statements of the parser — nothing here compiles into a
unit of its own. The language is the snippet C of the floor (intrinsics.md — The
canonical accessors: no libc, no builtins). Round 3 adds the call (code.md — the alias
table: the unit calls slots, never ids; every distinct callee name gets one slot, the
CALL nodes carry the slot index, the Impl's code.alias.count pairs (slot, Impl id) name
the targets — the binary holds only slot numbers) and the logic words a door body
speaks: && || ! over the comparisons, / % and the unary minus. Round 2 carried the
subset a real door body needs: uint64_t copy(uint64_t dst, uint64_t src, uint64_t n) {
uint64_t i = 0; while (i < n) { dst[i] = src[i]; i = i + 1; } return n; } — local
variables with assignment, while and if/else over the comparisons (== != < > <= >=),
byte loads and stores through `name[expr]` (a pointer is a u64), the arithmetic of
round 1 (+ - *) over parameters, locals and numbers, and return with or without a
value. Round 10 grows the subset to the struct shape of the real door bodies (see the
NODE_MEMBER law below for the honesty cut): typedef-name locals, member reads, the cast
to a door type and the bare call statement. Round BX grows the bitwise words the door
bodies speak: the value AND `a & b` (NODE_BIT_AND — precedence between cmp and &&), the
address-of-member `&slot.field` (NODE_ADDR_MEMBER — the registered offset rides the
address), and the word store through a pointer param whose pointee is a u64 kind
(`out_ids[i] = v`; a byte pointee keeps the byte-store law). Later rounds grow the
subset further; the emit for x86_64 is real machine code, aarch64 and wasm32 are the
cross-emit rounds to come. Naming (docs/specs/architecture/module-layout.md): the file
is the path — every name below carries the prefix of this folder.

## `pymergetic_rxf_intrinsic_compiler_token_t`

| member | says |
|---|---|
| `kind` | TOKEN_*: what it is |
| `text` | the spelling |
| `len` | the spelling length |
| `value` | TOKEN_NUMBER: the value |

## `pymergetic_rxf_intrinsic_compiler_node_t`

the expression node: `param` doubles as the base slot index of an INDEX_* node and the
SLOT index of a CALL node; `number` is the value of a NUMBER node. A CALL's children
are its argument expressions (post-order, left to right), its right the count.

| member | says |
|---|---|
| `kind` | NODE_*: what it is |
| `param` | NODE_PARAM / INDEX_*: the slot index |
| `number` | NODE_NUMBER: the value |
| `left` | the left child, NODE_NONE when a leaf |
| `right` | the right child, NODE_NONE when a leaf |

## `pymergetic_rxf_intrinsic_compiler_stmt_t`

the statement: what it says, with the expression roots and block ranges it needs. A
range [start, end) names statements of the same function array; an empty else is start
== end.

| member | says |
|---|---|
| `kind` | STMT_*: what it is |
| `expr` | the main expression root (cond/init/rhs/return/index) |
| `expr2` | STMT_STORE: the value expression root |
| `local` | DECL/ASSIGN: the local slot |
| `base_local` | STORE/INDEX: the base slot (a param or a local) |
| `base_is_param` | STORE: 1 when the base names a parameter |
| `body_start` | WHILE: the body; IF: the then branch |
| `body_end` | WHILE/IF: the block's end (exclusive): [start, end) |
| `else_start` | IF: the else branch (== else_end when none) |
| `else_end` | IF: the else block's end (exclusive); == else_start when the arm is empty |

## `pymergetic_rxf_intrinsic_compiler_function_t`

| member | says |
|---|---|
| `name` | the function name |
| `nparams` | how many parameters |
| `params` | the parameter spellings, slot order |
| `param_is_ptr` | 1 when the pointee is a u64 kind |
| `nlocals` | how many local slots |
| `locals` | the local spellings, slot order |
| `local_rooms` | each local's frame room in bytes (a plain local: 8) |
| `local_types` | each local's type spelling ("" for a plain u64 local) |
| `nstmts` | how many statements |
| `stmts` | the statement array |
| `nnodes` | how many tree nodes |
| `nodes` | the expression tree, post-order |
| `ncalls` | how many slots the unit calls |
| `calls` | the callee spelling of each slot |
| `nargs_all` | how many arg roots the table holds |
| `call_args` | the CALL nodes' argument roots, flat |
| `nmembers` | how many distinct field names the tree read |
| `members` | the distinct field spellings, index order |

## The constants of `pymergetic.rxf.intrinsic.compiler`

| constant | value | says |
|---|---|---|
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_END` | `0u` | the text is over |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_IDENT` | `1u` | a name: [A-Za-z_][A-Za-z0-9_]* |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_NUMBER` | `2u` | a decimal literal, the value in `value` |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_PUNCT` | `3u` | an operator or a bracket: + - * ( ) [ ] ; , etc. |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_KEYWORD` | `4u` | a word of the language: while if return uint64_t ... |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_TOKEN_MAX` | `64u` | the token: one lex step answers one of these |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_PARAMS` | `6u` | the SysV argument registers |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_LOCALS` | `64u` | round 8: the seat's validation walk |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_NODES` | `512u` | round 8: the seat's validation walk |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_STMTS` | `128u` | round 8: the seat carries 50+ statements |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_CALLS` | `8u` | the unit calls at most this many slots |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_MAX_MEMBERS` | `32u` | the member-name table's room: distinct field spellings a tree may record |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NONE` | `0xFFFFu` | the no-node mark: a leaf's children point here |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_NONE` | `0xFFFFu` | the no-statement mark: an empty else arm's end |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NUMBER` | `0u` | a literal: the value in `number` |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_PARAM` | `1u` | a parameter read: the slot index in `param` |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADD` | `2u` | a + b |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_SUB` | `3u` | a - b |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MUL` | `4u` | a * b |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_LT` | `5u` | a < b |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GT` | `6u` | a > b |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_LE` | `7u` | a <= b |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_GE` | `8u` | a >= b |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_EQ` | `9u` | a == b |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NE` | `10u` | a != b |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_INDEX_PARAM` | `11u` | param[expr]: a byte load |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_INDEX_LOCAL` | `12u` | local[expr]: a byte load |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_CALL` | `13u` | name(args): a slot call |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_AND` | `14u` | a && b |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_OR` | `15u` | a || b |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NOT` | `16u` | !a |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_DIV` | `17u` | a / b |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MOD` | `18u` | a % b |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_NEG` | `19u` | -a |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADDR` | `20u` | &param or &local |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_DEREF` | `21u` | *param or *local: a u64 load |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_MEMBER` | `22u` | slot.field: a value read |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_BIT_AND` | `23u` | a & b: the bitwise value AND |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_NODE_ADDR_MEMBER` | `24u` | &slot.field: the address |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_DECL` | `0u` | uint64_t x = e; |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_ASSIGN` | `1u` | x = e; |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_STORE` | `2u` | x[e] = v; — a byte store |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_WHILE` | `3u` | while (e) block |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_IF` | `4u` | if (e) block (else block)? |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_RETURN` | `5u` | return e?; |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_PSTORE` | `6u` | *IDENT = expr; |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_STMT_EXPR` | `7u` | expr; — the answer dropped |

## `pymergetic.rxf.intrinsic.compiler.compile`

pymergetic.rxf.intrinsic.compiler.compile — the one-shot: sources + include list of an
Impl → binaries for arch ids. The job (docs/specs/architecture/intrinsics.md — The
compiler; docs/specs/architecture/code.md — Compiler): the compiler takes one
architecture id, resolves that id to the arch object, reads the name of that object,
and builds the Binary for that name (code.md: in the seed, id 40 is x86_64). On the
band alone: read the function Impl's code.source.text, lex, parse, emit, lay the
Binary, write the code.binary.count pair on the Impl. Round 1 carries the band-side
half: the source sits in a Source object's payload, the Binary lands on fresh space
(band.write), the pair rewrites under the caller's lock. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/code`, {doc}`../architecture/intrinsics`,
{doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_compiler_compile`

```c
int pymergetic_rxf_intrinsic_compiler_compile(uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t arch_id, const uint8_t *text, size_t text_len, pymergetic_rxf_intrinsic_compiler_compiled_t *out)
```

Compile the unit text for an arch and lay the Binary onto the band: lex + parse + emit
+ make (the Binary object: identity, code words, the PIC payload) + write. ROUND S6 —
THE EMIT READS THE NAME (code.md — Compiler: "It resolves that id to the arch object,
reads the name of that object, and builds the Binary for that name"): the arch id
resolves to its object (the flat identity walk), the object's identity.name decides the
emit branch (emit.c — emit_target_of_arch, the ONE name mapping through
emit_target_of_name). A band whose arch objects carry SHIFTED ids compiles the same —
the name decides; an arch object with no name refuses; an unknown name refuses ("the
arch is not known: <name>"). The Binary still stores the CALLER'S id in
code.binary.arch (code.md: "The Binary stores the same id in code.binary.arch" — the
band word is the id, the emit branch is the name; the two laws do not collide). The
mint/bag/index upkeep is the caller's (the test wires it the writer's way). Returns 0
on success; -1 when the text does not parse, the arch is not known, or the band lacks
the room.

**Refusals.** Returns 0 on success; -1 when the text does not parse, the arch is not
known, or the band lacks the room.

### `pymergetic_rxf_intrinsic_compiler_compiled_t`

the compile answers: where the Binary landed and its entry

| member | says |
|---|---|
| `binary_off` | where band.write laid the Binary |
| `binary_id` | the id minted for it |
| `entry` | code.binary.entry of the Binary |
| `code_len` | how many PIC bytes the payload holds |

**C++** — `pymergetic::rxf::intrinsic::compiler::compile`:

```cpp
static inline int compile(uint8_t *band, size_t band_len, size_t &frontier, uint64_t arch_id, const uint8_t *text, size_t text_len, compiled_t &out)
```

**Python** — `from pymergetic.rxf.intrinsic.compiler import compile`.

## `pymergetic.rxf.intrinsic.compiler.emit`

pymergetic.rxf.intrinsic.compiler.emit — the tree to PIC bytes for one arch. The job
(docs/specs/architecture/intrinsics.md — The compiler): the third stage. The Binary
stores PIC bytes (docs/specs/architecture/code.md — Binary: "The bytes hold no absolute
address... Moving the object in the band leaves the bytes unchanged"). Round 1 emits
x86_64 machine code through the SysV calling convention (the first 6 arguments in rdi,
rsi, rdx, rcx, r8, r9, the answer in rax); aarch64 and wasm32 are the cross-emit rounds
to come. The entry is a relative offset into the payload (code.binary.entry), so the
bytes run wherever the object sits. Naming (docs/specs/architecture/module-layout.md):
the file is the path — every name below carries the prefix of this folder.

The law: {doc}`../architecture/code`, {doc}`../architecture/intrinsics`,
{doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_compiler_emit_target_of_name`

```c
int pymergetic_rxf_intrinsic_compiler_emit_target_of_name(const uint8_t *name, size_t name_len)
```

THE ONE NAME->BRANCH MAPPING (the law of S6): the emit's dispatch reads the target this
door answers for a name — x86_64, aarch64, wasm32 are the spellings the arch objects
carry as identity.name (code.md — Compiler). Every other name answers EMIT_TARGET_NONE:
the caller refuses with the name in the refusal. No other place in the tree may spell
this mapping.

### `pymergetic_rxf_intrinsic_compiler_emit_target_of_arch`

```c
int pymergetic_rxf_intrinsic_compiler_emit_target_of_arch(const uint8_t *band, size_t band_len, uint64_t arch_id, uint8_t *out_name, size_t out_name_cap, size_t *out_name_len)
```

ROUND S6 — THE ARCH-ID RESOLUTION (the band-side half of the law above): resolve an
arch id to its object's identity.name and answer the emit target that name spells. The
walk is the flat identity.me scan (setup.c's own — a doctored band with shifted ids
carries no index pairs to trust; a fresh band mid-build has none).
out_name/out_name_cap answer the object's name so a refused caller can name the word
(the unknown-name refusal); out_name_len answers its length. Returns the emit target
(EMIT_TARGET_*); -1 when the id is not in the band, the object carries no name, or the
name is not one the emit knows ("the arch is not known: <name>" — out_name carries the
word). The BAND BYTES this door reads never change (S6 moves C constants, never
format).

**Refusals.** Returns the emit target (EMIT_TARGET_*); -1 when the id is not in the
band, the object carries no name, or the name is not one the emit knows ("the arch is
not known: <name>" — out_name carries the word).

### `pymergetic_rxf_intrinsic_compiler_emit`

```c
int pymergetic_rxf_intrinsic_compiler_emit(uint64_t emit_target, const pymergetic_rxf_intrinsic_compiler_function_t *fn, pymergetic_rxf_intrinsic_compiler_bridge_t bridge, const pymergetic_rxf_intrinsic_compiler_member_t *members, size_t members_len, const pymergetic_rxf_intrinsic_compiler_type_t *types, size_t types_len, pymergetic_rxf_intrinsic_compiler_emitted_t *out)
```

Emit the function for an emit target (S6: the caller resolved the arch NAME —
emit_target_of_name answered the branch; the band-side doors resolve through emit.c's
emit_target_of_arch). The bridge carries the calls: every CALL loads its slot and the
arguments and enters the bridge; the bridge answers the callee's result. A NULL bridge
refuses a unit that calls. members/members_len register the field offsets of the unit's
struct values (NULL refuses a member-reading unit — round 10's default stays). Returns
0 on success; -1 when the target is NONE (the name the caller resolved is not one the
emitter knows — the refusal names the word), a call has no bridge, a member has no
registered offset, or the tree does not fit the buffer. out answers the bytes and the
slot count (the alias table the caller writes on the Impl).

**Refusals.** Returns 0 on success; -1 when the target is NONE (the name the caller
resolved is not one the emitter knows — the refusal names the word), a call has no
bridge, a member has no registered offset, or the tree does not fit the buffer. out
answers the bytes and the slot count (the alias table the caller writes on the Impl).

### `pymergetic_rxf_intrinsic_compiler_emit_base`

```c
int pymergetic_rxf_intrinsic_compiler_emit_base(uint64_t emit_target, const pymergetic_rxf_intrinsic_compiler_function_t *fn, pymergetic_rxf_intrinsic_compiler_bridge_t bridge, unsigned slot_base, const pymergetic_rxf_intrinsic_compiler_member_t *members, size_t members_len, const pymergetic_rxf_intrinsic_compiler_type_t *types, size_t types_len, pymergetic_rxf_intrinsic_compiler_emitted_t *out)
```

ROUND DS — THE SLOT-BASED EMIT: the same law as the entry above, with the BRIDGE
TABLE'S BASE spelled: the unit's CALL slots are baked as slot_base + the parse's index,
so several units share ONE bridge table (the python seat's one-holder law — mint_pool's
slots 0..2 stand beside the seat trampolines' 3..4 in one table; the emitted bytes
differ ONLY in the slot immediates). The alias pairs the caller lays on the Impl shift
the same way (the baked slot names the callee's Impl id).

### `pymergetic_rxf_intrinsic_compiler_emitted_t`

the emit buffer: the PIC bytes and where the entry sits. The slot count names how many
distinct callees the unit calls — the caller writes the alias table (code.alias.count
pairs of slot number and Impl id) on the Impl; the binary holds only the slot numbers
(code.md — the alias table).

| member | says |
|---|---|
| `code` | the emitted PIC bytes |
| `code_len` | how many bytes were emitted |
| `entry` | the entry offset into the payload (code.binary.entry) |
| `nslots` | how many slots the unit calls |

### `pymergetic_rxf_intrinsic_compiler_bridge_t`

the call bridge of the host seats: the emitted CALL loads the slot number into rdi and
the arguments into the SysV registers and jumps here — the bridge (the test's
dispatcher) resolves the slot through the alias table and jumps to the target's entry.
The firmware seat resolves through the band itself (core.call's law); the bridge is the
host proof of the same law: the binary holds no address, only the slot.

```c
typedef uint64_t(*pymergetic_rxf_intrinsic_compiler_bridge_t)(uint64_t slot, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6)
```

### `pymergetic_rxf_intrinsic_compiler_member_t`

A member-offset registration: the caller names where a field sits (round 12b — the
layout-aware emit). The unit text keeps slot.field symbolic (round 10's law); the
Binary law forbids baking a guess, so the offset must be REGISTERED by the caller — the
seed/self-build reads the layout the way the header walk spells it, the host tests
register the struct's truth.

| member | says |
|---|---|
| `name` | the field's spelling (the member table's) |
| `offset` | the byte offset inside the struct value |

### `pymergetic_rxf_intrinsic_compiler_type_t`

A type-size registration (round 12c — the room round): the caller names each typedef's
SIZE. A struct local reserves its type's room in the frame (a plain value local holds
8); the member offsets then read inside the local's OWN room — the slot-width boundary
of round 12b dissolves: the frame grows to the struct's honest size. The offsets are
relative to the local's room start.

| member | says |
|---|---|
| `name` | the typedef's spelling (the local_types table's) |
| `size` | the struct's size in bytes (8-aligned) |

### The constants of `pymergetic.rxf.intrinsic.compiler.emit`

| constant | value | says |
|---|---|---|
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_NONE` | `\` | ROUND S6 — THE EMIT READS THE NAME. code.md's own compiler law (code.md — Compiler: "It resolves that id to the arch object, reads the name of that object, and builds the Binary for that name"): the NAME is the identity, the id a seed-build detail. The emit's dispatch therefore branches on an abstract EMIT TARGET — never on a seed mint number — and the band-side doors resolve an arch id to its object's identity.name first (emit.c — emit_target_of_arch: the flat identity walk, the name read through the layout the way find.c spells it). A band whose arch objects carry SHIFTED ids still compiles — the name decides; an arch object with no name refuses; a name the emit does not know refuses (the refusal names the word — "the arch is not known: <name>"). |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_X86_64` | `\` | no target: the name did not resolve |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_AARCH64` | `\` | the SysV floor: rdi rsi rdx rcx r8 r9, the answer in rax |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_WASM32` | `\` | the arm floor: the cross-emit round's target |
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_WASM_NAME` | `\` | the wasm32 emission: a WASM MODULE is the Binary's payload — the PIC law of the wasm arch (code.md — Binary: "the bytes hold no absolute address"; wasm enforces it by design: the module is position-independent by construction, the linear memory base is the runtime's). The emitted_t.code holds the module bytes; the entry is 0 (the module's single exported function IS the entry — the seat's wasm runtime resolves the export, not a word in the payload). Round 5 carried the module envelope: type (i64 x params -> i64), function, export "f", code. Round W2 grew the memory section (one memory, min 1 page — the honest minimum) and the byte shapes: the pointer doors' at[i] lowers to i32.load8_u/i32.store8 on linear memory (a pointer is a u64 whose wasm meaning is an i32 offset), the memory rides the export "mem" so the seat seeds and reads it. The node runtime executes the proof. |

**C++** — `pymergetic::rxf::intrinsic::compiler::emit_target_of_name`:

```cpp
static inline int emit_target_of_name(const uint8_t *name, size_t name_len)
```

**C++** — `pymergetic::rxf::intrinsic::compiler::emit`:

```cpp
static inline int emit(uint64_t emit_target, const function_t &fn, emitted_t &out)
```

**Python** — `from pymergetic.rxf.intrinsic.compiler import emit, emit_target_aarch64,
emit_target_none, emit_target_of_name, emit_target_wasm32, emit_target_x86_64`.

## `pymergetic.rxf.intrinsic.compiler.lex`

pymergetic.rxf.intrinsic.compiler.lex — text to tokens. The job
(docs/specs/architecture/intrinsics.md — The compiler): the first stage. Streaming law
(intrinsics.md — Streaming): a cursor in, a token at a time — nothing slurps the whole
input. The lexer is a helper of the parse door and a Face of its own (upgrades re-point
one stage at a time). Naming (docs/specs/architecture/module-layout.md): the file is
the path — every name below carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_compiler_lex`

```c
int pymergetic_rxf_intrinsic_compiler_lex(pymergetic_rxf_intrinsic_compiler_lex_t *cursor, pymergetic_rxf_intrinsic_compiler_token_t *out)
```

Read the next token. Returns 0 on success; -1 on a malformed spelling (a token longer
than TOKEN_MAX). TOKEN_END answers the end of the text.

**Refusals.** Returns 0 on success; -1 on a malformed spelling (a token longer than
TOKEN_MAX).

### `pymergetic_rxf_intrinsic_compiler_lex_t`

The lex cursor: where the read stands. Start at pos 0; each step answers one token and
moves on.

| member | says |
|---|---|
| `text` | the source text |
| `text_len` | the source text's length in bytes |
| `pos` | the read cursor |

**C++** — `pymergetic::rxf::intrinsic::compiler::lex`:

```cpp
static inline int lex(lex_t &cursor, token_t &out)
```

**Python** — the binding of this package carries no name of this leaf.

## `pymergetic.rxf.intrinsic.compiler.link`

pymergetic.rxf.intrinsic.compiler.link — write the code Impl of a function: the source
object, the alias table, the binary pairs — the floor's own face on the band. The job
(docs/specs/architecture/code.md — Compiler, the program flow): "Write the Source and
Header objects, code.source.text on the Impl. For each architecture: write the Binary,
write the code.binary.count pair." The Impl's words (object/caps/code.md — a function
Impl of init): type.face, type.impl, both inherit counters,
version.impl.prev/next/bind, code.source.text → Source, code.alias.count → N pairs of
(slot, Impl id), code.binary.count → N pairs of (arch id, binary id) The pair lists
ride after the last word in bit order (bit-map.md): the include ids, then the binary
pairs, then the alias pairs. Round 4 carries the source + alias + binary triple
(include lists are a later round — the headers ride the same law when the floor
compiles its own units). The bridge law (round 3): the emitted CALLs hold only slot
numbers. The alias table maps slots to Impls; link writes the pairs so the band-side
caller resolves them — code.md's "the unit calls slot 0, 1, 2 …" made traceable on the
band. Naming (docs/specs/architecture/module-layout.md): the file is the path — every
name below carries the prefix of this folder.

The law: {doc}`../architecture/code`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_compiler_link`

```c
int pymergetic_rxf_intrinsic_compiler_link(uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t arch_id, const uint8_t *text, size_t text_len, const uint64_t *alias_impls, unsigned nalias, pymergetic_rxf_intrinsic_compiler_bridge_t bridge, pymergetic_rxf_intrinsic_compiler_linked_t *out)
```

Link one function: parse + emit the unit text, write the Source object (the text as
payload), the Impl (identity, both inherit counters, version.impl.prev/next/bind
self-closed, code.source.text → the Source, the alias pairs from the parse's call
table, code.binary.arch/entry/use.count, the binary pair (arch id, binary id) after the
last word in bit order), and the Binary object (the PIC payload). Everything lands on
fresh space; the index pairs for the three objects ride the root's table (the same law
as edition.make). alias_impls: for every slot the parse named (in slot order), the Impl
id the slot points at — code.md's alias table: every slot names exactly one Impl.
nalias must equal the parse's call count; 0 slots need no array. The
version.impl.prev/next words self-close (round 4: the edition ring insert is
edition.make's job when the Face already stands; link's Impl is the FIRST edition —
prev/next point at itself until the ring hangs it). Returns 0 on success; -1 when the
text does not parse, the arch is not known, a slot has no Impl, or the band lacks room.

**Refusals.** Returns 0 on success; -1 when the text does not parse, the arch is not
known, a slot has no Impl, or the band lacks room.

### `pymergetic_rxf_intrinsic_compiler_linked_t`

the link answers: the Impl, the Source, the Binary

| member | says |
|---|---|
| `impl_id` | the Impl link wrote |
| `impl_off` | where it landed |
| `source_id` | the Source object |
| `source_off` | where it landed |
| `binary_id` | the Binary object |
| `binary_off` | where it landed |
| `entry` | code.binary.entry |
| `code_len` | the PIC bytes in the Binary's payload |
| `nslots` | the alias table's size (slot -> impl id) |

**C++** — `pymergetic::rxf::intrinsic::compiler::link`:

```cpp
static inline int link(uint8_t *band, size_t band_len, size_t &frontier, uint64_t arch_id, const uint8_t *text, size_t text_len, const uint64_t *alias_impls, unsigned nalias, bridge_t bridge, linked_t &out)
```

**Python** — the binding of this package carries no name of this leaf.

## `pymergetic.rxf.intrinsic.compiler.parse`

pymergetic.rxf.intrinsic.compiler.parse — tokens to the tree of the unit. The job
(docs/specs/architecture/intrinsics.md — The compiler): the second stage. The tree of
round 1 is one function of the subset (the package face names its shape): parameters, a
return expression of + - * over parameters and numbers. Streaming law: a small stack —
the parser refuses what does not fit (MAX_NODES), it never slurps. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_compiler_parse`

```c
int pymergetic_rxf_intrinsic_compiler_parse(const uint8_t *text, size_t text_len, pymergetic_rxf_intrinsic_compiler_function_t *out)
```

Parse one function of the subset out of the text: uint64_t name(uint64_t a, uint64_t b)
{ return a + b * 2; } Returns 0 on success; -1 on a syntax error or when the tree does
not fit. out answers the function: name, parameters, the expression tree.

**Refusals.** Returns 0 on success; -1 on a syntax error or when the tree does not fit.
out answers the function: name, parameters, the expression tree.

**C++** — `pymergetic::rxf::intrinsic::compiler::parse`:

```cpp
static inline int parse(const uint8_t *text, size_t text_len, function_t &out)
```

**Python** — `from pymergetic.rxf.intrinsic.compiler import parse`.

## `pymergetic.rxf.intrinsic.compiler.tier`

pymergetic.rxf.intrinsic.compiler.tier — the step stream to PIC bytes: the tier's emit
back end (T1; the arch fork T3, the wasm arm W3). The compiler compiles C DOOR SOURCES
(emit.h — the tree to PIC bytes). This leaf is the MISSING BACK END the tier names: a
COMPOSED Impl's step stream (flow/__init__.h — the four step kinds as u64 words) to
machine code. ROUND T3 grew the second arch: tier_emit_arch dispatches on the arch
object's NAME (S6) — x86_64 (T1/T2's emitter, unchanged) and aarch64 (the AAPCS64 law,
x19..x26 the dispatch loop's own registers, cbnz the branch fork, x30 the spilled link
register). ROUND W3 closes the trilogy: the third arm answers wasm32 — a promoted body
on wasm32 is a WASM MODULE (the door-body emit's own law, emit.c — the module envelope:
type/function/memory/export/code sections, the magic 00 61 73 6d), whose exported
function IS the entry: THE DISPATCH LOOP AS WASM (br_table landing pads, the pc a
local, RETURN the function end), THE VALUE-WORD WALK AS WASM (place_of: the
argv/result/cond resolutions spelled as in-module bytecode — there is no host C on the
wasm seat, so the module's own functions carry the band walk), and the operator doors
reached through the module's IMPORT TABLE (one import per distinct slot the stream
calls — the runtime binds the door module at instantiation, the LAWFUL shape; a Face-id
CALL target and the field doors are the honest cuts this round, flow.md — The honest
cuts). The promoted body is laid beside the stream as a new Impl edition's Binary
(flow.md — The tier): the Binary's payload IS the module, entry 0 (the export names the
entry, the seat's wasm runtime resolves it). WHAT RUNS NATIVE, WHAT CALLS BACK (the
honest first cut, flow.md — The tier): the DISPATCH LOOP is native — the step walk, the
pc arithmetic, the kind switch, the continuation pool for the body's own control all
become machine control flow (call/branch/jump/return -> call/jcc/jmp/ret). Every
band-touching operation calls BACK into the floor: each CALL step emits one native call
to the BRIDGE (run.h — tier_bridge: the same law operator_call spells — alias pair,
live door bind, pin, page, call, unpin, result write), each BRANCH emits one native
call to the COND helper (run.h — tier_cond: the condition object's payload word) and a
native jcc. The operator doors are already native — the emit's win is the dispatch loop
and the per-step resolution overhead that sits AROUND them, not a re-emit of the
operators. THE LAW THE BYTES KEEP (code.md — Binary): no absolute band address rides
the payload. The step's own words (target, argc, argv ids, result id) are re-read from
the stream at run time through the step offset the body computes from the Impl base
(impl_off + payload_off + 8*pc — payload_off and pc bake as RELATIVE parts, the Impl
base comes in a register); the condition ids bake as immediates (an id is move-stable —
the pair names the offset, never the bytes). The one external word the seat patches is
the bridge/cond ADDRESS, the same law emit.h spells for the C-door bridge: the slot is
in the bytes, the target is not. THE CALL TARGETS (T2 — the T1 cut closed): a CALL step
whose target is an operator slot (0..15) resolves through the CURRENT Impl's alias
table exactly as T1 spelled; a CALL step whose target is a FACE id (16.., the
composed-callee law) emits the SAME bridge call — the BRIDGE decides at run time (run.h
— tier_bridge: the live bind resolves the Face EVERY call, a stream callee runs through
the runner's own composed-call path, a promoted callee enters its binary directly — the
re-point law holds in both directions, the answer follows version.face.current with the
bytes unchanged). The emit stays simple: every CALL steps back through the bridge, the
bridge reads the target word and forks. A branch/jump target that is not a step start
refuses the emit. More than TIER_MAX_STEPS steps refuses. THE WASM ARM (W3) spells the
same law in its own shapes: the dispatch loop is a BLOCK nest whose br_table lands on
each step's start (the pc a local, JUMP a br to its pad, BRANCH a br_if, RETURN the
function's end with the last word on the value stack), the step's own words are re-read
from the stream through i64 loads on the module's linear memory (the seat seeds the
band bytes into "mem" before the call, the W2 law; the memory's min pages grow with the
band), and the value-word resolutions the x86/aarch64 arms hand to the host C — the
argv words, the result word, the condition object's payload word — are an IN-MODULE
FUNCTION the module spells itself (place_of: the root pair table walked linearly, then
the found object's own header walk for the value shape the compose/value doors lay —
the pinned-shape law the aarch64 guest leaf keeps, refusing beyond its reach). The
operator doors call through the module's IMPORT TABLE — one import per DISTINCT slot
the stream calls (the seat binds the door module at instantiation; the module carries
NO host address, the PIC law by construction). A Face-id CALL target and the field
doors (slots 13/14) refuse the emit this round (the composed-callee and field-place
cuts — the live bind and the callee's own run stay the interpreter's work; W4's honest
work, flow.md — The honest cuts). Naming (docs/specs/architecture/module-layout.md):
the file is the path — every name below carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_compiler_tier_emit_arch`

```c
int pymergetic_rxf_intrinsic_compiler_tier_emit_arch(const uint8_t *band, size_t band_len, size_t impl_off, uint64_t arch_id, pymergetic_rxf_intrinsic_compiler_tier_bridge_t bridge, pymergetic_rxf_intrinsic_compiler_tier_cond_t cond, pymergetic_rxf_intrinsic_compiler_tier_emitted_t *out)
```

Emit the Impl's step stream as machine code for the arch (T3 — the arch fork; W3 — the
wasm arm). The Impl (at impl_off, a band offset) must carry an 8-aligned word payload —
the stream. The body's calling convention (run.h — the native entry) is arch-neutral in
shape: entry(band, band_len, impl_off, arch_id, ctx) answers the run's last word
(x86_64: rdi, rsi, rdx, rcx, r8, the answer in rax; aarch64: x0..x4, the answer in x0;
wasm32: the module's exported function f(i64 x5) — the SEAT seeds the band bytes into
the module's linear memory before the call, the words ride as the call's arguments, the
module answers the last word). Every CALL step becomes a bridge call on the native arms
(slot and Face targets alike — the bridge forks at run time, T2), every BRANCH a cond
call plus a native conditional branch (x86_64: test/jne; aarch64: cbnz), JUMP a native
label jump, RETURN the epilogue; the fall-off-the-end keeps the interpreter's implicit
return (last word, 0 when no call ran). On WASM32 the same loop is a module: the step
chain a br_table of landing pads, the bridge's slot half an in-module alias walk plus
an import-table call (one import per distinct slot), the cond an in-module flat band
walk, RETURN the function end. ROUND S6 — THE EMIT READS THE NAME: the arch id resolves
to its object (the flat identity walk) and the object's identity.name decides the
branch (emit.c — emit_target_of_arch); the seed's 40/41 are mint answers, never the
dispatch's truth. x86_64, aarch64 and wasm32 lay (W3 — the trilogy closed); an unknown
name refuses with the word. WASM32'S OWN CUT: a CALL step whose target is a Face id
(16..) refuses the wasm emit (the composed-callee law stays the interpreter's work —
flow.md — The honest cuts). Returns 0 on success; -1 when the arch has no stream-emit
back end, the Impl carries no stream, a step is malformed, a CALL target is neither an
operator slot nor a Face id (0 is neither — the lowering never lays it), a branch/jump
target is not a step start, the steps pass TIER_MAX_STEPS, a needed bridge/cond is
NULL, the wasm arm meets a Face-id CALL target, or the body does not fit the buffer.

**Refusals.** Returns 0 on success; -1 when the arch has no stream-emit back end, the
Impl carries no stream, a step is malformed, a CALL target is neither an operator slot
nor a Face id (0 is neither — the lowering never lays it), a branch/jump target is not
a step start, the steps pass TIER_MAX_STEPS, a needed bridge/cond is NULL, the wasm arm
meets a Face-id CALL target, or the body does not fit the buffer.

### `pymergetic_rxf_intrinsic_compiler_tier_emit`

```c
int pymergetic_rxf_intrinsic_compiler_tier_emit(const uint8_t *band, size_t band_len, size_t impl_off, pymergetic_rxf_intrinsic_compiler_tier_bridge_t bridge, pymergetic_rxf_intrinsic_compiler_tier_cond_t cond, pymergetic_rxf_intrinsic_compiler_tier_emitted_t *out)
```

Emit the Impl's step stream as x86_64 machine code — the host-arch sugar over
tier_emit_arch (T1/T2's own signature; the callers that name no arch emit for the host
arch — the seed's x86_64 word names the object, the door still reads its NAME, S6).
Same law, same refusals as tier_emit_arch with arch_id 40.

### `pymergetic_rxf_intrinsic_compiler_tier_bridge_t`

the bridge the emitted body calls per CALL step: the same machine registers run.h's
pymergetic_rxf_intrinsic_flow_tier_bridge spells — (band, band_len, impl_off, arch_id,
step_off, ctx) in rdi, rsi, rdx, rcx, r8, r9, the answer word in rax. step_off is the
ABSOLUTE MEMORY PLACE of the step's kind word (the body computed band + impl_off +
payload_off + 8*pc) — the bridge re-reads the step's own words (target, argc, argv ids,
result id) there and forks on the target (T2): a slot 0..15 resolves through the
CURRENT Impl's alias table, pins, calls the door binary, unpins and writes the result
object; a Face id resolves through the LIVE BIND (version.face.current read every call
— the re-point law), binds the argv words through the callee's param frames, runs the
callee (the runner's own composed-call path for a stream Impl, the native entry for a
promoted one) and writes the answer. A NULL bridge refuses a stream that carries a CALL
step.

```c
typedef uint64_t(*pymergetic_rxf_intrinsic_compiler_tier_bridge_t)(const uint8_t *band, size_t band_len, size_t impl_off, uint64_t arch_id, size_t step_off, void *ctx)
```

### `pymergetic_rxf_intrinsic_compiler_tier_cond_t`

the condition helper the emitted body calls per BRANCH step: (band, band_len, ctx,
cond_id) — answers the condition object's payload word. A NULL helper refuses a stream
that carries a BRANCH step.

```c
typedef uint64_t(*pymergetic_rxf_intrinsic_compiler_tier_cond_t)(const uint8_t *band, size_t band_len, void *ctx, uint64_t cond_id)
```

### `pymergetic_rxf_intrinsic_compiler_tier_emitted_t`

the emitted body: PIC bytes, the entry at the payload start

| member | says |
|---|---|
| `code` | the body's bytes (the step chain as native code) |
| `code_len` | how many bytes were emitted |
| `entry` | the entry offset into the payload: 0 — the body IS the entry |

### The constants of `pymergetic.rxf.intrinsic.compiler.tier`

| constant | value | says |
|---|---|---|
| `PYMERGETIC_RXF_INTRINSIC_COMPILER_TIER_MAX_STEPS` | `512u` | the step-start room of one emit: a composed body of more steps than this refuses the emit (the honest cap — the lowering's tour defs fit; the label table is the emitter's own room) |

**C++** — `pymergetic::rxf::intrinsic::compiler::tier_emit_arch`:

```cpp
static inline int tier_emit_arch(const uint8_t *band, size_t band_len, size_t impl_off, uint64_t arch_id, tier_bridge_t bridge, tier_cond_t cond, tier_emitted_t &out)
```

**C++** — `pymergetic::rxf::intrinsic::compiler::tier_emit`:

```cpp
static inline int tier_emit(const uint8_t *band, size_t band_len, size_t impl_off, tier_bridge_t bridge, tier_cond_t cond, tier_emitted_t &out)
```

**Python** — the binding of this package carries no name of this leaf.

