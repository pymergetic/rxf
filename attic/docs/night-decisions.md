# Night decisions

Decisions taken during the unattended run on the branch `night`, where a question was open and no one was
there to answer it. Each entry says what was chosen, why, and what the alternative was. Confirm an entry, or
overturn it and the code that follows it. Nothing here is binding until it is moved into the specification.

## Topic E: open questions of the arena page

### Does a schema inherit

**Chosen:** no. The fields of a type describe its direct instances only.

**Why:** an inheriting schema needs rules the design has not said: the order of the base fields and the own
fields in one context, what happens when two fields claim the same position, and what the release check does
for a base that is itself reachable twice (a diamond). The release check is a walk of the band; a transitive
walk of the bases per instance makes it quadratic. A type that wants the words of another repeats the fields.

**Alternative:** the fields of all bases (depth first, own fields last) apply to an instance; a clash of
positions is refused when the field is defined.

### More kinds of fields

**Chosen:** left open. A field is a number or an id. No second kind was added.

**Why:** every further kind (a position in the band, a length, a text) changes what the release check and the
analyst have to know, and there is no user of one yet.

### The length table beyond 255 ids

**Chosen:** unchanged: the lengths of the types are held for the ids below 256 only; `set_fixed_length` refuses
a larger id, and `fixed_length` gives none for it.

**Why:** the table is the payload of the root, 256 bytes, one byte per type, with 255 for "none". The types
that have a fixed length are the base types, which have the low ids. A larger table would be a second object.

### Taken while building, now listed here as decisions to confirm

- The register of the free ids starts with room for 4 ranges and doubles.
- `make` takes the lowest hole that fits (first fit from the bottom).
- The circle of the ids is in the order the objects were made, not in the order of the ids.
- The release check looks at no more than 64 fields of the kind id.
- The run of a field is counted by a context word of the same object.
- The schema is part of every arena made by `new_arena` (confirmed by the user, kept here for the record).

## Topic B: weight and a compact start

The design of the page said that the band is sorted by weight and that the borders carry a weight and a reserve.
The build (`make`, `fill_image`, the analyst) had none of it. What was built, and what was chosen on the way:

### The rule for the section of a weight

**Chosen:** an object of weight `w` stands in the section that ends at the first border whose weight is not above
`w` (so the weight of a border puts an object in front of that border). An object without a weight, or with a
weight of 0, stands behind the last border.

**Why:** with the borders in the order of falling weight, "the first border not above `w`" is one comparison
per border, and the last section is the open one where the band grows, so unweighted objects keep working as
before the borders existed.

**Alternative:** strictly above (the weight of a border is then in the section behind it).

### The room before a border

**Chosen:** a hole, left in front of each border by `make` with `gap` (one step with the border, so a band
that is too small never ends with a hole at its end). Its size is the reserve of the border in percent of
the used size of its section, at least 256 bytes (`bootstrap.GAP_FLOOR`), on the grid of 8. The first guess for
the percents (5, 10, 20, 20) stays as it was.

**Why:** the sections behind the first are empty when the image is made, so a percentage of nothing would be no
room; a floor makes every section usable. 256 bytes hold three small objects.

**Cost:** the fill is 1024 bytes larger (4664), the default arena has four holes from the start, and the
tests that count holes use `reserve=False`.

### What an unweighted `make` may use

**Chosen:** an unweighted object takes holes behind the last border only (or the frontier). Holes of released
bootstrap objects in front of the borders are for weighted objects. Tests that released bootstrap objects and
expected a plain `make` to reuse the hole now use an arena without borders (`image=False`).

**Why:** otherwise the first plain object would eat the reserve of the first section and the weights would
mean nothing.

### A full section

**Chosen:** `no_space`, nothing is moved. Growing a section means moving the objects behind it, which needs the
alloc positions to be adjusted: that is the dump of the design ("Reserve"), not built.

### A border is not put into a hole

