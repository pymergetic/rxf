# Source, header and binary

Code lives on a function Impl. A type Impl holds layout and no code.
`pymergetic.rxf.types.object` is a type Face. `pymergetic.rxf.intrinsic.init`
is a function Face of the floor kind (an *intrinsic*, see the section
below). Only the function Impl names source, headers and
binaries.

A reader that holds one text object sees what it is from `type.face`:
{doc}`object/types/face` «source» is a unit, «header» is a header.

## Faces

| Face | Path | Object |
|---|---|---|
| source | `pymergetic.rxf.types.source` | unit text, from `.c` |
| header | `pymergetic.rxf.types.header` | header text of a function, from `.h` |
| binary | `pymergetic.rxf.types.binary` | PIC bytes for one architecture |
| run | `pymergetic.rxf.types.run` | one run: the machine stack an **intrinsic** runs on — the exception, not the rule |

Source and header are both text. They are two Faces because a lone object
must show its role. A flag beside one Face would say the same thing twice:
the Face already says what an object is.

## Intrinsic and function

Both are Faces and both carry code — but they are two kinds of code.

An **intrinsic** is the floor. Its unit is C: source and headers from
the filesystem, compiled by the compiler *as a program* into one Binary
per architecture. An intrinsic never resolves names at run time: its
unit calls through **slots**, and an **alias table** on the intrinsic
Impl maps every slot to the Impl it calls. The binary holds slot
numbers; the band holds the mapping — readable, checkable, and
re-pointable without touching the binary. The slot points at an Impl,
never at a Face: the table pins the exact edition, the same way
`type.impl` pins an instance.

| | intrinsic | function |
|---|---|---|
| unit | C, `intrinsic/core/init.c` | none — a composed body |
| headers | its own `.h` | the headers of what it calls |
| binaries | one per arch, from the compiler | none of its own |
| calls | slots + alias table on the Impl | call steps in the band |
| stack | yes — a run per call, the exception | none — stackless |
| built by | the compiler, as a program | a writer, or a translator from the rxf language |

A **function** is composition. Everything above the floor is built out
of calls: a writer lays the call steps onto the band from outside, or a
program written in the rxf language is translated into them. The
translator itself is composed of intrinsics. A function Face carries
the same name/version/Impl axis as every other Face; its body lives in
the words of its Impl, not in a Binary.

Both live under their module path: the floor is
`pymergetic.rxf.intrinsic.*` — split into the cluster submodules
`core`, `index`, `band`, `alloc`, `edition`, `compiler`, `bootstrap`,
`compress`, `run` ({doc}`intrinsics`) — and `pymergetic.rxf.compiler.*`
is composed work. The word
"intrinsic" in that path names the floor module — the Face kind is not
in the path. The kind is readable from the Impl: an intrinsic carries
`code.source.text`; a composed function carries none.

**rxf is stackless.** The run object is the exception that the floor
needs, not a concept of the band: C cannot run without a machine
stack, so an intrinsic gets one run per call. Everything above the
floor is stackless by construction: a composed function has no binary
and no stack; its variables are objects in the band, its control flow
is call steps. Nothing hides — what the object world cannot see, it
does not contain.

**The floor is replaceable — by design.** Nothing about it is baked:
the alias table sits on the band, editions are versioned, and a
composed function calls live through names, so a later edition can
replace any intrinsic — or the whole floor — one Impl at a time
without touching the band above it. What is decided is the
architecture: stackless composition, runs only for the floor.

**Decided: one intrinsic per logical function.** No blob, no fat
merged units. The floor of the seed is single intrinsics, split by
the job the band itself names (`init`, `call`, `measure`, `find`,
`word_get`, `word_set`, `len_get`, `bytes_get`, `make`), and every
later edition keeps that shape: one more job means one more
intrinsic, a changed job means a new edition of that one intrinsic.

Why a blob buys nothing here — because the combination already lives
one level lower:

- **Private helpers sit in headers.** A helper that only one job
  needs is a `static` in that unit; a helper that several jobs share
  is a plain function in a header, included by each unit that needs
  it and compiled into each binary. It is never called from outside:
  no slot, no alias entry, no cross-binary frame — it costs some
  bytes per binary and no call machinery at all.
