# Intrinsics

The floor of the seed: one intrinsic per logical function
({doc}`code`). This page lists them all, grouped by the work of the
band — the object doors, the allocation machinery, the band reader and
writer, the compiler, the runner. A job of the band becomes one
intrinsic; a helper of one job stays in that job's headers (see
*Intrinsic and function*).

**How to read this page.** Each section is a job cluster; each table
row is one Face. The seed starts with the **core ten** object doors
({doc}`seed`); the rest of the floor exists because the image has to
live: churn, growth, upgrades, restarts — and a build out of nothing
(`setup`, compression). Each cluster is a **submodule** in the band:
`pymergetic.rxf.intrinsic.core.*`, `.index.*`, `.band.*`, `.alloc.*`,
`.edition.*`, `.compiler.*`, `.bootstrap.*`, `.compress.*`, `.run.*`, `.op.*`
— the module path names the cluster, the leaf names the job. Three cross-cutting laws —
the primitives, the canonical types, streaming — hold for every
intrinsic and sit in their own sections at the end. What the floor
deliberately does not have is the last section.

```{raw} html
<div class="intrinsics-map">
<table class="intrinsics-groups">
  <thead><tr><th>cluster</th><th>intrinsics</th></tr></thead>
  <tbody>
    <tr><td><code>intrinsic.core</code></td><td><code>init</code> <code>call</code> <code>measure</code> <code>find</code> <code>word_get</code> <code>word_set</code> <code>len_get</code> <code>bytes_get</code> <code>bytes_set</code> <code>make</code></td></tr>
    <tr><td><code>intrinsic.index</code></td><td><code>next</code> <code>build</code> <code>lookup</code> <code>drop</code> <code>mint_pool</code> <code>fill</code> <code>take</code></td></tr>
    <tr><td><code>intrinsic.band</code></td><td><code>band_open</code> <code>band_walk</code> <code>band_write</code> <code>band_save</code></td></tr>
    <tr><td><code>intrinsic.alloc</code></td><td><code>make</code> <code>free</code> <code>compact</code> <code>of</code></td></tr>
    <tr><td><code>intrinsic.edition</code></td><td><code>edition_make</code> <code>current_move</code> <code>edition_release</code></td></tr>
    <tr><td><code>intrinsic.compiler</code></td><td><code>compile</code> <code>lex</code> <code>parse</code> <code>emit</code> <code>tier</code></td></tr>
    <tr><td><code>intrinsic.bootstrap</code></td><td><code>seat</code> <code>setup</code> <code>pack</code> <code>unpack</code></td></tr>
    <tr><td><code>intrinsic.compress</code></td><td><code>pack</code> <code>unpack</code> <code>deflate</code> <code>inflate</code></td></tr>
    <tr><td><code>intrinsic.run</code></td><td><code>make</code> <code>grow</code> <code>park</code> <code>resume</code> <code>release</code></td></tr>
    <tr><td><code>intrinsic.op</code></td><td><code>word_add</code> <code>word_sub</code> <code>word_mul</code> <code>word_div</code> <code>word_mod</code> <code>word_lt</code> <code>word_gt</code> <code>word_le</code> <code>word_ge</code> <code>word_eq</code> <code>word_ne</code> <code>word_not</code> <code>word_neg</code> <code>field_get</code> <code>field_set</code> <code>value_copy</code></td></tr>
  </tbody>
</table>
</div>
```

## Object doors — the core ten

The band's own vocabulary: resolve a name, read and write, measure,
make. Every composed function above the floor is built from these
doors; everything else in this page serves their world. Read and
write come in pairs — `word_get`/`word_set`,
`len_get`/`bytes_get`/`bytes_set` — so a variable has one door per
direction and nothing asymmetric to remember.

| intrinsic | job |
|---|---|
| `init` | seat hand-off: resolve the arch, name the binary, make the first call |
| `call` | the bind: name or slot → Impl → binary → entry, with pin and jump |
| `measure` | the size arithmetic: how many bytes an object with these caps needs |
| `find` | the name walk: a path of names to the object that carries it |
| `word_get` | read one word of an object at a known place |
| `word_set` | write one word of an object at a known place |
| `len_get` | read a length (small field): the 1- or 8-byte counts |
| `bytes_get` | read a byte range of an object (payload, name) |
| `bytes_set` | write a byte range: the companion of `bytes_get` — copy a cursor of bytes into a payload |
| `make` | write an object: gate, caps, prefix, words, section placement |