**Chosen:** a border always stands at the frontier. Its own reserve hole, which is in front of it, would
otherwise be the first hole that fits.

### Cost of the section search

`make` walks the band to find the borders when the object has a weight or when there are holes. That is as long
as the band. The alloc words of the borders (prev, next) are empty and could chain them, so the walk would
be as long as the number of borders; not done.

## Topic A: native code in the band (stage 3, x86_64)

### Where the intrinsics stand

**Chosen:** `rxf/native/<machine>/<function>`, instances of the type `<machine>/intrinsic`, which lives in the module of the machine with the functions and has
`intrinsic` as
its base. The module `native` and the types are made by a step behind the schema (`pymergetic.rxf.native.fill`),
not by the bootstrap.

**Why:** the bootstrap must not grow (decided earlier). A machine type per machine lets the schema say what an
intrinsic is, and `native.load` walks only what belongs to one machine.

### How the bytes get in

**Chosen:** `native.fill(arena, blobs)` takes bytes. A build step, `tools/snippet_blobs.py`, compiles
`__impl__.c` freestanding and cuts one section per function; it is shared by the tests and the step.

**Why:** the rules say a build step may make bytes and no source text. The tests that proved the blobs flat now
use the same tool, so there is one way of building them.

### Weight of the intrinsics

**Chosen:** none. The intrinsics are unweighted and stand at the frontier, behind the last border.

**Why:** the reserve of a section is 256 bytes and the code of the library is about 3 KB: it would not fit. A
weight for the code belongs to the decision how a full section grows (topic B, not decided).

### Running

**Chosen:** `native.load` copies the payload into an executable `mmap` page and calls it through `ctypes`. It
needs the C signature of the function (`native.ABI`), which is kept in Python next to the module. A host that is
not x86_64 Linux refuses with `NotImplementedError`; the code for other machines is carried.

**Not done:** an emulator (unicorn) to run other machines, and calls from one intrinsic into another. A blob
has no relocation, so a call from one into another would have to go through the caller.

## Topic C: the arena in shared memory

### How memory is given

**Chosen:** `Arena.attach(buffer, writable, create)` takes any object with the buffer protocol and keeps the
`Py_buffer` as long as the arena lives. `pymergetic.rxf.shared` maps a file with `mmap` and attaches to it.

**Why:** a buffer is the one thing that python shared memory, mapped files, `bytearray` and C extensions have in
common, and the buffer keeps its owner alive. `multiprocessing.shared_memory` was not used: before Python 3.13
its resource tracker unlinks a segment that a reader attached, and a file in `/dev/shm` is the same memory.

### Read-only readers

**Chosen:** a reader is attached read-only by default, and the doors that write refuse with `PermissionError`.

**Why:** a reader that changes the band is a second writer, and the format has no lock.

### No lock (superseded)

Later the gate got a lock bit and an extension (see `arena-bytes.md`, "Byte 0"), and the doors took the lock of the
root (see "Locking the structure" at the end of this page). The text below is what was decided first.


**Chosen:** the format gets none. One writer, readers read between two doors.

**Why:** a lock is a word in the root, and what it means (a spin, a futex, a sequence number that the reader
checks) depends on how many writers there are and what a reader may lose. Not decided, and nothing needs it
for the first use.

**Cost:** a reader that looks while a `make` runs may see a band that is half written. The tests run one process
at a time on the file.

### The other languages

**Chosen:** three readers on the same file, each a plain program on the same C core: `tests/rxf_c/shm_tool.c` lists,
finds and makes; `tests/rxf_cpp/shm_peek.cpp` lists through the C++ views; `tests/rxf_rust/shm_peek.rs` lists through
the C door (the object files of the core are linked into it). Each prints the lines that the python reader prints,
and the tests compare them with the writer.

**Why:** the band is one set of bytes, and the proof is that every language reads the same ones. The Rust
program links the core and does not read the format itself: the core stays the one defining language.