- So a job is **as fat as its own helpers make it**, without any
  other job paying for it, and without the floor losing a job's
  boundary. The only calls on the floor are between *jobs*, through
  slots — and those are exactly the calls the band should see,
  because they are the ones a later edition re-points.
- The blob would merge the jobs' boundaries for the sake of the jumps
  between them — but those jumps only exist between jobs, and they
  are the point: the slot call *is* the traceable, re-pointable step
  on the band. What a blob saves per call is the slot lookup and the
  pin — tens of cycles — paid with a floor where nothing inside is
  visible or exchangeable any more. Not worth it at any size.

The machine budget follows the jobs, not this page's arithmetic:
`make` is the heaviest single job (gate, prefix, words, section
placement), the word doors are snippets. The first binaries measure
the rest.

### The alias table

The binary of an intrinsic calls slots, not ids. The mapping sits on
the intrinsic Impl, as a word list in the Impl itself:

```
Impl of pymergetic.rxf.intrinsic.init
  code.source.text     → Source (the unit calls slot 0, 1, 2 …)
  code.alias.count     → N, then N pairs of slot number and Impl id
```

- Every slot names exactly one Impl. The Face of that Impl is
  `version.impl.bind` — the table needs no Face id, the Impl carries
  it.
- The table is on the band, so a call is **traceable**: a reader sees
  which Impl a slot means without reading the binary.
- The table is **re-pointable**: a later edition can move a slot to
  another Impl by editing the word list — the binary stays untouched.
- Nothing is baked into the binary at build time except the slot
  numbers. The floor does not drift, because the words of the table
  are on the Impl and pin the same way `type.impl` pins an instance.

### Version fit

Intrinsics must fit each other: a binary of `word_get` assumes the
signatures of everything it calls. Two kinds of fit, mapped by what
is already on the band:

**Fit between intrinsics** — an edition names its whole world:

- `code.include.count` names the **compile-time** world: the header
  objects this unit was compiled against. Each header's
  `code.edition.bind` names the Impl whose ABI it declares.
- `code.alias.count` names the **run-time** world: the Impl each slot
  calls.
- **Coherence rule:** every slot points at the Impl whose header this
  edition includes. The compiler guarantees it at build — it pins
  what it just compiled against — and a reader can check it on the
  band: walk the include list, follow each header's `edition.bind`,
  and the slot must name the same Impl. No global version matrix, no
  version numbers: the pins *are* the dependency map.
- Editions do not drift. A new edition of `word_get` changes nothing
  for `init`: `init`'s slots keep pointing at the old Impl until
  `init` itself is rebuilt, which pulls the new header and writes new
  pins. The upgrade unit is the rebuild of one Impl, which re-pins
  its whole world at once.

**Fit with the band layout** — the words themselves (caps bits,
prefix order, header format) are one global fact per image: every
binary of an image is compiled against the same format. A format
change is a new image with a new seed, not an in-place upgrade; the
`magic` stamp of the root tells every seat which image it faces.

The bit is `code.alias.count`, one of the six `code` bits on the first
extension byte (caps 7) — the extension is paid only by code objects;
an intrinsic pays it, everyday objects never do. The cap bits are
{doc}`object/caps/code`.

### The code graph

Who points where. The Impl is the holder; every member binds back
with `code.edition.bind`:

```
Impl of pymergetic.rxf.intrinsic.init
  ├─ code.source.text ──► Source ──┐
  ├─ code.include.count ─► Header ──┤── code.edition.bind ──► Impl
  └─ code.binary.count ──► Binary ──┘
                              │
        pair (arch id, binary id)
                              │
                              ▼
                          arch object (rxf.arch.x86_64)
```

- The Impl names its unit through `code.source.text`, its headers
  through the `code.include.count` list, its binaries through the
  `code.binary.count` pairs.
- Each Source, Header and Binary names the Impl back through
  `code.edition.bind` — a reader holding one object finds the function
  without walking any list.
- Each Binary names its arch through `code.binary.arch`; the arch
  object is a named leaf under `pymergetic.rxf.arch`.
- The alias table names Impls (slots); a slot never names a Face.
- A **run** instance holds `type.impl` of the `run` type and carries
  the machine stack of one intrinsic call; it belongs to no function —
  the binary that runs on it was already found through the pair list
  before the run was made. Composed functions never get one.

## Source and header

