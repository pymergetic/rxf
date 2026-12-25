# Language — `.rx`, the one language of the band

A program in the rxf language is translated into band objects ({doc}`code` —
*Intrinsic and function*: "a program written in the rxf language is
translated into them; the translator itself is composed of intrinsics").
The language **looks and behaves like Python, and is typed like
C++**. This page is the language: the surface, the objects it lowers
to, the primitives the genesis must ship, and the **naming law** that
keeps every one of them uniform.

The companion sample is `docs/samples/echo.rx` (the surface); the
object dumps in this page are the lowering.

## The surface

```rx
"""Echo: bounce a packet back to where it came from."""

from pymergetic.rxf.types.uint import u16, u32
from pymergetic.rxf.templates import Option

u16 MTU = 1500
"""Largest payload in bytes."""

struct Packet:
    """One datagram."""
    u32 src
    u32 dst
    u16 length

def swap(Packet self):
    """Swap the two addresses in place."""
    u32 tmp = self.src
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

The law of the look:

- **Python outside**: layout by indentation, `def` / `class` / `struct` /
  `import` / `from`, docstrings, comments, variables that refer to
  objects, CamelCase for types, ALL_CAPS for constants. A template is a
  type: its name is CamelCase in text like every other type
  (`Option<Packet>`, `List<Record>`, `Fn<u16(Packet)>`, `Belt<Record>`)
  — lowercase is the band path's spelling (`templates.list`), never
  the text's.
- **C++ inside**: the type before the name everywhere (`u32 tmp`,
  `def u16 checksum(Packet self)`), `<>` for templates, `const` /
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
- **Comments are one hash away from objects**: `#` is presentation, `##`
  is a note object, `### … ###` is a **block note**. `# …` vanishes in
  the round trip — like layout and whitespace, presentation the
  printer never writes back. `## …` lowers
  to a **note** object: a child of the node whose block holds the line,
  unnamed, its text the payload, its place in the parent's bag the
  place it prints back to. `### <first line>` opens a block and a line
  of only `###` closes it: the block lowers to **one** note object whose
  payload is the trimmed block text (leading/trailing blank lines drop;
  the content's relative indentation stays as written; a `##` line
  inside an open block is content — blocks never nest). The canonical
  print form: opener, content verbatim, closer `###`. A note survives
  the round trip byte for
  byte; a hash comment does not survive at all. Docstrings are the
  third kind: `"""…"""` lowers to a **doc** object (below), one per
  node.

## The tier (the object side)

A def's Impl carries `tier.code.word` (caps 8 bit 2): `0` stream —
the lowered body is the step stream the runner walks; `1` native —
a promotion driver emitted the stream to machine code and a later
edition of the same Face carries the binary (flow.md — *The tier*).
The language never spells the tier: it is the OBJECT side of the
band's own upgrade axis — the translator lays `0` (the word absent
reads the same), the driver moves `current` between editions, and
the caller notices only the speed.

## The lowering: text to objects

The text is never the truth: **it is printed from the objects and read
back** — one loop, two doors, one truth on the band. The read door
(`flow.lower`) lays objects for every construct; the print door
(`flow.print`) walks the same objects back to text.

**The round-trip law (proven, round 14 — tests/test_rxf_print.py,
tests/rxf_c/print.c):** the exactness lives on the OBJECT side —
`lower(print(O)) == O`: the printed text, lowered again, lays the
same objects (same count, kinds, names, values, words, step
streams; the ids too, because the lowering is deterministic into
the same band state). The TEXT side is canonical, never
byte-identical: `print(lower(T))` is the canonical spelling of T,
and its equivalence is asserted through the object mirror —
`lower(print(lower(T))) == lower(T)` — plus a construct-level
check (the printed text names the same struct, fields, defs,
constants). The printer is **idempotent on its own output**:
`print(lower(print(O))) == print(O)` as text, byte for byte — the
one byte-exact text law, the printer versus itself. Presentation
(whitespace, blank lines, `#` comments) is the printer's choice,
like layout: the canonical form is 4-space indents, one blank
line between top-level constructs, the module's bag order
(`intrinsic/flow/print.h` names it). A hand-written text lowers
the same way, but only the band it lands in is authoritative.