**Found on the way:** the strict C++ build (`-Wshadow -Werror`) found a parameter in `form.hpp` that hid a member;
it was renamed.

**Not done:** a writer in Rust or C++ (the C tool shows that a second process can write), and any lock.

## Topic D: long runs and hardening

### What ran

On the 88-core machine (176 logical cores, `pytest -n 88`):

- the C fuzzer under the address and undefined-behaviour sanitizers, both compilers at `-O1` and `-O2`, four
  sections, 1500 seeds each: 24000 runs, no finding after the changes below;
- the python random tests (random bands, random releases and moves, schema, weights, layouts), 3000 seeds each:
  27186 runs, no finding after the changes below.

The seeds are asked for by environment: `RXF_FUZZ_SEEDS` for the fuzzer, `RXF_SEEDS` for the python tests
(`tests/rxf_seeds.py`); the default stays quick.

### What the long runs found

- With the first 400 seeds, two borders of the same weight (0) in a random band broke the law that the
  borders fall in weight. The doors did not keep it. Now `make` refuses (invalid) a border with a weight that
  is not lighter than the last border before it, and a test says so.
- The fuzzer did not know weights or gaps, so it did not exercise the section search. It makes objects with
  weights that a section can have and with a gap, on the grid and off it, and after every random run the band it
  made has to be one that `open` accepts as it is.
- The strict C++ build found a shadowed parameter in `form.hpp` (see topic C).

### Not done

No fuzzer for `attach` on memory that changes while it is read (there is no lock, topic C), and none for the native
step (its input is bytes that a build step made).

## Locking the structure