```
Source
  type.face          → types.source
  type.impl          → current Impl of source
  payload            → unit text
  code.edition.bind → the function Impl this unit belongs to

Header
  type.face          → types.header
  type.impl          → current Impl of header
  payload            → header text
  code.include.count → header ids this header pulls in
  code.edition.bind → the function Impl this header belongs to
```

The payload is the text. The Impl of the type Face is the edition of that
type, not the text.

## Binary

```
Binary
  type.face          → types.binary
  type.impl          → current Impl of binary
  code.binary.arch   → pymergetic.rxf.arch.x86_64 | aarch64 | wasm32
  code.binary.entry  → offset of the entry in the payload
  code.use.count     → how many runners hold this binary
  code.edition.bind  → the function Impl this binary was built for
  payload            → PIC bytes
```

The bytes hold no absolute address. How a call finds another Binary is
the bind: live through the name, or pinned to the Impl id (the *Run*
section below). Moving the object in the band leaves the bytes
unchanged.

## Function Impl

```
Impl of pymergetic.rxf.intrinsic.init
  version.impl.bind     → Face init
  code.source.text     → Source of this edition
  code.include.count    → N, then N header ids
  code.binary.count     → N, then N pairs of arch id and binary id
```

`code.source.text` is the unit. `code.include.count` is every header this
edition pulled in, including headers pulled in by other headers.
`code.binary.count` is one binary per architecture. Every code object
the Impl holds binds back with `code.edition.bind` — the Impl names its
members through the counts, each member names the Impl back.

A type Impl carries none of these three. Its edition is the layout.

The cap bits are {doc}`object/caps/code`: caps byte 7 (first
extension), all eight bits, the whole group `code` on its own byte — six
families, one per role: `source`, `include`, `binary`, `alias`, `use`,
`edition`. The
lists follow the same count-then-ids rule as `inherit.bases.count`,
in bit order: include ids, then binary pairs, then alias pairs.

## Filesystem and module path

The path is the name. **A package is a folder, a leaf is a file** —
`__init__.c` / `__init__.h` are the texts of a package, never of a
function; a function is `<name>.c` + `<name>.h` beside them. A type Face
holds layout on its Impl. A function Face holds a pair of files: the unit
and the header of that function.

| Name | Files | On the band |
|---|---|---|
| module | `intrinsic/` | name node |
| type | — | Face and Impl, layout |
| function | `init.c`, `init.h` (leaf files in the package) | Source and Header on the function Impl |

`src/` drops away. `/` becomes `.`. The suffix `.c` or `.h` drops away.
The file stem is the function name.

```
src/pymergetic/rxf/intrinsic/core/init.c
  → pymergetic.rxf.intrinsic.init     Source on the Impl

src/pymergetic/rxf/intrinsic/core/init.h
  → pymergetic.rxf.intrinsic.init     Header on the Impl

src/pymergetic/rxf/intrinsic/core/word_get.h
  → pymergetic.rxf.intrinsic.core.word_get  Header on that Impl
```

```
#include "pymergetic/rxf/intrinsic/core/word_get.h"
  filesystem   src/pymergetic/rxf/intrinsic/core/word_get.h
  band         pymergetic.rxf.intrinsic.word_get
```

In the seed, `init` and `word_get` are functions. `object` and `source`
are types. `intrinsic`, `types` and `rxf` are modules.

## Compiler

The compiler takes one architecture id. It resolves that id to the arch
object, reads the name of that object, and builds the Binary for that
name. In the seed, id `40` is `x86_64`, id `41` is `aarch64`, id `42` is
`wasm32`. The Binary stores the same id in `code.binary.arch`.
The arch objects are Faces; their `type.face` names the architecture —
the arch Face (`pymergetic.rxf.types.arch`) is the type every arch leaf
carries, the same law every Face instance follows (round S5: no separate
tree kind).