```{raw} html
<div class="lower-map">
  <div class="lower-lanes">
    <div class="lower-lanes__lane">the text — the surface you write</div>
    <div class="lower-lanes__lane"><span class="lower-lane__arrow">read ⇄</span><span class="lower-lane__arrow lower-lane__arrow--print">⇄ print</span></div>
    <div class="lower-lanes__lane">the objects — the band, one per construct</div>
  </div>
  <div class="lower-rows">
    <div class="lower-src">"""docstring"""</div>
    <div class="lower-mid"><span class="lower-mid__line"></span>1:1</div>
    <div class="lower-objs">
      <div class="lower-obj" style="--lower-kind: var(--lower-kind-doc)"><span class="lower-obj__kind">doc</span><span class="lower-obj__name">doc</span><span class="lower-obj__note">under the module</span></div>
    </div>

    <div class="lower-src">from … import u16</div>
    <div class="lower-mid"><span class="lower-mid__line"></span>ref</div>
    <div class="lower-objs">
      <div class="lower-obj" style="--lower-kind: var(--lower-kind-import)"><span class="lower-obj__kind">import</span><span class="lower-obj__name">import</span><span class="lower-obj__note">refers, never copies</span></div>
    </div>

    <div class="lower-src">u16 MTU = 1500</div>
    <div class="lower-mid"><span class="lower-mid__line"></span>1:1</div>
    <div class="lower-objs">
      <div class="lower-obj" style="--lower-kind: var(--lower-kind-value)"><span class="lower-obj__kind">value</span><span class="lower-obj__name">MTU</span><span class="lower-obj__note">named, immutable</span></div>
    </div>

    <div class="lower-src">enum Dir: …</div>
    <div class="lower-mid"><span class="lower-mid__line"></span>1:1</div>
    <div class="lower-objs">
      <div class="lower-obj" style="--lower-kind: var(--lower-kind-face)"><span class="lower-obj__kind">Face</span><span class="lower-obj__name">dir</span></div>
      <div class="lower-obj" style="--lower-kind: var(--lower-kind-impl)"><span class="lower-obj__kind">Impl</span><span class="lower-obj__name">dir@V1</span></div>
      <div class="lower-obj" style="--lower-kind: var(--lower-kind-value)"><span class="lower-obj__kind">value</span><span class="lower-obj__name">upstream</span></div>
    </div>

    <div class="lower-src">struct Packet:</div>
    <div class="lower-mid"><span class="lower-mid__line"></span>1:1</div>
    <div class="lower-objs">
      <div class="lower-obj" style="--lower-kind: var(--lower-kind-face)"><span class="lower-obj__kind">Face</span><span class="lower-obj__name">packet</span></div>
      <div class="lower-obj" style="--lower-kind: var(--lower-kind-impl)"><span class="lower-obj__kind">Impl</span><span class="lower-obj__name">packet@V1</span><span class="lower-obj__note">the layout</span></div>
    </div>

    <div class="lower-src">&nbsp;&nbsp;u32 src</div>
    <div class="lower-mid"><span class="lower-mid__line"></span>1:1</div>
    <div class="lower-objs">
      <div class="lower-obj" style="--lower-kind: var(--lower-kind-field)"><span class="lower-obj__kind">field</span><span class="lower-obj__name">src</span><span class="lower-obj__note">offset · width · type ref · markers</span></div>
    </div>

    <div class="lower-src">def swap(…):</div>
    <div class="lower-mid"><span class="lower-mid__line"></span>1:1</div>
    <div class="lower-objs">
      <div class="lower-obj" style="--lower-kind: var(--lower-kind-face)"><span class="lower-obj__kind">Face</span><span class="lower-obj__name">swap</span></div>
      <div class="lower-obj" style="--lower-kind: var(--lower-kind-impl)"><span class="lower-obj__kind">Impl</span><span class="lower-obj__name">swap@V1</span></div>
    </div>

    <div class="lower-src">&nbsp;&nbsp;p.src = p.dst</div>
    <div class="lower-mid"><span class="lower-mid__line"></span>stream</div>
    <div class="lower-objs">
      <div class="lower-obj" style="--lower-kind: var(--lower-kind-step)"><span class="lower-obj__kind">step</span><span class="lower-obj__name">call field.set</span><span class="lower-obj__note">the Impl's payload</span></div>
    </div>

    <div class="lower-src">&nbsp;&nbsp;refuse TooLong</div>
    <div class="lower-mid"><span class="lower-mid__line"></span>word</div>
    <div class="lower-objs">
      <div class="lower-obj" style="--lower-kind: var(--lower-kind-refuse)"><span class="lower-obj__kind">status</span><span class="lower-obj__name">TooLong</span><span class="lower-obj__note">the run ends refused</span></div>
    </div>

    <div class="lower-src">Option&lt;Packet&gt;</div>
    <div class="lower-mid"><span class="lower-mid__line"></span>1:1</div>
    <div class="lower-objs">
      <div class="lower-obj" style="--lower-kind: var(--lower-kind-type)"><span class="lower-obj__kind">type</span><span class="lower-obj__name">option&lt;packet&gt;</span><span class="lower-obj__note">same args, same object</span></div>
    </div>

    <div class="lower-src">## …</div>
    <div class="lower-mid"><span class="lower-mid__line"></span>1:1</div>
    <div class="lower-objs">
      <div class="lower-obj" style="--lower-kind: var(--lower-kind-doc)"><span class="lower-obj__kind">note</span><span class="lower-obj__name">note</span><span class="lower-obj__note">a child in the parent's bag — prints back as ##</span></div>
    </div>

    <div class="lower-src"># comment</div>
    <div class="lower-mid"><span class="lower-mid__line"></span>—</div>
    <div class="lower-objs">
      <div class="lower-obj" style="--lower-kind: var(--lower-kind-doc)"><span class="lower-obj__kind">—</span><span class="lower-obj__name">presentation only</span><span class="lower-obj__note">never written back — layout and whitespace are the same</span></div>
    </div>

    <div class="lower-doors">
      <div class="lower-doors__cell">
        <span class="lower-door">flow.lower — the read door: text → tree → objects</span>
      </div>
      <div class="lower-doors__cell"></div>
      <div class="lower-doors__cell">
        <span class="lower-door lower-door--print">flow.print — the print door: objects → text</span>
      </div>
      <div class="lower-foot">Both doors are band programs, not a host tool: they run on every seat the same way, and the translator ladder (below) grows them from the floor's own lex/parse doors.</div>
    </div>
  </div>
</div>
```

