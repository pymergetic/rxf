# Language — `.rx`, the one language of the band

A program in the rxf language is translated into band objects ({doc}`code` —
*Intrinsic and function*: "a program written in the rxf language is
translated into them; the translator itself is composed of intrinsics").
This page is the language: the surface (decided — the draft-0 talk of
November: **it looks and behaves like Python, it is typed like C++**), the
objects it lowers to, the primitives the genesis must ship, and the
**naming law** that keeps every one of them uniform.

The companion samples are `docs/samples/echo.rx` (the surface) and the
object dumps in this page (the lowering).

## The surface

```
"""Echo: bounce a packet back to where it came from."""

from pymergetic.rxf.types import uint16_t, uint32_t
from pymergetic.rxf.templates import Option

uint16_t MTU = 1500
"""Largest payload in bytes."""

struct Packet:
    """One datagram."""
    uint32_t src
    uint32_t dst
    uint16_t length

def swap(Packet self):
    """Swap the two addresses in place."""
    uint32_t tmp = self.src
    self.src = self.dst
    self.dst = tmp

def Option<Packet> echo(Packet p) recursion none:
    if p.length > MTU:
        refuse TooLong
    if p.dst == 0:
        return none
    p.swap()
    return p
```

The law of the look (draft 0, sections 1–10, kept):

- **Python outside**: layout by indentation, `def` / `class` / `struct` /
  `import` / `from`, docstrings, `#` comments, variables that refer to
  objects, CamelCase for types, ALL_CAPS for constants.
- **C++ inside**: the type before the name everywhere (`uint32_t tmp`,
  `def uint16_t checksum(Packet self)`), `<>` for templates, `const` /
  `static` / `weak` as member markers, fixed widths.
- **Everything is an object, numbers included**; a typed slot may hold a
  number inline without an id — representation, not language.
- **A reference to a dead object is a refusal** (`Dangling`), never
  undefined behaviour. `copy(p)` is shallow.
- **A nested definition is a node, not a closure**: it sees the names of
  the nodes around it, not the locals of the activation around it.
- **`refuse` is the only failure**: a status word in an object, the run
  ends refused; the source refuses the same way (a word and a line).
- **Recursion is an error unless declared** (`recursion none | tail | N |
  unbounded`); the graph of the body derives what a call costs.

## The lowering: text to objects

The text is never the truth: **it is printed from the objects and read
back** (draft 0 §6). The translator lays, per construct:

| the text | the objects |
|---|---|
| the file | a **module** node in the tree (no `module` line — the place is the path) |
| the docstring | a **doc** object under the module |
| `import` / `from` | an **import** object per name, *referring* to the node it names — never a copy |
| `uint16_t MTU = 1500` | a named value object under the module, immutable |
| `struct Packet:` | a **type Face** + its first **Impl** (the edition = the layout) |
| a field line `uint32_t src` | a **field object** under the type Impl: offset, width, type reference, markers |
| `def swap(Packet self):` | a **function Face** + its first **Impl** |
| the body | the Impl's payload: the **step stream** of {doc}`flow` |
| a local `uint32_t tmp` | a `value.make` step at the head of the stream; the symbol table is the stream's own slots |
| `self.src` | a **field step**: the offset resolves from the type Impl *at translate time* |
| `p.swap()` | a **call step**, target = the Face id — the live bind |
| `if` / `while` | **branch steps** (then / else indices; the loop's exit is a branch back) |
| `refuse TooLong` | the status word into the status object; the stream ends refused |
| `Option<Packet>` | an instantiated type object — same arguments, same object |
| `recursion none` | words on the function Impl; the call graph derives the rest |

The body of `swap` as steps (the {doc}`flow` word format):

```
step 0: call  field_get(p, offset 0)  -> tmp     # uint32_t tmp = self.src
step 1: call  field_get(p, offset 8)  -> v        # self.dst read
step 2: call  field_set(p, offset 0, v)           # self.src = ...
step 3: call  field_set(p, offset 8, tmp)
step 4: return
```

**Typing is band fact, not compiler speech**: `p.lenght` (a typo) refuses
at translate time — the type Impl carries no field of that name, the
refusal word is the field name. At run time the generation check
(`Dangling`) is the same law again.

**The live bind is the language's call law**: a later edition of `swap`
answers the next call; the steps never change ({doc}`code` — Run).

## The naming law

One scheme everywhere — module paths, caps families, the language's own
vocabulary. **Every reader sees the same names, inner and outer alike**:
the C seat, the runner, the console, the browser page — none has a
private spelling of anything. The band is the single source (the
one-format-two-readers law: readers never drift), and the names are part
of it: a path read in Python is the path the runner resolves, is the
path printed in a refusal word.

| thing | law | example |
|---|---|---|
| module path | dots, the tree is the path | `pymergetic.rxf.intrinsic.core.word_get` |
| caps family | `<family>.<role>` lowercase, dots inside the name | `code.alias.count`, `inherit.bases.count` |
| door (intrinsic) | one job per leaf, the file is the path, verb or noun as the tree says | `flow.value`, `edition.move`, `word_get` |
| type Face | a noun, CamelCase in text, the path is lowercase | `pymergetic.rxf.types.packet` |
| scalar type | the C name, kept as-is | `uint16_t` (`pymergetic.rxf.types.uint16_t`) |
| template | a noun under `templates`, instantiation by `<>` | `pymergetic.rxf.templates.option`, `Option<Packet>` |
| constant | ALL_CAPS in text, a value object in the band | `MTU` |
| refusal word | CamelCase, a named value object under the module | `TooLong` |
| field | lowercase like the text, its object carries offset/width | `src` |
| marker | the closed set, lowercase | `const` `static` `weak` |

Where the seed already follows it (`pymergetic.rxf.types.source` — a
type Face), the language joins the same tree — **no second namespace**.
The scalars land beside the existing type Faces:

```
pymergetic.rxf.types
├─ object        (existing — the root of the catalog chain)
├─ source        (existing)
├─ binary        (existing)
├─ run           (existing)
├─ uint8_t       (the genesis ships these)
├─ uint16_t
├─ uint32_t
├─ uint64_t
├─ int8_t ... int64_t
├─ bool
└─ none

pymergetic.rxf.templates
├─ option        Option<T>
├─ list          list<T>
└─ fn            fn<uint16_t(Packet)>
```

## The primitives the genesis must ship

Draft 0 §6: "The language does not define them: it **assumes they
exist**, and the genesis of an image creates them before the first line
of any program is read."

### 1. The scalar types (the genesis objects)

Each scalar is a type Face + Impl whose Impl carries the **type family**
of words (below): `type.width` (the Impl's word), no fields. Numbers are
immutable value objects; a typed slot holds them inline.

### 2. The `type` caps family (the band-format work)

A new family on **type Impls** — the 12b/12c member registry moved from
the emit call **onto the band** (the compiler reads it like the include
lists: Impl metadata, never headers — {doc}`code` — the include law):

| word | on | like | meaning |
|---|---|---|---|
| `type.width` | type Impl | a plain word | the value's width in bytes |
| `type.field.count` | type Impl | `inherit.bases.count` — a word, then the list | how many fields; the pairs follow the last word in bit order |
| (the field list) | after the last word | the count-then-ids rule | pairs of **field object id** and **byte offset** |
| `type.marker` | field object | a plain word | the closed set: const, static, weak |

Every field is also a **child object** of the type Impl (the tree law):
it carries its own offset, width, type reference, markers — a reader
holding one field finds the type without any list ({doc}`code` — the
code graph's back-wire law, applied to layout).

### 3. The template doors

`Option<T>`, `list<T>`, `fn<sig>`: Faces whose Impls hold the parameter
list; a **template.instantiate** door lays the instantiated type — same
arguments, same object. The genesis ships `none` (the empty Option).

### 4. The operator doors

One intrinsic per operator (the fn dialect's "every operator one leaf
call" carried up): `word.add`, `word.sub`, `word.mul`, `word.div`,
`word.mod`, `word.lt`, `word.gt`, `word.le`, `word.ge`, `word.eq`,
`word.ne`, `word.not`, `word.neg`, `field.get`, `field.set`, `value.copy`
(shallow — draft 0 §5). The translator lowers every operator to a call
step with a **slot index**; the runner's Impl carries the alias pairs —
the {doc}`code` alias-table law, the runner as the one re-pointable
border.

### 5. The translator

| piece | status |
|---|---|
| `flow.lex` | the door exists as an intrinsic (stage 5) |
| `flow.parse` | the door exists as an intrinsic (stage 5) — the tree: modules, types, fields, defs, statements |
| `flow.lower` | **the new work**: the tree to objects — type Impls with field lists, function Impls with step streams, value objects for locals; names resolve through the module tree (inside-out, draft 0 §6) |
| `compose.make` | exists ({doc}`flow` — the doors) |
| `flow.run` | exists — the proof runner |

The first `lower` runs as a floor intrinsic (as the compiler does
today); from then on it is a composed program — the docs/19 ladder on
the band: the translator that translates the translator.

## What is deliberately not in v1

- **Belts and carriers** (draft 0 §10): a later block; the language
  runs without them.
- **Deep copy** (the name is open, draft 0 §12.2).
- **Flattened non-tail recursion** (draft 0 §12.1): tail recursion rides
  the {doc}`flow` continuation — the call step parks, the callee returns
  to the stored pc; nothing grows.
- **`atomic` blocks** (draft 0 §11): the write-set law is the band's,
  not the language's.

## Open (for the owner)

1. The recursion clause's default spelling — proposal: required, no
   default (`recursion none` written out).
2. The deep copy's name.
3. Belt basics (capacity, full/empty ends, the named unit of intent) —
   a later block.
4. Operators and literals beyond the u64 words; strings and arrays as
   first-class objects.