Round S6 spells the law the emit already owed: the NAME is the identity,
the id a seed-build detail. The emit's dispatch branches on the arch
object's `identity.name` (`x86_64`, `aarch64`, `wasm32`) through ONE
name-to-branch mapping (`compiler.emit`'s `emit_target_of_name`); the
seed's 40/41/42 are the mint's answers, never the dispatch's truth — a
band whose arch objects carry shifted ids compiles the same. The Binary
is still BUILT for the name: `code.binary.arch` keeps the caller's id
(the band word the pair tables and the runner read), the emit branch is
the name — the two laws do not collide. An arch object without a name
refuses; a name the emit does not know refuses ("the arch is not known:
\<name\>").

```
compile(function, arch id)
  arch id 39
    → object 39, type.face → arch
    → name x86_64
    → Binary for x86_64, code.binary.arch → 39
```

As a program, with a filesystem and a band:

1. Read `init.c` and `init.h` of the function from the filesystem.
2. Pull further headers along the same tree.
3. Write the Source and Header objects, `code.source.text` and
   `code.include.count` on the Impl.
4. For each architecture id: resolve the name, compile those band
   objects for that name, write the Binary, write the `code.binary.count`
   pair.

As an intrinsic, on the band alone:

1. Read the function Impl.
2. Read `code.source.text` and `code.include.count`.
3. Resolve the given architecture id to its name.
4. Write a new Binary for that architecture.

The same compiler source runs both ways. Only the read of the input
changes: file or object. After the program run, the sources sit on the
band and a rebuild from inside needs no filesystem.

## Run

A call binds an edition. There are two ways to bind, and one rule:

| bind | picks | follows a new edition | who uses it |
|---|---|---|---|
| live | Name → Face → `version.face.current` → Impl | yes | a composed function |
| pinned | the Impl id itself | no | an instance (`type.impl`), an intrinsic slot |

A composed function calls live: the name resolves to the Face, `current`
names the live Impl, and a later `current` move changes what the next
call reaches — the composition follows the living band. An intrinsic
calls pinned: the slot names the Impl, and the table itself sits on
the Impl as words — traceable on the band, re-pointable without
touching the binary. Both binds pick the binary for the running arch
from `code.binary.count` the same way.

A call runs in four steps:

1. Bind: resolve live (`version.face.current`), or read the slot from
   the alias table and take the Impl it pins, pick the binary for the
   running arch from `code.binary.count`.
2. Pin: `code.use.count +1` on the Binary, before the jump.
3. Jump to `code.binary.entry` with the stack pointer of the run.
4. Unpin: `code.use.count −1` on the way back.

The pin comes before the jump, never between resolve and jump: an
unhook must not lose the Binary under a runner. The gate lock
({doc}`object/header`) is for one structure edit, not for a run; the
count ({doc}`object/caps/use`) lets many runners hold the same Binary
at once.

### Stack: the exception of the floor

rxf is **stackless**. Nothing in the band is a stack; no frame, no
spilling, no hidden state. CALL and RET are guest instructions of
exactly one kind of code: intrinsic binaries. They work on a stack
pointer the machine code holds in a register, and the object world
never looks at frames — a frame is plain bytes.

The bytes still must live somewhere, and that somewhere is the band:
a **run** is an instance of the `run` type
(`pymergetic.rxf.types.run`). The call creates it in the `temp`
section; its payload is the machine stack of that one call. The entry
is called with the stack pointer at the end of the payload; frames
grow down into it.

```
run (instance of types.run, temp section, lightest weight)
  type.face        → types.run
  type.impl        → pinned at create
  ring.inst.prev/next  → the run ring of its Impl
  payload          → machine stack of this call
                          ▲ sp at entry, frames grow down
```

Temp in both senses: the lightest section of the band and the
shortest life. A run is created per call and released with it; a
restart forgets the whole section. Objects that live across calls
belong to a heavier section (see the seed's band table).

A run is an instance like any other: it pins `type.impl` at create, it
sits in the `ring.inst` of that Impl, and `hold.inst.head` / `count`
on the Impl count the live runs. Freeing a run releases its memory
with it. `temp` because a stack survives no restart: a run object is
created per run and released when the run ends. The C code does not
know it runs inside the object world — it sees memory and a stack
pointer, and the run object is where the seat puts them.

### Parking: long-lived runs stay movable

A short call holds its run from entry to return — `code.use.count` is
above 0 the whole time, and compact leaves the run where it is. A
**long-lived** run (a server loop, a waiter) cannot hold the pin
forever, or `temp` could never be pulled together around it.

The answer is the same law that keeps binaries movable — **no
absolute address survives** — applied to the stack:

- **While running, pinned.** `use.count > 0` means compact passes the
  run by. That is the pin rule of {doc}`object/caps/use`; a running
  core never sees its stack move.
- **No absolute pointer into the payload.** C addresses its stack
  through the `sp` register, set at entry from the run object, and
  offsets from it. What survives a park is stored as a payload
  offset, never as an absolute address — the binary already follows
  this law for its own bytes, the stack inherits it.
- **Park: unpin and leave a continuation word.** A private helper in
  a header (compiled into every unit that waits — see *Intrinsic and
  function*) writes the resume point — a payload offset — into the
  run payload, then drops `use.count −1` and returns to the caller or
  event loop. The run is now an unpinned temp object: compact may
  move it, and the bytes travel with the object.
- **Resume: call again, from the entry.** The next caller resolves
  the Impl through the slot as with any call, `+1`s the run, and
  enters at `code.binary.entry` with a fresh `sp` read from the run
  object. The entry checks the continuation word: empty means a
  fresh call, an offset means jump to the resume point — at whatever
  place the run sits now. Coming back in is just another call; the
  possibly-new place costs nothing, because nothing ever held the
  old one.

So a long-lived function does not squat on its memory: it parks at
every wait, and each resume lands on a run that may have moved. The
park helper is header code, the continuation word is payload state,
and the resume is an ordinary slot call — three pieces that all exist
already; no new mechanism, only this rule.

### One run per CPU, kept movable

**Decided: one persistent run per CPU.** The machine is one async
runner per CPU, so the normal case is a stack that sits — allocated
once, living as long as the CPU. Not a fresh run per call: call depth
stacks plain frames downward on the same run, and nothing churns
`temp` at call borders.

The run still **stays movable**, and the async operation is what makes
that true in practice, not a promise kept by luck:

- **Park at every async wait.** The parking rule of the section above
  is the normal path of a runner, not an emergency: every wait writes
  the continuation word, drops the pin, returns to the event source.
  Between waits the run is unpinned and compact may move it. In the
  normal case it happens to sit still — but nothing depends on that.
- **The band grows under parked runs.** When the init machinery later
  probes the hardware and learns the memory size, the band is
  stretched — the arena grows and objects shift. That stretch is a
  plain move (the lock protocol: new bytes first, then rebind), and
  every run of the moment is parked when it happens: the writer that
  stretches never has to work around a pinned stack.
- **Foreign calls take volatile runs.** Work that arrives outside the
  runner (a tool invoking the compiler, a one-shot job) makes a fresh
  run in `temp` and releases it at return. Same `run` type, shorter
  life — the format does not care.

**Stack size is a measurement, not a law.** A run starts with a
practical size; if it overflows, the overflow path is the same move:
make a bigger run, copy the live frames, rebind — the object world has
no separate stack-growing mechanism to invent.

**Streaming keeps the stacks small.** Intrinsics that work on text —
above all the compiler — must run in a **streaming manner**: pull a
token, push a byte, keep a cursor, never hold the whole input or
output in one place. A compiler that slurps a source would stack a
whole image on a run; a compiler that streams needs a few words of
cursor. The floor's helpers (headers, see *Intrinsic and function*)
are written to that shape.

The seat's first pin is the runner run: `init` runs on the CPU's own
run, and that run stays for the life of the CPU.

### Growth is an alloc, not a format rule

A run that outgrows its place is made anew: `run.grow` allocates a
bigger object, copies the live frames, the index rebinds, the old one
is released. That is the whole mechanism, and it is the **only** one:
the band is movable, so nothing anywhere has to grow *into* a
particular place. No slack law, no trash spacer as a growth device,
no front-reserve doctrine — every such rule is extra code and an
extra bug surface, and the move already exists.

The room a growing object finds is the alloc's business, not the
object's: sections of low weight stand toward the band's end, so a
`temp` object is placed where there is room and the section stretches
like an elastic band toward the frontier — holes between objects,
trash behind released ones, all the ordinary churn of a living section.
A compacted band re-tightens it; growth happens parked either way.

**Only intrinsics get runs.** A composed function has no binary and
no run: its variables are objects, its control flow is call steps.
The run type is the price of C as the floor, not a feature of the
band. The floor itself stays exchangeable (see *Intrinsic and
function*): one intrinsic per logical function, with the private
helpers of a job living in headers.

See {doc}`seed` for the first image and {doc}`object/types/impl` for
the edition.
