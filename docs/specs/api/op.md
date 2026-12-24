# The `op` cluster

The C face of the package pymergetic.rxf.intrinsic.op — the operator doors
(docs/specs/architecture/language.md — the operator doors;
docs/specs/architecture/intrinsics.md — the op cluster). One intrinsic per operator of
the rxf language: word.add … value.copy. The translator lowers every operator to a call
step with a SLOT INDEX (lower.h); the runner resolves the slot through the alias table
on the composed Impl (code.alias.count) to one of these doors' Impls and calls its
binary for the running arch. THE DOOR LAWS (intrinsics.md): canonical types only —
every argument and every answer is a u64; streaming — no unit slurps, the bodies are
one pass; no libc — the snippet primitives of intrinsic/core are the only helpers. THE
BODY SPLIT (the runner's law, this cluster's header): the doors do PLACE arithmetic,
the runner does ID arithmetic. A word door takes the operand words; a field/value door
takes the resolved place (a pointer to the first byte) and the width — the runner
resolves ids through the index pairs and field offsets through the layout words, then
the door runs. That keeps every body inside the compilable subset (the floor compiler
emits each door's binary from its own .c text) and keeps the band walk — lookup,
word_get, the offset/width reads — in the runner, where it already lives.

## The constants of `pymergetic.rxf.intrinsic.op`

| constant | value | says |
|---|---|---|
| `PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_ADD` | `0u` | the word.add door: a + b |
| `PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_SUB` | `1u` | the word.sub door: a - b |
| `PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_MUL` | `2u` | the word.mul door: a * b |
| `PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_DIV` | `3u` | the word.div door: a / b |
| `PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_MOD` | `4u` | the word.mod door: a % b |
| `PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_LT` | `5u` | the word.lt door: a < b |
| `PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_GT` | `6u` | the word.gt door: a > b |
| `PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_LE` | `7u` | the word.le door: a <= b |
| `PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_GE` | `8u` | the word.ge door: a >= b |
| `PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_EQ` | `9u` | the word.eq door: a == b |
| `PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_NE` | `10u` | the word.ne door: a != b |
| `PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_NOT` | `11u` | the word.not door: not a |
| `PYMERGETIC_RXF_INTRINSIC_OP_SLOT_WORD_NEG` | `12u` | the word.neg door: -a |
| `PYMERGETIC_RXF_INTRINSIC_OP_SLOT_FIELD_GET` | `13u` | the field.get door: the field word at a place |
| `PYMERGETIC_RXF_INTRINSIC_OP_SLOT_FIELD_SET` | `14u` | the field.set door: the word into a place |
| `PYMERGETIC_RXF_INTRINSIC_OP_SLOT_VALUE_COPY` | `15u` | the value.copy door: the shallow copy |
| `PYMERGETIC_RXF_INTRINSIC_OP_COUNT` | `16u` | how many operator doors the cluster holds |

## `pymergetic.rxf.intrinsic.op.field_get`

pymergetic.rxf.intrinsic.op.field_get — the field.get operator door (language.md — the
operator doors): the field word at a resolved place, little-endian, width bytes. THE
PLACE SIGNATURE (the op cluster's law — the body split): the runner resolves the base
object and the field object through the band (the base object's payload word names the
INSTANCE — the reference law; the field object's layout.offset and the ref's width
place the field), then hands the door the PLACE: a pointer to the field's first byte
inside the instance payload and the width in bytes (1, 2, 4, 8 — a scalar's width lives
on its type Impl). The door reads the little-endian word — the same arithmetic
core.word_read spells, here over a place the caller resolved. No band walk, no id, no
libc inside the door. Naming (docs/specs/architecture/module-layout.md): the file is
the path — every name below carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_op_field_get`

```c
uint64_t pymergetic_rxf_intrinsic_op_field_get(const uint8_t *at, uint64_t width)
```

field.get: the little-endian word of width bytes at at. Answers the zero-extended word.

**C++** — `pymergetic::rxf::intrinsic::op::field_get`:

```cpp
static inline uint64_t field_get(const uint8_t *at, uint64_t width)
```

**Python** — `from pymergetic.rxf.intrinsic.op import field_get`.

## `pymergetic.rxf.intrinsic.op.field_set`

pymergetic.rxf.intrinsic.op.field_set — the field.set operator door (language.md — the
operator doors): the word into the field's place, little-endian, width bytes. THE PLACE
SIGNATURE (the op cluster's law — the body split): the runner resolves the base object,
the field object and the value object through the band (the same walk field_get's
header spells), then hands the door the PLACE and the word: the field's first byte
inside the instance payload, the width, the value. The door writes the little-endian
bytes and answers the value it wrote — the answer the runner lands in the call's result
object. Naming (docs/specs/architecture/module-layout.md): the file is the path — every
name below carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_op_field_set`

```c
uint64_t pymergetic_rxf_intrinsic_op_field_set(uint8_t *at, uint64_t width, uint64_t v)
```

field.set: the word into the width bytes at at, little-endian. Answers v — the word it
wrote.

**C++** — `pymergetic::rxf::intrinsic::op::field_set`:

```cpp
static inline uint64_t field_set(uint8_t *at, uint64_t width, uint64_t v)
```

**Python** — `from pymergetic.rxf.intrinsic.op import field_set`.

## `pymergetic.rxf.intrinsic.op.value_copy`

pymergetic.rxf.intrinsic.op.value_copy — the value.copy operator door (language.md —
the operator doors): the shallow copy of a value object's word. THE CANONICAL SIGNATURE
(the op cluster's law): a value object's payload IS its one word (flow.md — a variable
IS an object); the shallow copy answers the word itself — the runner writes it into the
target object. The door's body is the identity over the resolved word: no band walk, no
id, no libc. Naming (docs/specs/architecture/module-layout.md): the file is the path —
every name below carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_op_value_copy`

```c
uint64_t pymergetic_rxf_intrinsic_op_value_copy(uint64_t v)
```

value.copy: the word itself — the shallow copy.

**C++** — `pymergetic::rxf::intrinsic::op::value_copy`:

```cpp
static inline uint64_t value_copy(uint64_t v)
```

**Python** — `from pymergetic.rxf.intrinsic.op import value_copy`.

## `pymergetic.rxf.intrinsic.op.word_add`

pymergetic.rxf.intrinsic.op.word_add — the word.add operator door (language.md — the
operator doors): a + b. THE CANONICAL SIGNATURE (the op cluster's law): every word door
takes its operand words as u64s and answers the word. The runner resolves the operand
OBJECTS through the index pairs and hands their words to the binary this door's Impl
carries — the door's body is one expression, no band walk, no libc. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_op_word_add`

```c
uint64_t pymergetic_rxf_intrinsic_op_word_add(uint64_t a, uint64_t b)
```

word.add: the two operand words summed.

**C++** — `pymergetic::rxf::intrinsic::op::word_add`:

```cpp
static inline uint64_t word_add(uint64_t a, uint64_t b)
```

**Python** — `from pymergetic.rxf.intrinsic.op import word_add`.

## `pymergetic.rxf.intrinsic.op.word_div`

pymergetic.rxf.intrinsic.op.word_div — the word.div operator door (language.md — the
operator doors): a / b. THE CANONICAL SIGNATURE (the op cluster's law): every word door
takes its operand words as u64s and answers the word. The runner resolves the operand
OBJECTS through the index pairs and hands their words to the binary this door's Impl
carries — the door's body is one expression, no band walk, no libc. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_op_word_div`

```c
uint64_t pymergetic_rxf_intrinsic_op_word_div(uint64_t a, uint64_t b)
```

word.div: the words divided.

**C++** — `pymergetic::rxf::intrinsic::op::word_div`:

```cpp
static inline uint64_t word_div(uint64_t a, uint64_t b)
```

**Python** — `from pymergetic.rxf.intrinsic.op import word_div`.

## `pymergetic.rxf.intrinsic.op.word_eq`

pymergetic.rxf.intrinsic.op.word_eq — the word.eq operator door (language.md — the
operator doors): a == b. THE CANONICAL SIGNATURE (the op cluster's law): every word
door takes its operand words as u64s and answers the word. The runner resolves the
operand OBJECTS through the index pairs and hands their words to the binary this door's
Impl carries — the door's body is one expression, no band walk, no libc. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_op_word_eq`

```c
uint64_t pymergetic_rxf_intrinsic_op_word_eq(uint64_t a, uint64_t b)
```

word.eq: 1 when the words are equal, else 0.

**C++** — `pymergetic::rxf::intrinsic::op::word_eq`:

```cpp
static inline uint64_t word_eq(uint64_t a, uint64_t b)
```

**Python** — `from pymergetic.rxf.intrinsic.op import word_eq`.

## `pymergetic.rxf.intrinsic.op.word_ge`

pymergetic.rxf.intrinsic.op.word_ge — the word.ge operator door (language.md — the
operator doors): a >= b. THE CANONICAL SIGNATURE (the op cluster's law): every word
door takes its operand words as u64s and answers the word. The runner resolves the
operand OBJECTS through the index pairs and hands their words to the binary this door's
Impl carries — the door's body is one expression, no band walk, no libc. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_op_word_ge`

```c
uint64_t pymergetic_rxf_intrinsic_op_word_ge(uint64_t a, uint64_t b)
```

word.ge: 1 when a is at or above b, else 0.

**C++** — `pymergetic::rxf::intrinsic::op::word_ge`:

```cpp
static inline uint64_t word_ge(uint64_t a, uint64_t b)
```

**Python** — `from pymergetic.rxf.intrinsic.op import word_ge`.

## `pymergetic.rxf.intrinsic.op.word_gt`

pymergetic.rxf.intrinsic.op.word_gt — the word.gt operator door (language.md — the
operator doors): a > b. THE CANONICAL SIGNATURE (the op cluster's law): every word door
takes its operand words as u64s and answers the word. The runner resolves the operand
OBJECTS through the index pairs and hands their words to the binary this door's Impl
carries — the door's body is one expression, no band walk, no libc. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_op_word_gt`

```c
uint64_t pymergetic_rxf_intrinsic_op_word_gt(uint64_t a, uint64_t b)
```

word.gt: 1 when a is above b, else 0.

**C++** — `pymergetic::rxf::intrinsic::op::word_gt`:

```cpp
static inline uint64_t word_gt(uint64_t a, uint64_t b)
```

**Python** — `from pymergetic.rxf.intrinsic.op import word_gt`.

## `pymergetic.rxf.intrinsic.op.word_le`

pymergetic.rxf.intrinsic.op.word_le — the word.le operator door (language.md — the
operator doors): a <= b. THE CANONICAL SIGNATURE (the op cluster's law): every word
door takes its operand words as u64s and answers the word. The runner resolves the
operand OBJECTS through the index pairs and hands their words to the binary this door's
Impl carries — the door's body is one expression, no band walk, no libc. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_op_word_le`

```c
uint64_t pymergetic_rxf_intrinsic_op_word_le(uint64_t a, uint64_t b)
```

word.le: 1 when a is at or below b, else 0.

**C++** — `pymergetic::rxf::intrinsic::op::word_le`:

```cpp
static inline uint64_t word_le(uint64_t a, uint64_t b)
```

**Python** — `from pymergetic.rxf.intrinsic.op import word_le`.

## `pymergetic.rxf.intrinsic.op.word_lt`

pymergetic.rxf.intrinsic.op.word_lt — the word.lt operator door (language.md — the
operator doors): a < b. THE CANONICAL SIGNATURE (the op cluster's law): every word door
takes its operand words as u64s and answers the word. The runner resolves the operand
OBJECTS through the index pairs and hands their words to the binary this door's Impl
carries — the door's body is one expression, no band walk, no libc. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_op_word_lt`

```c
uint64_t pymergetic_rxf_intrinsic_op_word_lt(uint64_t a, uint64_t b)
```

word.lt: 1 when a is below b, else 0.

**C++** — `pymergetic::rxf::intrinsic::op::word_lt`:

```cpp
static inline uint64_t word_lt(uint64_t a, uint64_t b)
```

**Python** — `from pymergetic.rxf.intrinsic.op import word_lt`.

## `pymergetic.rxf.intrinsic.op.word_mod`

pymergetic.rxf.intrinsic.op.word_mod — the word.mod operator door (language.md — the
operator doors): a % b. THE CANONICAL SIGNATURE (the op cluster's law): every word door
takes its operand words as u64s and answers the word. The runner resolves the operand
OBJECTS through the index pairs and hands their words to the binary this door's Impl
carries — the door's body is one expression, no band walk, no libc. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_op_word_mod`

```c
uint64_t pymergetic_rxf_intrinsic_op_word_mod(uint64_t a, uint64_t b)
```

word.mod: the words' remainder.

**C++** — `pymergetic::rxf::intrinsic::op::word_mod`:

```cpp
static inline uint64_t word_mod(uint64_t a, uint64_t b)
```

**Python** — `from pymergetic.rxf.intrinsic.op import word_mod`.

## `pymergetic.rxf.intrinsic.op.word_mul`

pymergetic.rxf.intrinsic.op.word_mul — the word.mul operator door (language.md — the
operator doors): a * b. THE CANONICAL SIGNATURE (the op cluster's law): every word door
takes its operand words as u64s and answers the word. The runner resolves the operand
OBJECTS through the index pairs and hands their words to the binary this door's Impl
carries — the door's body is one expression, no band walk, no libc. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_op_word_mul`

```c
uint64_t pymergetic_rxf_intrinsic_op_word_mul(uint64_t a, uint64_t b)
```

word.mul: the words multiplied.

**C++** — `pymergetic::rxf::intrinsic::op::word_mul`:

```cpp
static inline uint64_t word_mul(uint64_t a, uint64_t b)
```

**Python** — `from pymergetic.rxf.intrinsic.op import word_mul`.

## `pymergetic.rxf.intrinsic.op.word_ne`

pymergetic.rxf.intrinsic.op.word_ne — the word.ne operator door (language.md — the
operator doors): a != b. THE CANONICAL SIGNATURE (the op cluster's law): every word
door takes its operand words as u64s and answers the word. The runner resolves the
operand OBJECTS through the index pairs and hands their words to the binary this door's
Impl carries — the door's body is one expression, no band walk, no libc. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_op_word_ne`

```c
uint64_t pymergetic_rxf_intrinsic_op_word_ne(uint64_t a, uint64_t b)
```

word.ne: 1 when the words differ, else 0.

**C++** — `pymergetic::rxf::intrinsic::op::word_ne`:

```cpp
static inline uint64_t word_ne(uint64_t a, uint64_t b)
```

**Python** — `from pymergetic.rxf.intrinsic.op import word_ne`.

## `pymergetic.rxf.intrinsic.op.word_neg`

pymergetic.rxf.intrinsic.op.word_neg — the word.neg operator door (language.md — the
operator doors): 0 - a, the word's negation. THE CANONICAL SIGNATURE (the op cluster's
law): the word doors take operand words as u64s and answer the word. The runner
resolves the operand OBJECT through the index pairs and hands its word to the binary
this door's Impl carries. Naming (docs/specs/architecture/module-layout.md): the file
is the path — every name below carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_op_word_neg`

```c
uint64_t pymergetic_rxf_intrinsic_op_word_neg(uint64_t a)
```

word.neg: the word's negation, 0 - a.

**C++** — `pymergetic::rxf::intrinsic::op::word_neg`:

```cpp
static inline uint64_t word_neg(uint64_t a)
```

**Python** — `from pymergetic.rxf.intrinsic.op import word_neg`.

## `pymergetic.rxf.intrinsic.op.word_not`

pymergetic.rxf.intrinsic.op.word_not — the word.not operator door (language.md — the
operator doors): !a — the honest logical not: 0 becomes 1, every other word becomes 0.
THE CANONICAL SIGNATURE (the op cluster's law): the word doors take operand words as
u64s and answer the word. The runner resolves the operand OBJECT through the index
pairs and hands its word to the binary this door's Impl carries. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_op_word_not`

```c
uint64_t pymergetic_rxf_intrinsic_op_word_not(uint64_t a)
```

word.not: 1 when the word is 0, else 0.

**C++** — `pymergetic::rxf::intrinsic::op::word_not`:

```cpp
static inline uint64_t word_not(uint64_t a)
```

**Python** — `from pymergetic.rxf.intrinsic.op import word_not`.

## `pymergetic.rxf.intrinsic.op.word_sub`

pymergetic.rxf.intrinsic.op.word_sub — the word.sub operator door (language.md — the
operator doors): a - b. THE CANONICAL SIGNATURE (the op cluster's law): every word door
takes its operand words as u64s and answers the word. The runner resolves the operand
OBJECTS through the index pairs and hands their words to the binary this door's Impl
carries — the door's body is one expression, no band walk, no libc. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_op_word_sub`

```c
uint64_t pymergetic_rxf_intrinsic_op_word_sub(uint64_t a, uint64_t b)
```

word.sub: a - b. The runner hands the two operand words; the answer is the difference.
A borrow off the u64 floor wraps — the word is the word, no trap, no flag (the op law:
the doors do word arithmetic, the runner does the id arithmetic).

**C++** — `pymergetic::rxf::intrinsic::op::word_sub`:

```cpp
static inline uint64_t word_sub(uint64_t a, uint64_t b)
```

**Python** — `from pymergetic.rxf.intrinsic.op import word_sub`.