| the text | the objects |
|---|---|
| the file | a **module** node in the tree (no `module` line — the place is the path) |
| the docstring | a **doc** object under the module |
| a `## …` line | a **note** object under the node whose block holds the line |
| a `### … ###` block | one **note** object: the trimmed block text is the payload (the round-trip law holds on the objects) |
| a `# …` line | nothing — presentation, like layout and whitespace |
| `import` / `from` | an **import** object per name, *referring* to the node it names — never a copy |
| `u16 MTU = 1500` | a named value object under the module, immutable |
| `struct Packet:` | a **type Face** + its first **Impl** (the edition = the layout) |
| a field line `u32 src` | a **field object** under the type Impl: offset, width, type reference, markers |
| `def swap(Packet self):` | a **function Face** + its first **Impl** |
| the body | the Impl's payload: the **step stream** of {doc}`flow` |
| a local `u32 tmp` | a `value.make` step at the head of the stream; the symbol table is the stream's own slots |
| `self.src` | a **field step**: the offset resolves from the type Impl *at translate time* |
| `p.swap()` | a **call step**, target = the Face id — the live bind |
| `if` / `elif` / `else` | **branch steps** — the chain lowers to nested branches: each arm's else index points at the next arm's condition steps; the last arm's else is the code after the chain |
| `while` | **branch steps + a jump back** (then / else indices; the loop's exit is a branch back — no new step kind: the branch reads the condition, the jump closes the cycle) |
| a number literal | a translator **value object** under the def's Impl, its payload word the number (decimal or 0x-hex); conditions and returns read it |
| `NAME.attr.attr2` | a **field.get chain**: the head reads the member, the tail reads through it (a member read through a member reference) |
| `NAME(args)` | a **call step** to the callee's Face (the live bind); `recursion tail` rides the continuation — nothing grows |
| `Fn<SIG> NAME = def` | a named value object whose payload word references the function's **Face id** (a bare binding — `Fn<>` in a TYPE position is still refused) |
| enum members | **value objects** under the enum's Face: the member's payload word is its number (language.md's naming law — `Dir.upstream` resolves to the member object) |
| `refuse TooLong` | the status word into the status object; the stream ends refused |
| `Option<Packet>` | an instantiated type object — same arguments, same object |
| `class Echo:` | a type **Face** + its first **Impl** (layout.width + the field pairs) whose **type.face names the class catalog Face** (`pymergetic.rxf.types.class` — what an object IS); the fields carry markers and defaults (`default.<field>` value objects under the Impl hold the declared words) |
| `class Echo(Base):` / `class Dual(Base, Echo):` | round IN — the **bases clause**: every base resolves at build time through the module scope (the same resolution a field type walks; a base defined later in the same module refuses — the streaming law, no forward references), the Impl carries `inherit.bases.count` N and its N Face+Impl pairs ride FIRST in the pairs span, and every base Impl's `inherit.reverse.count` increments in the same transaction (a base that fails mid-walk undoes the increments — no half inheritance). The cap is 4 bases; the print spells the clause back (`class Echo(Base1, Base2):`, the names CamelCased from the tree) |
| a class field `static u32 created = 0` | a **field object** with `layout.marker` (const 1 / static 2 / weak 4) and the default word; a class/struct-typed field is a **reference** (an id word of 8 bytes) |
| a nested `class Stats:` | a type Face under the OUTER class's Impl (the tree law: a nested definition is a node) |
| a method `def swap(Echo self, Packet p):` | a function Face under the class's Impl; `self` rides the argv bind like every parameter |
| `self.method(p)` | a **call step** on the method's Face, the base as the first argv word |
| a nested `def span(Packet q):` | a function Face under the OUTER def's Impl (a nested definition is a node, not a closure) |
| `Packet(src, dst, 0, direction)` | the **constructor-as-make**: an instance object (the type's field defaults as the payload) + **field.set steps** writing the args at run time; a holder literal temp carries the instance's id (the reference law) |
| `copy(p)` | a **value.copy slot call** — the shallow copy: the words copied, the refs shared |
| `none` | the **none value object** (the empty Option): a module child auto-laid on first use |
| `### … ###` | one **note** object: the trimmed block payload (the print form spells the opener, content, closer) |
| `recursion none` | a named value object under the function Impl; the call graph derives the rest |

The body of `swap` as steps (the {doc}`flow` word format):

```
step 0: call  field_get(p, offset 0)  -> tmp     # u32 tmp = self.src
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
| scalar type | the band's width token — one set for every reader | `u16` (`pymergetic.rxf.types.uint.u16`) |
| template | a noun under `templates`, CamelCase in text like every type, instantiation by `<>` | `pymergetic.rxf.templates.option`, `Option<Packet>` — and `templates.list`, `List<Record>` |
| constant | ALL_CAPS in text, a value object in the band | `MTU` |
| refusal word | CamelCase, a named value object under the module | `TooLong` |
| doc | a **doc** object under its node, one per node | the module's docstring |
| note | a **note** object in the parent's bag — `##` in text, `#` never lowers | a `##` line |
| recursion clause | a named value object under the function Impl | `recursion = 1` (`tail`) |
| field | lowercase like the text, its object carries offset/width | `src` |
| marker | the closed set, lowercase | `const` `static` `weak` |

Where the seed already follows it (`pymergetic.rxf.types.source` — a
type Face), the language joins the same tree — **no second namespace**.
The scalars land under the width modules the seed already ships
(`types.uint.*`, `types.int.*`, `types.float.*`):

```
pymergetic.rxf.types
├─ object        (existing — the root of the catalog chain)
├─ source        (existing)
├─ binary        (existing)
├─ run           (existing)
├─ uint          (the genesis ships these)
│  ├─ u8  u16  u32  u64
├─ int
│  ├─ i8  i16  i32  i64
├─ float
│  ├─ f32  f64
├─ bool
└─ none

pymergetic.rxf.templates
├─ option        Option<T>
├─ list          List<T>
└─ fn            Fn<u16(Packet)>
```

## The primitives the genesis must ship

The language does not define them: it **assumes they exist**, and
the genesis of an image creates them before the first line of any
program is read.

### 1. The scalar types (the genesis objects)

Each scalar is a type Face + Impl whose Impl carries the **type family**
of words (below): `layout.width` (the Impl's word), no fields. Numbers are
immutable value objects; a typed slot holds them inline.

### 2. The `layout` caps family (the band-format work)

The member registry lives **on the band**, not in the compiler's call
(the compiler reads it like the include lists: Impl metadata, never
headers — {doc}`code` — the include law). The words sit on **caps
byte 5**, beside `ring.inst.*` — a new family `layout`, one name per
bit, every name three parts (`<family>.<role>[.<part>]` — the
field-path law of {doc}`object/caps/index`). The name separates the
two jobs of `type` on caps 1: `type.face` / `type.impl` say **what an
object is**; `layout.*` says **what a type or a field declares** —
the same pin, a different question, never the same family twice:

```
caps 5 bit 0   ring.inst.prev      word: previous instance in the ring
         bit 1   ring.inst.next      word: next instance in the ring
         bit 2   layout.width          word: the value's width in bytes (type Impl)
         bit 3   layout.field.count    word: N, then N pairs of field object id
                                     and byte offset after the last word
         bit 4   layout.offset         word: this field's byte offset (field object)
         bit 5   layout.ref.face       word: Face id of the declared type (field object)
         bit 6   layout.ref.impl       word: Impl id of the declared type, pinned at
                                     lower time (field object)
         bit 7   layout.marker         word: the closed set as a bitmask
                                     (1=const, 2=static, 4=weak) (field object)
```

| word | on | like | meaning |
|---|---|---|---|
| `layout.width` | type Impl | a plain word | the value's width in bytes |
| `layout.field.count` | type Impl | `inherit.bases.count` — a word, then the list | how many fields; the pairs follow the last word in bit order |
| (the field list) | after the last word | the count-then-ids rule | pairs of **field object id** and **byte offset** |
| `layout.offset` | field object | a plain word | this field's byte offset in an instance |
| `layout.ref.face` / `layout.ref.impl` | field object | `type.face` / `type.impl` — the same pin, pointed the other way | the declared type, Face for identity and Impl pinned for layout |
| `layout.marker` | field object | a plain word | the closed set: const, static, weak |

**A width lives once**: on the type Impl. A field does not copy the
width of its declared type — a reader follows `layout.ref.impl` one hop
and reads `layout.width` there. Two places for one number would drift;
one place costs one hop the reader takes anyway (it checks the pin).
The offset on the field and the offsets in the Impl's field list are
the same number seen from both ends — the back-wire law again.

Every field is also a **child object** of the type Impl (the tree law):
it carries its own offset, its type reference, its markers — a reader
holding one field finds the type without any list ({doc}`code` — the
code graph's back-wire law, applied to layout).

**Why caps 5, and what that costs.** Caps 1–4 are full (eight named
bits each) and caps 6–7 belong to the special bytes (band, code): the
layout words would push every struct and every composed function onto
the extension — the opposite of "everyday objects never pay the
extension". Caps 5 is the one everyday byte with room. Naming its
free bits amends one standing promise: {doc}`object/caps/bit-map`
said free bits of known bytes stay 0 forever. Caps 5 keeps the
mechanism — a bit this grammar does not name must be 0, and a reader
that knows fewer bits refuses a set bit it cannot read
(`named_mask`) — but the *set* of named bits grows: an old reader
meets `layout.width` and refuses that one object, never the band. No
other everyday byte opens its free bits this way; the promise stays
for every byte but this one. The seed ships the scalar widths
(round S1 — {doc}`seed`): every scalar type Impl of the seed band
carries its `layout.width` word today.

### 3. The template doors

`Option<T>`, `List<T>`, `Fn<sig>`: Faces whose Impls hold the parameter
list; a **template.instantiate** door lays the instantiated type — same
arguments, same object. The genesis ships `none` (the empty Option).

**Built (round 17).** The lowering carries the instantiation law
itself: the first `Option<Packet>` in a type position resolves
through the shared type resolver (scalars, module structs/classes,
then the template route) and lays the instantiated type — a Face
named by the argument types (`option<packet>`, the lowercase
spelling) whose Impl carries the parameter type's Face id in
`layout.ref.face`; the second use finds the SAME object (the
spelling table pins it — same arguments, same object). The import
resolves against the band's templates tree (the naming law: the
text's CamelCase Option walks the band's lowercase `option`).

### 4. The operator doors

**Built (round 15).** One intrinsic per operator (the fn dialect's
"every operator one leaf call" carried up): `word.add`, `word.sub`,
`word.mul`, `word.div`, `word.mod`, `word.lt`, `word.gt`, `word.le`,
`word.ge`, `word.eq`, `word.ne`, `word.not`, `word.neg`,
`field.get`, `field.set`, `value.copy` (shallow) — the
`intrinsic.op` cluster ({doc}`intrinsics` — the operator doors),
one leaf per operator. The translator lowers every operator to a
call step with a **slot index**; the composed Impl carries the
alias pairs (`code.alias.count`) — the {doc}`code` alias-table
law, the runner as the one re-pointable border.

The doors the genesis must ship are real: each door's binary is
its own unit text emitted by the floor compiler (the body-split
law of {doc}`intrinsics` — the runner resolves ids and places,
the door does the word arithmetic), and a re-point — a new
edition of a door plus one `current` move — changes what every
program naming the slot answers, with the lowered bytes
unchanged.

### 5. The translator

| piece | status |
|---|---|
| `flow.lex` | the door exists as an intrinsic (stage 5) |
| `flow.parse` | the door exists as an intrinsic (stage 5) — the tree: modules, types, fields, defs, statements |
| `flow.lower` | **built (round 17 — the full tour, no cuts)** — `intrinsic/flow/lower.{c,h}`: the text to objects, the whole tour vocabulary of `docs/samples/echo.rx` — the multi-line docstrings (embedded blank lines included), the notes, the referring imports, the named consts, the **enum** (a type Face + its Impl, the members as value objects under it), the struct (Face + Impl with `layout.width` + the field pairs + the field objects), the defs (Face + Impl whose payload IS the step stream; frame objects under the Impl; the operator slots carry the field/word calls; the param frames carry `layout.ref.face` typing them; an undeclared refusal word auto-lays as a named value object), **the elif chain** (nested branch steps with then/else indices), **the while loop** (the exit IS a branch back — a JUMP closes the cycle; no new step kind), the numbers (decimal and 0x-hex literals as translator value objects), the arithmetic folds with C precedence and parens, the composed **calls** (the live bind; `recursion tail` rides the continuation), the bare **`Fn<SIG> NAME = def` binding** (a value object whose payload names the def's Face — never an instantiation), and the double member paths (`self.stats.seen` — a field.get chain). The constructs outside the tour still refuse with the word that names them: class, template instantiation (`Fn<>`/`Option<>` in a type position), the constructor call and the copy builtin (the instance-allocation shapes), an unresolved import (the net.slip law: the import IS the version requirement) | ROUND 17 adds: the **class** (a type Face + Impl whose type.face pins the class catalog; markers; defaults; the nested class; methods with self on the argv), the **template instantiation** (the shared type resolver lays option<packet> — same arguments, same object), the **constructor call** (the instance-as-defaults + run-time field.sets), the **copy builtin** (value.copy — shallow), the **method call** (self.method(args)), the **nested def** (a Face under the outer def's Impl), the **none literal**, the **expression statement**, and the **block note** (### … ###, the trimmed payload) ROUND 18 adds: the **else arm** (the colon may hug the head word — the same law as if/elif/while), the **arm breaks** (a matched arm's body jumps past the chain instead of falling into the next arm's condition — the tour's arms always returned, the fall-through never showed), the **multi-table pair append** (the writer follows the ring's growth law — the seed band plus the translator's own family names every object), and the **selfhost room** (the door's caps grew so it can lower its own successor: lines 200->1024, nodes 160->1024, locals 32->160, stream 512->1024, the scratch 2->8 KiB)
| `flow.print` | **built (round 17 — the mirror)** — `intrinsic/flow/print.{c,h}`: the objects back to text, the same constructs, the same order, ONE canonical form (print.h names it: 4-space indents, one blank line between top-level constructs, bag order). The round trip is proven on the objects — `lower(print(O)) == O` — and the printer is idempotent on its own output (byte-exact, the printer versus itself); the printed text is the canonical spelling of the tour, equivalent never byte-identical to the hand-written form. Round 16 adds the mirrors: the while line, the elif chain (reconstructed from the else indices), the enum block, the Fn binding's SIG, the param types through the frame pins, the parenthesized folds (the grouping the stream's shapes carry) and the DECL types (the frame's `layout.ref.face`) | Round 17 adds the mirrors: the class block (the markers, the defaults, the nested class and methods inside), the ctor call spelling, the copy builtin, the none value, the enum member path, the block note's opener/content/closer
| `pymergetic.rxf.selfhost.lower` | **THE SELFHOST (rounds 18-19, rungs 1-4)** — `src/pymergetic/rxf/selfhost/lower.rx`: the translator's own read door IN the rxf language, lowered onto the band by the floor C door (the last external use — rung 2) and runnable as a composed program: the entry def `lower` walks the fresh text (a Node chain, eight bytes per word) and lays the family's semantic facts as RECORDS (the staging law: a composed function cannot mint ids or lay objects — its only verbs are the operator doors and live calls, so the family answers as a chain of Node records in the floor door's own mint order; the lay of real objects is the composed writer's work, the next rung). ROUND 19 — THE DEF-BODY RECORDS: a def body now lowers to MINT records (kind 12: the frames the C door mints — the reserved pair ordinals 0/1, the params 2.., then the locals and translator temps at first use, exactly the door's frame law) and STEP records (kind 13: the stream words in pc order, speaking ROLES — mint ordinals, const/field/def table indexes, the operator slots; ids are per-band, never baked in a text). The statement grammar carries: local decls (a path SINKS into the local — the door's copy propagation), field writes (field.set with the base role, the attr's table index, the value, the status), calls (the callee's def table index, the argv roles, the dropped result temp), returns (the copy into the status), refuse (the word auto-lays as an R_REF record — the door's refuse_word_lay law), if/elif/else chains (the four-word branch records, the else patched at the chain's close — the door's own law), and while (the condition at the top, the branch, the back jump at the loop's close). THE HONEST CUT (round 19): the composed ENTRY RUN lays the module-level records and the def-head records (frames + mints) and the statement PIECEWORK runs each statement walker composed (parse_stmt lays the door's field.set shape), but the full entry stream through the def bodies stalls in the runner's dispatch tree inside the first def's body (the c=34 stall) — **the next rung names the fix; the C door lowers what the composed run cannot yet walk end to end**. THE LAWS ROUND 19 TAUGHT THE FLOOR: the door pairs at most EIGHT arms in one if/elif chain (the nine-arm dispatch refused — the arms split into halves); a guard def carries at most SEVEN bare-if guards; the grown pair-table's tail SELF-LOOPS (a zero next at a non-root table refused the third growth — the ring closes on itself, and save.c reads the self-loop as the close); the make scratch holds the largest object the door lays (the grown tables doubling to 128 KiB); and the door's own caps grew again for its successor (lines 2048, nodes 2048, fields 32, symbols 1024, texts 32768, etoks 8192) | ROUND 20 — THE STAGING LAW RETIRES: the composed entry run walks the def bodies END TO END (the c=34 stall root-caused and dead: the floor's block-range walk dropped a NESTED block head — a sibling if/while at a deeper indent broke the body walk and the outer arm laid empty; the chain-pairing scan paired a NESTED else as the outer chain's arm — the containment check now comes first; the composed walkers stop at the record pool's free tail (kind 0) and ride LOOPS not tail recursion past the continuation cap; the lookups bridge the fold slots into the save slots; the statement walk folds the line's tail into the rvalue; a DIGIT guard keeps name rvalues out of the number fold; the per-kind name-length compare and the 1-based table indexes heal the symbol lookups; the line cursor's at/len grew to size_t — the door's own text crossed the 64 KiB uint16 wrap and every docstring past the bound lost its closer). The whole CHAPTER lowers composed: both defs' mints and steps, the branch chains, both refuse words — the C door not in the loop. The door's own caps grew again for its successor (lines 4096, nodes 4096) | ROUND CX — THE COMPOSED CONSTRUCTS: the last subset gap between this door and the C door closes — the CLASS block (a mode-3 body walk: the R_CLASS head record with the depth and the body indent, the field lines with the MARKERS (const 1, static 2, weak 4 — the closed set, the packed-word compare), the DECLARED DEFAULTS (a number, the word 'none'), the NESTED CLASS (the owner stack chained through the records' own w2 links — the close pops the owner through the chain), the METHODS (def records under the class, the owner index riding w6, the method close at the class's body indent), the class/const dispatch split at the 'c' byte (the second byte decides), the ctor/copy/template rvalue decls ('TYPE NAME = Packet(args)' — the instance mint (flavor 4) BEFORE the holder (flavor 5, the instance's ordinal in w2), the field.sets on the holder, the holder's copy into the local; 'copy(x)' — the builtin's two-group shape; the CALLEE-CLOBBER LAW: the paren arm saves the word1 callee to w16 first, the decl restores it for the mint's type), the TEMPLATE spelling in type position (Option<Packet> — the two-word packed type riding the mint's w5/w4), the IMPORT PATHS (the templates import beside the uint — the path flag rides the record's w7; THE PEEK LAW: the 'i' probe never consumes the follower), and the CENSUS moved (the family grew to 7411, the root's index room doubled again 8192->16384 — the K1 law). THE STREAM ROOM: the door's per-def stream cap doubled twice 1024->4096 (the print's class spellers cross it). THE HONEST CUTS: the block note (### ... ### — the scratch's 24 words cannot host a 56-byte payload plus the trim registers without colliding with the class/def walks' own; the C door lays it, the composed walk continues past it, the next round grows the record protocol), the class-body statements (a class body never carries statements — the C door's own law), the depth-3 nesting (classes inside nested classes) |

| `pymergetic.rxf.selfhost.print` | **THE SELFHOST (rounds 18-19, grown round 22 — the def bodies)** — `src/pymergetic/rxf/selfhost/print.rx`: the print door's own logic in the rxf language, lowered beside lower.rx. ROUND 22 — THE COMPOSED ROUND TRIP, FULL SUBSET: the entry def walks the family records and spells the WHOLE chapter back — the module level (the docstring's own n bytes across the fold's seven words, the imports, the notes `## payload`, the consts, the struct family with its doc and fields at the canonical indents) and the DEF BODIES: the local decls (`u32 tmp = self.src` — the SUNK get with the DECL's TYPE from the mint's w5/w6; the literal `u32 t = 5`; the bare name `u32 i = n`), the field writes (`self.src = self.dst` — the get-fed temp; the value by role), the if/elif/else chains (the branch's else index pops the depth — the arms are siblings; the arm-break jump's sentinel 99999999 patches at the chain's close; the else block rides the popped level), the while (the look-ahead law: a later JUMP targeting the region's start spells the head — `while a.n < 100:`), the refuse (the REF record's own id names the record; the record carries the word), the returns (the sunk get `return p.length`, the named frame, the literal, the implicit silent), and the bare calls (`twice(v)`) with the callee's name from the def table. THE LAW (proven, round 22 — tests/test_rxf_selfhost22.py): the printed text matches flow/print.c's canonical output for the same records BYTE FOR BYTE on the whole subset (the print twin's fingerprint — round 19's lower fingerprint answered); the object side holds (lower(print(O)) == O — the canonical re-lowered answers the same record chain); the printer is IDEMPOTENT (the canonical spells itself, a third pass byte-exact). THE HONEST CUTS (the twin law — the constructs the composed lower refuses refuse here too): the arithmetic assigns in statement position (`i = i - 1` — round 19's grammar carries arithmetic in CONDITIONS only), the double paths (`a.b.c`), the notes longer than the record's 56-byte fold room. THE RECORD-SIDE LAWS the round taught (all documented in the sources): the redecl law (a local declared once per def — the floor door's redecl-assign loses the sink copy for a call rvalue), the literal-save law (the decl's number word saves before the local's mint lay), the fold-word reset (a tail that never resolves leaves the fold word behind), the then-index guard (the close walks hold their patch to the chain's own branches — a copy's argc word wears the branch head's shape), the post-close guard (the def-line dispatch never parses the next def's head as a statement), the return-type head split (the def record's name is the LAST WORD after the final space), the temp-name law (a path's temp mint carries NO name), the stale-scratch law (the return's digit guard consults the fold, never the scratch's path save), the def-doc flag's field (the mark rides w7 — the doc fold lays bytes 32..39 into w3), the eight-byte cap (a name longer than eight bytes rides the two-word packed spelling — pow256(8) wraps to zero and the division is the FPE), the sentinel law (the arm-break jump's unpatched target rides 99999999 — a zero collides with the while's back edge whose live target can be pc 0), the direct compare (the symbol lookups read the fold's own words — the w13 save-slot bridge clobbered the while's loop marker), the EOF dot law (the canonical text has no trailing newline; the EOF arm preserves the return's dot flag), and the while look-ahead | ROUND CX — THE COMPOSED CONSTRUCTS' SPELLERS: the class family walks the records — the head, the docstring (the nest law: the doc at the class's indent+1), the field lines (the markers through div/mod — the subset carries no bitwise AND; the two-word types Option<Packet>; the whole-default law: '= 0' IS declared), the nested classes INLINE (THE NO-SELF-RECURSION FRAME LAW: the composed runner rebinds an Impl's own frames on re-entry — the recursive walk flattened to one loop with an owner/depth pair), the methods at the C door's own nest (the children spell at nest 1), the ctor pattern's reconstruction (the ctor_scan: N field.sets on an unnamed holder + the copy into a named local -> 'TYPE name = Type(args)'; the body walk JUMPS past the whole pattern), the copy builtin's two-group spelling ('TYPE name = copy(x)' — the temp's feeding copy of a named frame), the templates import (the record's w7 path flag names the path), and the note payload's own pair-law walk (the REDECL LAW relearned: the two payload loops renamed their locals after the redecl dropped the r.n sink) |

| `pymergetic.rxf.selfhost.writer` | **THE COMPOSED WRITER (round 20, rung 6)** — `src/pymergetic/rxf/selfhost/writer.rx`: the staging law's retirement. The entry def walks the record chain the composed lower laid and answers REAL BAND OBJECT IDS: each MINT record draws an id from the POOL REGISTER (P2A's placeholder mint — the register the composed writer was born for) and lays a frame value object through the take law (the drawn placeholder's id names the real object, the pair flips); each STEP record resolves its ROLE words (mint ordinal -> the drawn id, the register's own arithmetic) into the Impl's stream chain; the def records open and close the def families (the Impl lays with the stream as its payload). ROUND LX — THE LAY DOORS' OWN BINARIES (the answer-stub bridge RETIRES): the writer IMPORTS the lay doors' Faces (`pymergetic.rxf.intrinsic.index.mint_pool`, `pymergetic.rxf.intrinsic.band.write`) and its CALL steps name the DOORS' OWN FACE IDS. ROUND DS — THE HONEST SEQUENCE (`lay_one`): the writer imports take and save beside mint_pool and write, its lay path spells write (the frontier's in/out word, the pointer args riding world.offset + the template's place), take (the pair flip), save (the freeze) — run_of(None) answers the whole lay, the runner's door shape serving every door (flow.md — The door target) — the floor lower resolves an imported callee (the alias law's FACE resolution: the import object's type.face names the band Face, the stream's CALL target carries it), no stub defs, no test re-point. The doors ride the seed tree as first-class objects (Face + Impl + Source + Header + one binary per arch — seed.md's LX paragraph, ids 518-538); band.write's unit text fits the floor compiler's subset (the LX rewrite spells its C semantics in the subset's constructs — the first six-argument door the emit ever spilled, the r8/r9 REX law emit.c carries since), so its Impl rides a REAL x86_64 binary the seed build compiles; mint_pool/fill/take spoke the bitwise AND and the word stores the subset did not carry, so their binaries kept the signature and the LX stand-in (answer_for — round 11's own law: the stand-in keeps the doors not yet on the band) answered through the REAL C doors, resolving the door Impls through the band's own words — never a re-point. ROUND BX closes mint_pool's cut: the subset carries the bitwise words, the door's Impl rides a REAL x86_64 binary whose CALL slots resolve through the alias pairs on the Impl, and the stand-in's mint_pool arm is a thin trampoline over the band's own bytes (fill/take keep the host C doors until their bodies join the subset). The literal store (n_put, the bridge's third arm) retired with the bridge: the literal word rides the RECORD (the composed lower's own answer — the print twin reads the mint's words from the records), the laid frame object carries its identity word. The fingerprint, object-side: the composed path (lower -> writer) lays the same family the C door lays for the same text — the same stream shapes (CALL/get/get/set/set/RETURN), the roles resolved the same way |
| `compose.make` | exists ({doc}`flow` — the doors) |
| `flow.run` | exists — the proof runner (the live bind: round 12); round 18's proofs run the composed translator's entry def through it — THE BAND TRANSLATES WITHOUT THE C DOOR IN THE LOOP |

The first `lower` runs as a floor intrinsic (as the compiler does
today); from then on it is a composed program — the docs/19 ladder on
the band: the translator that translates the translator. ROUND 18
CLIMBS THE LADDER: the .rx sources exist, they ride the seed band
(pymergetic.rxf.selfhost.{lower,print} — module Faces whose composed
defs resolve), their entry defs run as step streams through the
runner — the cursor idiom (a local holding an object id, the field
doors reading and writing through it) is the composed parser's whole
engine — and the module-level records they lay match the semantic
facts. THE GRAMMAR LAWS THE COMPOSED TRANSLATOR TAUGHT THE FLOOR: a
while body carries no branch (the floor's block walker ends a loop
body at a block head — every decision rides its own def, called
from the loop); every callee lays before its caller; the parser's
byte is pre-read (the loops fold what st.c holds, then read the
next). ROUND 19 CLIMBS AGAIN: the def bodies lower to records
(mints + steps, the door's own shapes), the statement walkers run
composed, and the floor learned the arm-cap and ring laws the grown
grammar taught. ROUND 20 CLOSES THE CIRCLE: the composed entry run
walks the def bodies end to end (the stall was the floor's own
nested-block-head pairing bug, not the runner's), and the COMPOSED
WRITER retires the staging law — a band that carries lower.rx +
writer.rx translates .rx text into REAL OBJECTS with no C door in
the loop (the lay doors ride the answer_for stand-in this rung; the
next rung wires them onto the band as round 15 did the operators,
then the seed carries the translator — rung 7). RUNG 7 — THE SEED
WIRING (round 21) closes the ladder's wiring axis: the seed tree
gains `pymergetic.rxf.selfhost` (the module + the lower/print/writer
submodules + their three Sources, ids 511-517 — seed.md's round-21
paragraph), the builder lowers the three .rx texts through the
floor door ONCE at build time and the family rides the STDLIB
section ("composed programs the image ships as content" — the
anchor room round S3 reserved, grown into exactly as intended):
a band that carries the seed can lower, print and lay .rx text
entirely from within (tests/test_rxf_seed_band.py's round-21
proofs: the modules resolve by find, the Sources read back byte
for byte, pow256(3) runs from the seed band and answers 256^3).
The docs' "last external use" sentence retires into THE HONEST
LAW: the seed build lowers once, every later band (editions,
upgrades) lowers through the composed path (rung 6's writer).
The selfhost's own regression tests (rounds 18-20) ride the
SEED's family the same way — the pre-rung-7 builders re-lowered
the sources onto the band at test time; post-rung-7 that second
lay was test waste on a band that already carries the family
(the tests' build_selfhost_band answers the seed's own tree).
ROUND 22 CLOSES THE PRINT'S RUNG: the composed print's full
round trip is proven (the def bodies spell back byte-identical to
the C door on the subset; the object side and the idempotence
pin with it). ROUND LX CLOSES THE LAY DOORS' RUNG: the doors
carry their own Impls and binaries on the seed tree (the
operator-doors precedent — band.write's is REAL, the compiled
subset unit), the writer names them through the alias law's FACE
resolution, and the no-re-point law is proven from both seats
(the write binary's use.count pins +1/-1 around every lay, the
answers match the C door byte for byte; the C seat mirrors).
The remaining rungs: the arithmetic assigns in
statement position (the while bodies' laws), the double
paths (the print's fold-through), the BLOCK NOTE's composed
fold (the scratch's word budget — round CX's honest cut: the
C door lays the note object, the composed walk continues
past it), and the doors the subset
still refuses (fill/take's bodies — the emit's growth, then
their binaries join the seed the same law band.write rode).
ROUND BX closes mint_pool's: the subset carries the bitwise AND
on values, the address-of-member and the word store through a
u64 pointer param; the mint_pool rewrite rides them, its Impl
carries a REAL x86_64 binary, and the CALL slots resolve
through the alias pairs on the Impl (the real bridge dispatches
each slot to the callee door's C ABI — the LX stand-in's arm
becomes a thin trampoline over the band's own bytes).

## The versioning of the language

The band versions **objects**: a Face keeps the stable name, an Impl is
one edition, `version.face.current` names the live one
({doc}`object/caps/version`). The language itself has no version
number anywhere — and that is a law, not an omission: **the version of
a text is the set of editions it lowered into**. A program does not
carry `language = 2026.3`; its module objects name their Impls, and
those Impls *are* the version. Two bands that hold different editions
of `flow.lower` are two bands at different language levels, and the
difference is walkable: the Impl ring (`version.impl.prev` / `next`),
object by object.

That answers portability. Ids are per-band (`identity.me`), never
portable across images — but a text is portable precisely because it
carries **no ids**: names only. What crosses bands is the path
(`pymergetic.rxf.types.uint.u16`), and each band resolves it against
its own catalog. A text plus a target band is a complete, checkable
pairing: the read door resolves every path against that band and
refuses on the first name the band does not hold
(`NoModule`/`NoName` — the refusal word is the path).

| question | the band's answer |
|---|---|
| "which language is this text?" | the editions its module objects name — not a number |
| "does this text run on that band?" | the read door says so: it resolves every path against the band and refuses on the first miss |
| "a text from an older band?" | lowers into the newer band as long as every path it names exists there; layout editions stay pinned per instance |
| "a text from a newer band?" | refuses at the first unknown name — the same word, no version parser needed |

The one place a version word is allowed: a **requirement line**, not a
version statement. `from pymergetic.rxf.types.uint import u16` *is* the
requirement — the import is the version. If a door later needs a floor
at least as new as the one it was written against, the requirement is
a named value object in the band (the same mechanism as `MTU`), not a
new language construct: the genesis ships `pymergetic.rxf.floor` as a
value object, a door compares, and the refusal word names the missing
piece. No second version vocabulary — the edition ring is the only
versioning the band has, and the language inherits it.

## What is deliberately not in v1

- **Belts and carriers**: a later block; the language
  runs without them.
- **Deep copy** (the name is open).
- **Flattened non-tail recursion**: tail recursion rides
  the {doc}`flow` continuation — the call step parks, the callee returns
  to the stored pc; nothing grows.
- **`atomic` blocks**: the write-set law is the band's,
  not the language's.

## Open

1. The recursion clause's default spelling — proposal: required, no
   default (`recursion none` written out).
2. The deep copy's name.
3. Belt basics (capacity, full/empty ends, the named unit of intent) —
   a later block.
4. Operators and literals beyond the u64 words; strings and arrays as
   first-class objects. Round 17's honest cut: the tour's arithmetic is
   u64 — the string and array **literals** (a bytes-like value object
   whose payload IS the bytes; an array of T-shaped words whose width
   comes from T's `layout.width`) and the operators on them stay out;
   the door refuses an operator on a non-word with the word that names
   it. The payload-shape decision is settled in lower.h (a value object
   with the payload = the bytes, type.face = the string Face of the
   seed's catalog — id 16); the implementation is the round-18
   selfhost's baseline.