`make` places and writes; `alloc.make` (below) is the same job seen
from the allocation side — placement. The floor keeps one name per
job and the path disambiguates: `core.make` answers "write this
object", `alloc.make` answers "where does it land". In the seed both
exist as one Face — `pymergetic.rxf.intrinsic.core.make` — because
the seed's `alloc` cluster has no `make` of its own.

## Id &amp; index machinery

An id is the second way an object is addressed
({doc}`object/addressing/identity`); the id→offset tables are the
fast door behind it ({doc}`object/addressing/id-index`). Their
upkeep is jobs of the band:

| intrinsic | job |
|---|---|
| `next` | mint the next id: the world word (`band.world.mint`) names the frontier |
| `build` | rebuild an id→offset table after churn |
| `lookup` | the id of an object to its band offset, the fast door |
| `drop` | drop a table that no longer pays |
| `mint_pool` | draw n ids from a CPU register's placeholder series — the cursor walks, `world.mint` stays (P2A) |
| `fill` | lay a fresh placeholder series behind the temp frontier and rebind the register (P2A) |
| `take` | the consume path: a real object takes a placeholder's id — the move law (P2A) |

No `index_` prefix: `pymergetic.rxf.intrinsic.index.build`,
`.lookup`, `.drop`; and `index.next` mints ids. The pool doors
follow the same law (id-index.md — *The placeholder mint*):
`index.mint_pool` draws, `index.fill` lays, `index.take` consumes.

## Band reader &amp; writer

The seat's minimum (see {doc}`seed`): find the band, read the root,
resolve names, pick the arch, call init. The same machinery walking
the other direction writes images from outside — and every walk is
the scan under everything else:

| intrinsic | job |
|---|---|
| `band_open` | check the magic, the frontier, the sections; answer the root |
| `band_walk` | step object by object: gate, size, next — the scan under everything |
| `band_write` | lay a run of objects onto fresh space, the writer's primitive |
| `band_save` | compact, index, freeze — the image a restart can open |

`band_walk` is the reader of last resort: no index required, one
object at a time, the frontier as its bound. Everything faster builds
on it.

**The multi-table save (round K1).** `band_save` rebuilds the
id→offset tables over the band as it stands — and the ring GROWS
({doc}`object/addressing/id-index` — *How the tables grow*): the
root's table saturates honestly at its own `index.size`, and the
overflow rides second and further alloc objects behind it, every
table twice the one before, up to 2^20 pairs. A new table is an
object like the others — `identity.me` (a fresh id from the mint)
and the four index words, no tree words, no name — laid at the
frontier; its own pair rides its own payload. `lookup` and `find`
walk the ring through `index.next` until it closes on the root
again. The D2 one-chapter-per-band workaround retires: the whole
book — the seed and every chapter of the documentation — loads on
one band.

## Allocation &amp; sections

Objects come and go; the band stays whole. Growth is an alloc, not a
format rule ({doc}`code` — *One run per CPU*): a run that outgrows
its place is made anew. The jobs:

| intrinsic | job |
|---|---|
| `make` | place a new object in its section: the hole search, the gate write |
| `free` | release an object: mark, reusable once nothing points at it |
| `compact` | pull the band together up to a border; pinned objects stay |
| `of` | the weight arithmetic: which section an object of this weight lands in |

No `alloc_` prefix either: `pymergetic.rxf.intrinsic.alloc.make`,
`.free`, `.compact`. The `of` job is the section arithmetic
(`section.of`), and the leaf names it without the stem.

`alloc_compact` re-tightens a section that stretched like an elastic
band; `border.reserve` ({doc}`object/caps/groups`) names the wanted
room of the section the border OPENS — its own section's room, not
an object's — and the alloc doors consult it when they place INTO
the section.

## Version &amp; editions

Editions are the upgrade path: a new Impl is written beside the old,
`current` moves when the new one is live, and nothing above has to
change. The jobs of that axis:

| intrinsic | job |
|---|---|
| `edition_make` | write a new Impl into the `state` section: bind, ring insert |
| `current_move` | move `version.face.current` under the ring lock; readers follow |
| `edition_release` | unhook an Impl no reader uses: reverse 0 and not current |

`edition_release` walks the reverse count: an old edition is
unhooked when `inherit.reverse.count` is 0 and `current` has moved.

## The compiler

The compiler is {doc}`code`'s compiler-as-intrinsic: it reads sources
and headers from the band and writes new binaries. Its parts are jobs
of their own — and it is itself a composed program built on the doors
above; the floor offers its stages as Faces so upgrades re-point one
stage at a time:

| intrinsic | job |
|---|---|
| `compile` | the one-shot: sources + include list of an Impl → binaries for arch ids |
| `lex` | text to tokens |
| `parse` | tokens to the tree of the unit |
| `emit` | the tree to PIC bytes for one arch |
| `tier` | the step stream of a composed Impl to PIC bytes for one arch — the promotion's emit back end (T1; composed-callee CALL targets accepted in T2; flow.md — *The tier*) |

The compiler honors the version fit ({doc}`code` — *Version fit*):
what it compiles against is what the alias table pins.

## Bootstrap &amp; band build

The low start: an image with nothing but the floor. `setup` is the
second door beside `init` — together they build the whole thing out
of the shipped sources:

| intrinsic | job |
|---|---|
| `setup` | from a fresh band's shipped objects: compile the floor's sources (`compile`), lay every Impl, make the band usable — the self-build step |
| `pack` | lay a run of objects onto a band image from the outside: the external build's writer primitive (an image is a band plus loader bytes in front) |
| `unpack` | open a packed image: find `world.offset`, check `magic`, answer the band — the seat's first read of an image inside loader bytes |

The **external build** and the **self-build** share one compiler:
`pack` writes the band a host tool built (compile as a program), and
`setup` re-roots it — `init` then continues from a band whose whole
floor is present. The bootstrap order on a machine with nothing:

```
loader bytes → unpack → setup (compiles the floor from its sources,
             writes every Impl, builds the index) → init → the band lives
```

Recompiling **all arches at once** is the same `setup` with every arch
id of the seed: each intrinsic gets a binary per arch, and an optional
full pass re-points every Impl — the floor rebuilds itself in place.

**The image builds its own loader.** The seat stub — the few hundred
bytes that find the band, read the root, resolve the arch and jump to
`init` — is **one more Face of the floor**: `seat`. Its source is a
normal source object, its binaries are normal binary objects per arch,
and the compiler emits them with the same cross-emit it uses for every
intrinsic (`compile(seat, arch id)`). `pack` lays the stub in front of
the band: the image ships as `[seat binary for the target arch][band]`,
and the loader space the world words already name
({doc}`object/caps/groups` — *the world words are the band's own
metadata*) holds exactly those bytes. The bring-up of a new platform
then needs no external toolchain: rebuild the stub from the band,
re-pack, and the image boots there.

The stub is special in **one** way only: it runs before the band is
opened, so the running system addresses it as loader bytes (in front
of `world.offset`), never as a band object. The band carries its
source and binaries as the source of truth — the loader-space copy is
what the hardware executes first, and every later pack rewrites it
from the band's own `seat` edition. The chicken-and-egg ends at the
stub: the hardware entry (BIOS, UEFI, a bare vector) loads the first
bytes and they must already be machine code — the pre-built stub
shipped in the image; **everything above it the image rebuilds
itself**.

The stub is also the smallest unit the floor has: find the magic, read
the root, walk a few names, jump — plain snippet-C law (the canonical
accessors, no libc), PIC bytes like every binary. That is what makes
the claim cheap: the compiler does nothing new for it.

### The loader is a band citizen

Once the band runs, the stub stops being untouchable:

- **Rebuilt in memory.** A running image can `compile(seat, own arch)`
  and re-pack: the loader in front of the running band is rewritten
  from the band's own `seat` edition — the next boot of this machine
  uses the fresh stub. The pre-built stub that shipped on disk is
  only the *first* one; the band is the source of truth from the
  first `unpack` on.
- **Written back to the image.** The reader/writer that built the
  band can write it back at once: `pack` lays `[seat][band]` onto the
  disk image the same way it lays a new one. A running image that
  grew (new editions, new state) saves itself — the loader included.
- **The right stub for the target.** When an image is built **for
  another platform**, `pack` puts the **target's** seat binary in
  front, not the builder's own: `pack(image, target arch id)`
  resolves the `seat` binary for that arch from the band — one arch
  object among the seed's — and ships `[seat of the target][band]`.
  A builder on x86_64 writes an aarch64 image and the aarch64 board
  boots it; the band carries every arch's stub anyway, because every
  intrinsic has a binary per arch, `seat` included.

The loader space and the band stay two worlds — the stub runs before
the band is open — but the **band owns both**: the bytes in front are
an edition of a Face like any other, refreshed at every pack.

## Compression

Intrinsic sources rarely travel alone; they ship as an image. An
image may carry **sealed bytes**: payload of an object that is
compressed as a whole, with the law of the compression named inside
the seal. The floor offers two laws (round K1): LZ4 (the leaf names
the job, the module the law — `compress.pack`, `compress.unpack`)
and DEFLATE (`compress.deflate`, `compress.inflate`):