The user's decisions: the circle of the ids stays; every holder has its own version word; the old lock word goes and
bit 6 of the gate is the only lock; the first door to lock was left to the agent ("what is performant and sensible in
the long run"); extension bytes are normal caps bytes (anchor in bit 0, bit 7 says another follows).

### The lock of the root, a bounded spin

**Chosen:** a writing door takes bit 6 of the root's gate and spins a bounded time (about a tenth of a second), then
says `busy`. Nothing in the library blocks for ever, and nothing needs a futex or a thread library: the core is
freestanding.

**Why not a lock per object:** `make`, `release` and `move` change the circle, the hole list, the frontier and the
register: all of it is one structure. A lock per object would need an order among the locks, and the doors would hold
many of them at once. The format still allows it (every object has the bit), and no door needs it yet.

**Cost:** the writers are one at a time. That is correct and not parallel; parallel writers need a sharded
frontier, circle and hole list, which is another design.

### The epoch is a world word of the root

**Chosen:** the epoch is the seventh world word, not a version word of the root. The first draft used the version
word of the root, and it broke: the ring of the root is changed by `ring_push`, which moves the version word of its
holder, so the word would have moved twice inside one write and been even while a door was still writing. The root
has no version word; its readers check the epoch.

### Readers take no lock, and say `busy`

**Chosen:** a reading door reads the epoch before and after and starts again when it moved. After 65536 tries it
says `busy` (a status, and `BusyError` in python).

**Measured:** before this, a reader of a band that others write got a consistent band 217 times in 13000. After it,
no answer in the stress tests is torn. Under a constant storm of four writers a reader gets a real answer about
once in a hundred tries, and `busy` otherwise.

**Not chosen:** a reader that takes the lock (it would keep every writer waiting), and a retry without a bound (a
writer that died holding the lock would hang every reader for ever).

### A refused door puts the epoch back

**Chosen:** a door that refused wrote nothing (that is the law of every refusal but `broken`), so it puts the epoch
back to what it was. Without it, every refused call would move the epoch and make every reader start again.

### `open` waits for a quiet structure, `open_as_it_lies` does not

**Chosen:** `open` is a reading door. The first test of it, a writer process that attached while others wrote,
found `broken` in a band that was fine. A band that a writer died in has an odd epoch for ever, so `open` says `busy` to
it for ever, and `open_as_it_lies` (python: `attach(..., as_it_lies=True)`) takes it as it is, so that `recover` can
clear it.

### Many doors, one read

**Chosen:** a read that takes many doors is stable only as a whole, so `stable(arena, read)` is the helper, and the
viewer's band and editor and the analyst use it. The analyst says `epoch` when the structure never held still.

### Not done

- Sharded allocation for parallel writers, and an index of the ids (a read is still a walk over the band).
- A python write door that releases the GIL while it spins: a writer thread spins with the GIL of its process, so
  threads of one process are for the readers; the writers are processes.
- The thread sanitizer on the doors: a sequence lock reads data that a writer changes, on purpose; the test that holds
  the doors to this is the stress test (`rxf_c/door_race.c`, `rxf_stress_writer.py`).

## Sections that grow

The user's decision (the question "what happens when a section is full"): it has to be able to grow. Moving objects
for every make would be mad, so the band should say how compact it has to be and where there may be slack, and
when the sections are evenly spread only a border moves until both sides are full; only then objects move.

### Chosen: the border moves, and what stands between it and the nearest hole with it

**Why:** it is the one mechanism that covers all cases: the room of the next section right behind the border (only
the border moves), a room further away (the sections in between move up), and the room behind the frontier (the
band grows). The nearest hole is the cheapest source, so a band whose rooms are spread evenly moves almost nothing.

**Slack:** a section takes 256 bytes more than it needs when the hole has them, so one grow serves a few makes.

**Cost:** an object behind the border changes its position. Ids do not (a ring and the circle are ids, and no
alloc word chains). A position held across a write is void: that was true of a released object before, and is
true of every object behind a grown section now.

### The root word `tight`, and `compact`

**Chosen:** the root has a world word `tight`, a weight. Sections whose border weighs that much or more are tight:
they grow by what they need and no slack. `compact(weight)` writes it and closes the holes in those sections, so a
saved image can be pulled together while a running band keeps its slack behind the line.

**Why a weight and not a border id:** the borders are ordered by weight, a weight says "from here up" without
naming a border that a band may not have, and `0` is the zero default of the root (nothing is tight).

**Why not a law:** a release in a tight section leaves a hole; closing it at once would move the section for every
release. The word is the line that `compact` draws and the slack a section takes. The analyst does not check it.

**Cost:** the root grew by two world words (`tight` and `index`, which is for the index of the ids and is 0 until
that is built): 424 bytes, all positions behind it moved by 16.

## The index of the ids

The user's decision: the index gets its own section (a weight between `state` and `temp`) so that an image can carry it
or leave it out, and a band without it builds it when it starts; the register of the free ids is a separate border.

### Chosen: a table of positions, checked on every use

**Why not a hash or a sorted list:** ids are dense (the lowest free id is given again), so a table indexed by id is the
smallest and the fastest, and a hole in it is a free id.

**Why checked:** the table is an accelerator. A position is checked against the object that stands there, and the walk
answers when it does not agree, so no bug or hand-written band can make a lookup wrong, only slow. That also means that
`open` need not check the table (it checks that the word is a place), and the analyst has a law for it instead.

**Why the world says a position and not an id:** a lookup of the index object itself by id would need the index. The
position is fixed up by whatever moves objects.

**Cost:** a section that grows, and `compact`, write the whole table again (one walk, as long as the move itself). A
door that writes before it knows whether it refuses (the register, the table, a growing section) now moves the epoch on
(`epoch_touch`): the epoch goes back only for a refusal that wrote nothing, so a reader can trust a repeated epoch.

**Default:** `new_arena` makes none (the numbers of the specification are those of the band without it), the editor makes
it for every band it makes or opens for writing.

## Last decisions of the locking and sections round

Taken without asking (the user had to leave), each one small and easy to overturn:

- **A view remembers the id of its object and checks it on every use** (`StaleViewError`). The alternative, views
  that hold ids only, would have changed every reader of the python api. The check costs one layout read and one word
  per use; a view of a hole has no id and is not checked.
- **`tight` stays a line and not a law:** a release in a tight section leaves its hole until the next `compact`
  (see "The root word `tight`, and `compact`").
- **`save(compact=weight)` pulls a copy together, the band keeps its holes;** the file is as long as before until every
  section is tight (the room moves behind the tight sections, it does not leave the file). `save(index=False)`
  leaves the index out.
- **The index is made by the editor** (new, open, attach for writing), not by `new_arena`, `shared.create` or a
  read-only attach: those keep the numbers of the specification, or may not write.
- **The cost of `make` is cut (3000 makes: 2.0 s to 0.43 s, 681 to 144 us each; in C 635 to 33 us).** Three causes, three
  changes. A step of a walk read the root's layout again (`walk_t`: read once per walk). The new object was looked up by
  id to be hung into its ring (the caller knows where it stands). And a band whose holes were all too small was walked
  from the lowest hole to the end for every object: the root has a bound for the biggest hole (`world.hole_max`, the tenth
  world word: 432 bytes), and `make` looks for a hole only when its object could fit. What is left is the search for the
  section of an object that could fit a hole (a walk to the borders): a list of the borders would take it away.

## The weight of the type library

The user's observation: the base types (u8, uint, ...) have no weight, so one that is made again lands behind `temp`, like
`point` and the native code did. His decisions: an own border `core` with the highest weight for the area of the core;
what is made later without a weight stays at the end ("the maker has to say what weight"), the module tree is what
orders it; process data and function stacks may be `temp` or `state`, to be seen when they exist.

### Chosen: the border `core` and the weight of the core on the bootstrap

**Why the weight of the border:** every section's objects have the weight of their border (192 for `original`, since the weight became one byte; it was 4000). The
objects of the bootstrap therefore stand in front of `core`, and a type that is made again with that weight takes the
room in front of it. The analyst checks it like every weight.

**Cost:** a weight for each of the 34 objects, the border takes the id 35 (all the borders behind it move up by one: the
band has 58 objects), and nothing may be heavier than the core under the image (the weight was 8000 as a word, it is 255
as a byte: see the next entry).

### The questions that were open, and the answers

- **The native code has the weight of the core** (`native.fill`, with `weight` for another section or None): its type
  `intrinsic` is a base type, so the code is a part of the type library. The section of `core` grows for it.
- **The editor offers a section, not a number:** a list (the end of the band, then every border with its weight and its
  room); the default is the end of the band, as it was.
- **Stacks of functions go to `temp`, the data of a process to `state`** (a process may be kept, a stack does not
  survive a restart). Neither exists as an object yet; the table in `arena-bytes.md` says it.
- **The branch `night` keeps its commits and is pushed** (the user's decision).

### Chosen: the weight is one byte of the prefix (256 classes)

The user asked what size the weight is: a whole word of 64 bits, for a dozen classes. Decided: **one byte**, in the
prefix behind the payload length, switched by the cap bit that switched the word (caps byte 3, bit 0). The role
`alloc_weight` stays a name of the Python and C++ faces (`word("alloc_weight")`, `words={"alloc_weight": 192}`), but it
is no word of the grid any more: it has no bit in `words_mask` and no place in `word_offset`; `weight_set` is its door.

- **The classes:** `core` and the root 255, `original` 192, `changed` 160, `state` 128, `registers` 96, `index` 80,
  `temp` 64. The first handful of objects of the core stands at the top of the scale, as the user wanted. A weight
  above 255 is refused (invalid) by `make`, `move`, `word_set` and the fuzzer's forms.
- **What it saves:** the estimate that was given in the chat (150 to 250 bytes for two bytes) was wrong. Measured: two
  bytes would save only 8 bytes, because the prefix is padded to 8 anyway and the word was the only thing in it; **one
  byte saves 336 bytes** of the finished band (7680 to 7344; 312 of them without the rooms before the borders: 4376 to
  4064), because the prefix has a free byte where the word took 8. The root is 424 bytes, the `u8` type 80.
- **The format changed again** (the layout is 80 bytes, the prefix has one more field): bands saved before this are no
  bands of this build. Nothing keeps old bands alive yet, as before.
- **The viewer** shows the weight byte as its own run of the bytes ("weight (class)") and the compact dialog asks for a
  weight between 0 and 255.

### Proposed: the page `code.md` (draft, nothing agreed)

After the old stories and the intrinsics draft were set aside, the owner asked for one spec built only on the objects,
the caps and the band. `docs/specs/proposed/architecture/code.md` proposes, in 15 rules: dotted paths and how they resolve,
how an id is kept (a world word `tree` that counts releases and moves; the one format change it asks for), the
contract of an intrinsic (position independent, no state, parallel, data from outside, a read valid while the
structure holds still, a bounded stack), calls (outside callers resolve, find the code and call; an intrinsic is a leaf
for now), and the primitives of the machine (only the atomics and the spin hint that the core uses today). The source
language, the compiler, the body of other functions, lifetime, the entry form, the stack model and calls between
intrinsics are listed as open on purpose.
- **Added on 2026-11-23 (the owner's design, not agreed as a spec):** the original intrinsic never runs. It is a
  holder; the code runs in an instance, a copy in `temp` under a new id with `use_count` and `successor`, and `O`
  has `current` for the newest. A used instance stands still, a mover treats it as a wall, enter takes the lock of the
  structure for a moment, leave takes none. See rules 16 to 22 of `code.md`.

### Proposed: the page `locks.md` (draft, nothing agreed)

The owner called the lock of the root a bottleneck and asked to secure only the environment of a write.
`docs/specs/proposed/architecture/locks.md` reads the footprint of a `make` from the code (check, room, fill, publish), proposes
one small lock for each shared thing (the ring of a holder, the allocation, the ids; the index of the ids is one atomic
word) so that fill happens outside any lock, splits the epoch for readers (`moves`, `tree`, the version of a holder),
asks for whole-word stores, and proposes an index of the holes (the index of the ids cannot hold them: a hole has no
id). Open on purpose: where the locks stand, how a reserved room shows in the band, and the circle of the ids.

### Rewritten on 2026-11-25: `locks.md` with counted ids and holes that are objects (draft, nothing agreed)

Three ideas of the owner, written down as rules: (1) an id is **counted** (`next`, one atomic add) — the rule is only
to count forward, the register of free ids goes, the index becomes a hash table and stays an accelerator; that an old
id stays unused for ages is a consequence of counting, and that it can name a new object after the 2^64 turn is
inevitable, not a promise. (2) **Holes are objects** with `identity.me`, the whole band is covered (the room behind
the frontier is the last hole), room is made by cutting a piece from the back of a hole with one compare-and-swap on
its length, a hole is taken whole or left with at least the smallest hole, and holes are joined to the right only.
(3) The locks are the footprint: the ring of a holder, the circle (open), an object; the rare exclusive door moves
live objects. Draft reading of a release: the object becomes a hole **corpse** (same id, same place); the other
reading (a fresh hole id) is open — both fit in a way. See the open list at the end of the page.

### 2026-11-25: live specs restarted from the object header

The architecture pages, glossary, and the drafts above were moved to `docs/specs/proposed/` (parked, not agreed,
excluded from the Sphinx build). The live tree starts again at
`docs/specs/architecture/object/header.md`, empty, with pages added in short sections on request. Sphinx uses Furo
(`pip install -e '.[docs]'`, `make -C docs/specs html` / `latexpdf` / `serve`). Code comments that pointed at
`arena-bytes.md` now point at the proposed path until that page is rewritten.