| intrinsic | job |
|---|---|
| `pack` | a byte range to sealed LZ4 bytes (the streaming compressor) |
| `unpack` | sealed bytes to a byte range (the streaming decompressor) |
| `deflate` | a byte range to raw DEFLATE bytes (RFC 1951's fixed-Huffman writer, stored blocks for the incompressible runs) |
| `inflate` | raw DEFLATE bytes to a byte range (the FULL RFC 1951 reader: stored, fixed and dynamic blocks) |

Both are streaming (the floor law): a cursor in, a cursor out, a
block at a time. `unpack`/`inflate` are enough for the seat to read a
compressed image; `pack`/`deflate` exist so the floor can write one
again. The seal lives in the object's payload — no caps bit, no
format rule: compression is a payload shape, and
`code.edition.bind` still names the object the bytes belong to.

**The two laws.** LZ4 is the round-1 law: the raw LZ4 BLOCK format,
greedy and byte-cheap. DEFLATE (round K1) is the standard for
Source and Header payloads — the owner's law: the Huffman codes
spend bits where the LZ4 format spends bytes, so C sources compress
denser (the honest asymmetry inside the pair: the encoder writes
the simple subset — fixed-Huffman blocks and stored blocks, a
greedy LZ77 over the 32 KiB window — while the decoder reads the
WHOLE RFC 1951, so it opens what any standard writer emits, not
only this floor's own bytes).

**The seal's byte layout (rounds S1/K1).** A sealed payload carries
its own 16-byte header in front of the law's stream, so a reader
can tell sealed from plain without any band word:

| offset | bytes | meaning |
|---|---|---|
| 0..7 | `RXFLZ4__` or `RXFDFLT_` | the payload seal's magic (8 bytes, ASCII, underscore pads) — the magic names the law |
| 8..15 | `original_len` | the plain payload's length, u64 little endian |
| 16.. | the law's stream | LZ4: `compress.pack`'s block stream (itself sealed `lz40` — the law named twice: the payload shape outside, the compression law inside). DEFLATE: the raw RFC 1951 stream, no wrapper — the magic outside IS the stream's name |

The reader's law: a magic matches → the payload is sealed — open
the stream behind the header through the law's door and check the
answer against `original_len`; no match → a **plain payload**, the
bytes stand as they are (the seal is opt-in — an image may carry
plain and sealed payloads side by side). A sealed payload whose
length word lies is refused. `tools/viewer/build_sample.py` ships
a sample band whose Source and Header payloads ride sealed under
DEFLATE — the default, no flag (`--lz4` names the round-S1 law);
the viewer unseals both magics for display.

## The async runner

**One persistent run per CPU** ({doc}`code` — *One run per CPU*): the
stack sits in the normal case and moves only through the async
operation — parked at every wait, movable between waits. The jobs:

| intrinsic | job |
|---|---|
| `make` | create a run: the temp object with the machine stack as payload |
| `grow` | a run that overflows is made anew: copy the live frames, rebind |
| `park` | write the continuation word, drop the pin, return to the event source |
| `resume` | the ordinary call: bind, pin, enter at the continuation |
| `release` | free a volatile run (foreign calls); a runner's run dies with the CPU |

**No `run_` prefix.** The module names the cluster — the path is
`pymergetic.rxf.intrinsic.run.make`, and the leaf says only the job.
The same law as every cluster: `alloc.make` does not say
`alloc_make`, `index.build` does not say `index_build`. The prefix
was a leftover of the flat module; the submodules make it noise.

The event loop itself — what wakes a parked run — is composed, not a
floor job: it calls `run_resume` through the alias table like any
other caller.

## The operator doors

One intrinsic per operator of the rxf language
({doc}`language` — the operator doors). The translator lowers
every operator to a call step with a SLOT INDEX; the composed
Impl carries the alias pairs (`code.alias.count`,
{doc}`object/caps/code`), and the runner resolves the slot to the
door's Impl, picks the binary for the running arch and calls it.
A later edition of a door plus one `current` move re-points every
program that names the slot — the re-pointable border of
{doc}`code`'s alias-table law.

| intrinsic | job |
|---|---|
| `word_add` | a + b |
| `word_sub` | a - b |
| `word_mul` | a * b |
| `word_div` | a / b |
| `word_mod` | a % b |
| `word_lt` | 1 when a is below b, else 0 |
| `word_gt` | 1 when a is above b, else 0 |
| `word_le` | 1 when a is at or below b, else 0 |
| `word_ge` | 1 when a is at or above b, else 0 |
| `word_eq` | 1 when the words are equal, else 0 |
| `word_ne` | 1 when the words differ, else 0 |
| `word_not` | the honest logical not: 0 becomes 1, else 0 |
| `word_neg` | the word's negation, 0 - a |
| `field_get` | the little-endian word of width bytes at a resolved place |
| `field_set` | the word into the width bytes at the place; answers the word it wrote |
| `value_copy` | the shallow copy of a value object's word |

**The body split** (the cluster's law, `op/__init__.h`): the
doors do PLACE arithmetic, the runner does ID arithmetic. A
word door takes the operand words; a field door takes the
resolved place — the field's first byte inside the instance
payload — and the width (a scalar's width lives once, on its type
Impl, {doc}`language`). The runner resolves the base object's
instance (the reference law: a typed variable holds the
instance's id), the field object's `layout.offset` and the ref's
width, then the door's binary runs. That keeps every door body
inside the compilable subset — `parse` + `emit` produce each
door's binary from the door's own `.c` text — and keeps the band
walk in the runner, where it already lives.

The door bodies follow the cluster's three laws: canonical types
only (every argument and answer a u64), streaming (one pass, no
slurp), no libc (the snippet primitives are the only helpers).

## The canonical accessors

The doors reach bytes and bits through **five primitive operations** —
the minimal grammar every intrinsic is built from, the same law the
snippet C of the object doors follows ({doc}`module-layout`): no libc,
no builtins, a byte through a `uint8_t` lvalue, everything else by
arithmetic.

| primitive | job |
|---|---|
| `byte_get` / `byte_set` | one byte, read or written |
| `word_read` / `word_write` | a little-endian value of width *w* (1, 2, 4, 8) |
| `bit_count` | popcount of a byte — the place of a word follows from the bits before it |
| `align_up` | round a pointer up to a multiple of 8 |
| `ptr_add` | pointer plus offset |

These are **not Faces of their own**: they are `static` helpers in a
header (`intrinsic/core/__init__.h`), compiled into every unit that touches
bytes — the header law of *Intrinsic and function*. The door
intrinsics (`word_get`, `len_get`, `bytes_get`) are the Faces that
expose this work across call borders; inside a unit, the primitives
run inline.

## Canonical types — the call border ABI

The seed's type faces are the ABI. Every intrinsic signature speaks
in them, and they are the C-compatible ones, so the floor's C and the
composed world stay symmetric:

| type face | C face | rides as |
|---|---|---|
| `bool` | `_Bool` | one byte at the border (0 or 1) |
| `u8` … `u64` | `uint8_t` … `uint64_t` | a value of its width, registers first |
| `i8` … `i64` | `int8_t` … `int64_t` | same |
| `bytes` | `uint8_t *` + length | pointer into a payload, length as a word |
| `string` | bytes + name rule | same as bytes; the name law ({doc}`object/addressing/identity`) holds |
| `ref` | an id | one word: the id of the object named |
| `none` | — | the empty return |

A border passes **values, not structures**: at most a few words in
the calling convention of the arch, a pointer plus a length for a
range, an id for a reference. Anything bigger is an object the caller
made, and the border carries its id.

## Streaming

**Streaming is a floor law.** Text-working intrinsics — above all the
compiler (`lex`, `parse`, `emit`) — pull and push in a streaming
manner: a cursor, a token at a time, a byte at a time. Nothing on
the floor slurps a whole input; a small stack is part of what "one
job per intrinsic" means. The canonical types carry it: `bytes` is a
pointer plus a length, never "the whole file".

## Sizes and weights

The band splits the floor by weight ({doc}`seed` — *The band of the
seed*): borders carry the weights (255 root, 224 core, 208 stdlib,
192 driver, 184 os, 176 original, 144 state, 80 temp — the S3
anchors between core and original ship empty, the borders reserve
the room), binaries live in `original`, every later edition
in `state`, runs in `temp`.

## What is deliberately absent

- **No scheduler intrinsic.** The runner per CPU is the seat's own
  loop; the floor offers `run_park` / `run_resume` and the event
  source decides when to call.
- **No interpreter.** Composed functions are call steps on the band,
  walked by the runner; the floor does not parse them per call.
- **No blob.** One intrinsic per logical function, private helpers in
  headers ({doc}`code` — *Intrinsic and function*).
- **No growth field.** Growth is an alloc ({doc}`code` — *Growth is an
  alloc*): a bigger object is made, the index rebinds; no slack word,
  no trash spacer as a growth device.
