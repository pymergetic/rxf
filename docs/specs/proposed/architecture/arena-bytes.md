# The arena, byte by byte

```{admonition} Status: design, built small
The format of the band. The core is rebuilt on the new format: the caps bytes,
the layout law, forms and `make`, the arena with its root, the walk, the
identity circle and the rings, finding by name, moving and releasing objects with
holes and free ids, the fields of the types, and the fill of the 42 bootstrap objects. The numbers on this
page (sizes, positions, the end of the band at 7344 bytes) are checked against it
by tests (see "Proof"). The first format, the word grid, is history:
`attic/docs/specs/architecture/arena-words.md`.
```

The band's first format is a grid of 8-byte words. This page describes a
format without that grid: an object describes itself starting at its
first byte, and only the bytes that exist are stored.

## Terms

### Image

The whole thing. It has two parts: the header part (UEFI, BIOS, WASM)
and the arena.

### Arena

The second part of the image. It can be extended beyond the original
image (after memory detection or similar). It contains the band. Its
positions are relative: a position is a number of bytes from arena byte 0.
So an image can be opened at any address, and nothing has to be moved.

The arena is plain space. It has no header, and nothing lives in it. Its
maximum capacity and its fill marker are data in the root object.

### Band

Lives in the arena and begins at arena byte 0. It begins ultra tiny, with
one root object, and then lengthens.

- The alloc words use these positions, in bytes from arena byte 0, to say
  where the next object is.
- Beside that run the independent ids and the parent / child / name
  structure.
- The band is sorted by weight. The other structures are cyclic, the
  band is not, so it needs defined boundaries. At a boundary the band
  can be cut to build a descendant image that is complete and valid,
  with a defined equipment and build.

## Boundaries

What is clear:

- Inside a boundary every element of the tree is reachable. No orphans.
  This is the one hard rule.
- A high weight cannot be a child of a lower weight. Parents standing
  before their children in the band is not required, but it usually
  results from this.
- The weight order is strict, with borders in between. The part between
  two borders is a section. A cut separates cleanly at a border, and a
  section can later be created anew. It can only go back between the
  same two borders: the strict weight order allows nothing else.
- There are border objects, in the positioning chain and in the module
  tree. A border object carries a weight and a reserve.

### Reserve

Before a border there is free space, so that a section can grow without
allocating again and again. The reserve is carried by the border. Two
things must be told apart:

- The wanted reserve is the word `alloc.reserve` in the border object
  (byte 3, bit 7), in percent of the used size of the section. It is the
  intention, and it stays in a dump.
- The actual gap is the free space before the border. It follows from the
  positions: the border's `alloc.prev` points to the last object of the
  section, and the gap is the border's position minus the end of that
  object.

A dump closes every gap: from front to back, the bytes behind a gap are
moved down, and the alloc positions of the moved objects are adjusted.
Ids and rings are not touched, they do not know positions. Opening a
dump widens the gaps to the wanted reserves again. If the arena is too
small for that, the reserves are made smaller.

The reserve of a border can be changed at runtime by overwriting its word.

### The number of borders

The format fixes no number of borders. The build of an image defines
them, and the weight values stand in the border objects themselves.

### Equipment and build

The border at the end of a cut says what that image is. The root is in
every cut, but every cut is another image with its own equipment and
build, so they are words of the border's own context. What exactly they
hold, and how many fixed fields there are, is not known yet. Experience
will show.

### The first guess

A first guess at the borders, in order (not decided). It is a convention,
not part of the format:

1. the original image
2. with the changed content included (the original content is modified
   anyway)
3. with state data, for a living image
4. with all temp data: the end

### Shared memory

An arena can live in memory that someone else owns: a buffer, or a file that processes map (`/dev/shm` is
shared memory on Linux). `Arena.attach` uses the memory where it is, with no copy; `pymergetic.rxf.shared` makes or
maps the file. Taken during the night run, see `docs/night-decisions.md`, so far not confirmed:

- `create` zeroes the memory and writes the root; otherwise the memory is opened as it is, by the same check as
  every band that comes from elsewhere (`open`). A root that promises more room than the memory has is refused.
- The memory is on a grid of 8; a page of a mapping always is.
- A read-only attach reads, and every door that writes refuses (`PermissionError`). A reader is attached
  read-only unless it asks for more.
- What a writer makes is seen by the readers as it is written: they hold the same bytes. A second process,
  in python or in C, finds the object without opening the arena again, and an object a C process makes is
  found by the python arena that was attached before.
- Many processes may map the band and write it: the doors that write take the lock of the root for their time and the
  doors that read take none and read again when the structure moved (see "The structure under many hands"). A reader
  therefore never sees a `make` half way; a read that needs many doors is made stable with the epoch (`stable`).
- The arena holds the buffer as long as it or one of its views exists, so a mapping is not closed under it
  (`close` raises while a view is held).

### Native code

The functions of the library are also machine code. `object/__impl__.c` wraps single functions, and built
freestanding each wrapper is one flat blob: no relocation, no data section, no helper left, at every optimisation
level, so the bytes run at any address. A step behind the bootstrap puts them into a band as objects
(`pymergetic.rxf.native`); the bootstrap does not know it. Taken during the night run, see
`docs/night-decisions.md`, so far not confirmed:

```
rxf
`- native                 module
   `- x86_64              module, one per machine: everything of the machine is in it
      |- intrinsic        type, base `intrinsic` of the bootstrap (context [1, 32]): what its instances are
      |- caps_at          instance of the type `intrinsic` of the machine: its payload is the machine code
      |- layout
      `- ...
```

- The type of a machine, also named `intrinsic`, inherits the bootstrap type `intrinsic` (id 32). It stands in the module of the machine, like `u8`
  stands in `uint`, and there is one per machine. Its instances are the functions, the
  name is the name of the function, the payload is the code. The type gives no payload length: a function is
  as long as its code.
- The modules and the type are made behind the schema, so they take the next ids. Nothing of it is a bootstrap
  object, and a second machine takes the module `native` that is there.
- The step carries code for any machine. Running needs the machine: `load` copies the bytes into an
  executable page and calls them as C functions, on x86_64 Linux only, and refuses on another host.
- Nothing is compiled by the arena. A build step (`tools/snippet_blobs.py`) makes the bytes and gives them to
  `fill`, so the band holds bytes and no source.
- What the type library says is protected by the schema: the machine type names `intrinsic` as its base, so
  `intrinsic` is not released while the type stands, and the machine type is not released while a function
  is an instance of it.

### Weights and sections

The band is sorted by weight, and a border ends a section. Taken during the night run, see
`docs/night-decisions.md`, so far not confirmed:

- An object has a weight when it has the cap bit `alloc.weight` and the byte is not 0. The weight is **one byte**
  in the prefix (256 classes, 0 to 255), not a word. The borders stand in the order of falling weight; the first
  guess is 255, 192, 160, 128, 96, 80 and 64 (`core`, `original`, `changed`, `state`, `registers`, `index`, `temp`).
  The weight of the root is 255 too, and it is in no section.
- An object of weight `w` stands in the section that ends at the first border whose weight is not above `w`.
  So 255 is before `core`, 192 to 254 before `original`, 160 to 191 before `changed`, 128 to 159 before `state`, 96 to
  127 before `registers`, 80 to 95 before `index`, 64 to 79 before `temp`. Nothing is heavier than `core` under the
  image: 255 is the highest class there is.
  An object without a weight, or with a weight of 0, and an object with a weight below every border stand behind
  the last border, where the band grows.
- The room in front of a border is the reserve of its section: a hole, left by `make` with `gap` in front of the
  border (the room and the border are one step, so a band that runs out of room has neither). The first guess is
  the reserve of the border in percent of the used size of the section, and at least 256 bytes, on the grid of 8.
- `make` takes, for an object of a weight, the lowest hole of its section that fits, first fit. When there is
  none, the section grows (see "A section grows"). An object without a weight takes the lowest hole behind the
  last border, or the frontier; the holes in front of a border are for the objects of that section only. A
  border is never put into a hole: it stands at the frontier.
- A border with a weight is lighter than the last border before it: `make` refuses (invalid) a border that is
  not. A border without a weight orders nothing.
- A high weight is not the child of a lower one: `make` and `move` refuse it (invalid). An object or a parent
  without a weight says nothing.
- A hole of a released object that touches the reserve is one hole with it: the section gets the room back.
- The root says a bound for the biggest hole (`world.hole_max`): no hole is bigger. `make` looks for a hole only when its
  object is not bigger than the bound, so a band whose holes are all too small is not walked to learn it. The bound
  is exact after every release, `compact` and growth of a section; a make that has walked past every hole lowers it
  to what it saw; `open` refuses a band with a hole above it (a bound that is too high is only slow).
- What stands in which section is settled by whoever makes it: the arena puts an object where its weight says and
  leaves an object without a weight at the end of the band, so a maker that wants a place says the weight. The
  convention of the build:

  | Section | Weight | What stands there | Who says it |
  |---|---|---|---|
  | `core` | 255 | the type library: the modules, the base types, the image (the bootstrap), a library type that is made again, and the native code (its type `intrinsic` is a base type) | `bootstrap`, `native.fill` |
  | `original` | 192 | what the image ships besides the type library: the fields of the base types (room for 16) | `fill_schema` |
  | `changed` | 160 | what was changed in the shipped image | the maker |
  | `state` | 128 | the state of a running image that is kept: the data of a process | the maker |
  | `registers` | 96 | the bookkeeping that has to stay: the register of the free ids (it cannot be built again, because `set_mint` skips ids that are no free ids) | the arena |
  | `index` | 80 | what can be built again from the band: the index of the ids (optional in a saved image) | the arena |
  | `temp` | 64 | what is disposable: the stacks of functions, anything that does not survive a restart | the maker |
  | the end | none | whatever a maker did not place: the module tree says where it hangs, the band does not care where it stands | nobody |

  An object that is made again keeps its section only when its maker says the weight again.

The analyst names a border that is not lighter than the one before it, an object that stands outside the
section of its weight, and a child that is heavier than its parent.

### A section grows

A section whose room is used up grows into the room of the sections behind it. The border that ends it moves up,
and with it everything between the border and the nearest hole behind it (the room of a later section, or the room
behind the frontier). Only the border moves when the room of the next section stands right behind it. The nearest
hole that holds what is needed is the source: it is the cheapest, and the sections behind it do not move. A section
takes a slack of 256 bytes on top of what it needs, so that it does not move for every object, when the hole has it;
when the band has no room for the slack, it takes what it needs. `make` says `no_space` only when the band itself
has no room left, and then it has written nothing.

**How compact the band has to be.** The root has a world word `tight`, a weight: the sections whose border weighs this
much or more are tight, and the rest may keep room. A tight section grows by what it needs and no slack, so it stays
compact; a section behind them takes its slack and is moved less often. `compact(weight)` writes the weight and pulls
the band together up to it: the objects of the tight sections move down over the holes, and the room that is freed is
one hole where the next section begins (room again behind the frontier when every section is tight). So a running
band is not shuffled for every object, and a band that is saved as an image is pulled together first (`compact`
with the weight of the last section that the image carries). `compact(0)` closes nothing and says that no section is
tight. A release in a tight section leaves its hole until the next `compact`: the word is the line `compact` draws and
the slack a section takes, not a law of the band.

Moving is a copy of bytes and a new count of the holes: nothing in the band stores the position of an object that has
no weight (the rings and the circle are ids), and the alloc words do not chain. So the ids stay, and what a reader
holds from before (a position) is void after any door that writes: the positions of the objects behind the
border have changed. Hold ids, not positions. A python view of an object with an id remembers the id and checks it
on every use: a view of an object that moved or was released says so (`StaleViewError`) and never reads another
object; a view taken again by id (`Arena.object`) is right. A view of a hole or of the root's gate can still be used
while a writer died in the structure (the lock is taken and given back through it).

## Room, opening and finding

### Reserve and commit

An object is appended at the frontier, the fill marker in the root. When the
size of an object is not known before it is written, the room is taken in two
steps. `reserve(bound)` says the position the object would stand at, which is
the frontier, and checks that `bound` bytes fit. It takes nothing and keeps no
state: two reserves in a row say the same position, and a crash leaves no
half-taken reservation. `commit(at, actual)` takes the room with the actual
size, only at the frontier and with `actual` on the grid of 8.

### Opening an arena

An arena that was made elsewhere (a file, shared memory, another host) carries
its own account: the root says how big it is. So it is checked once, when it
is opened, and trusted after that. The check: the root has the shape it always
has, the limit is no more than the memory there is, the frontier lies inside
the limit and on the grid of 8, the mint is a number that can be given, the walk
from byte 0 covers the band exactly with objects that are whole and counts the
holes the world says, and the register of the free ids, when the world names
one, is an object that is well formed. An arena can be opened in more room than
its image had; it then gets the larger limit. The check reads the band as one stable piece (see "The structure under
many hands"): where others write it, it waits for a quiet moment and says `busy` when it gets none.
`open_as_it_lies` is the check without that wait, for whoever recovers a band that a writer died in.

### Finding an id

An id is a counter, never a place. It is found by walking the band from byte 0:
each object is read, its `identity.me` is the existence check, and the next
object stands where the size of this one ends. That is as long as the band, and it
is what the band does without an index.

### The index of the ids

The index is a table with one position per id: an object of the section `index` (weight 80), the child of the
root, named `index`, with the table as its payload (8 bytes per id). The world says where it stands
(`world.index`, a position, 0 while there is none). The doors keep it: `make` writes the position of what it made
(and makes the table larger, twice the room, when the mint outgrows it, and releases the old one), `release`
clears it, and whatever moves objects (a section that grows, `compact`) writes the table again, in one walk.
`index_build` makes it when the band has none and writes it again when it has one; `index_drop` takes it away.

It is an accelerator and nothing else. A position the table gives is checked against the object that stands there (its
`identity.me` is the id asked for), and an id that is not in the table, or whose entry is wrong, is looked for by
the walk. So a missing or stale index costs time and never gives a wrong answer, and an image may leave it out: the
editor builds it when it opens a band for writing, and `save(index=False)` writes an image without it. `open`
checks only that the word is a place in the band; the analyst has the law `index`: it stands where the world says,
every object has its place in the table, and an id that is not there has none. The index is the arena's own: the
doors do not release it (invalid), as they do not release the register of the free ids.

Measured on 1500 objects: 300 lookups take 0.2 ms with the index and 69 ms with the walk.

## The structure under many hands

Many processes may map one band and write it. The structure (the circle of the ids, the holes, the register of the free
ids, the frontier, the rings) is one thing, and one door changes it at a time:

- **The lock.** Every door that writes (`make`, `move`, `release`, `commit`, `fixed_length_set`, `free_ranges_set`,
  `world_set`) takes the lock of the root, bit 6 of its gate, for its own time. A writer that finds it taken tries a
  bounded time (about a tenth of a second) and says `busy`; whoever gets `busy` asks again. Inside, the doors call each
  other only in their inner forms (`*_locked`, `*_raw`), so nothing takes the lock twice.
- **The epoch.** The last world word of the root. A writing door moves it to odd after it took the lock and to even
  before it gives the lock back: at least two higher after every write (more when the door wrote before it knew
  whether it would refuse). A door that refused has written nothing, and
  puts the epoch back to what it was.
- **The readers take no lock.** A door that reads (`layout_at`, `next`, `locate`, `find`, `world_get`, `fixed_length`,
  `free_ranges_get`, `reserve`, `children`, `open`) reads the epoch, reads, and reads the epoch again. When it was odd
  or moved, what was read may have been torn, and the read starts again; after a bounded number of tries the door says
  `busy`. So a reader never keeps a writer from writing, and never gets a half-written band.
- **The version word of a holder.** A holder has `version.current`, odd while one of its rings is changed and two
  higher after every change (the root has none: its version is the epoch). `children` reads a ring as one piece and
  checks the holder's version as well as the epoch.
- **Many doors, one read.** A read that takes many doors (a walk over the band, the analyst, the viewer) is stable
  only as a whole: `stable(arena, read)` runs it until the epoch held still, and says `BusyError` when it never does.
  `frozen(arena)` holds the structure still for a block: it takes the lock of the root without moving the epoch.
  Readers go on, and writers get `busy`.
- **A writer that dies.** It leaves the lock of the root held and the epoch odd, and every door says `busy`. The
  analyst names it (the law `epoch`). `open_as_it_lies` opens such a band, and `recover` clears the lock and makes the
  epoch even; whoever calls it has to know that nobody holds the lock for real.

What it does not do, and what it costs:

- The writers are one at a time. There is one frontier, one circle, one list of holes, one register, and they are
  not split into shards. Writers in many processes are correct, not parallel.
- A reader that meets a constant storm of writers gets `busy` often: in the C stress test (four writers, three readers)
  about one reader answer in a hundred is a real one, and none is torn. That is the price of readers that never
  block. A read that must succeed holds the structure with `freeze`.
- A reader reads the bytes of the band without atomics, between the two readings of the epoch: the answer of a torn
  read is thrown away, never used. (The thread sanitizer reports this, as it does for every sequence lock.)
- `locate` is still a walk over the band, so a read is as long as the band, and the longer it is, the more likely
  the epoch moves meanwhile. The index of the ids that the boundaries foresee would shorten it.

## Byte 0

Byte 0 is the first byte of the caps, the gate. Its bits say which caps
bytes exist, and two of them are about something else.

```
byte 0:   b7   b6    b5  b4  b3  b2  b1  b0
          |    |     |                   |
          |    |     |                   +-- byte 0 exists. Always 1.
          |    |     +-- caps byte 5 exists  (and 4, 3, 2, 1 below it)
          |    +-- LOCK: somebody holds the object
          +-- EXTENSION: extension bytes follow the caps bytes
```

Bit 0 stands for byte 0 itself. It is always 1, so byte 0 gives itself
the 1. This is a necessity of self-description: the first byte allows
itself. A 0 there would be the negative, byte 0 denying itself, and then
nothing would allow the other bytes: byte 0 is the one that allows them.

```
0000 0001   only byte 0 exists
0000 0011   bytes 0 and 1 exist
0000 0111   bytes 0, 1 and 2 exist
0100 0111   the same, and the object is locked
1000 0111   the same, and extension bytes follow
```

The number of bytes that byte 0 and the caps bytes 1 to 5 take is the number of set bits in `byte0 & 0x3F`:
the lock and the extension bit name no byte.

### The lock

Bit 6 of the gate is the lock of the object, taken and given back in one atomic step on byte 0, so every
object has one at no cost in bytes: even a hole has a gate. Nothing of the layout depends on it: a locked object
has the same size, the same places and the same words as an unlocked one, and every reader of byte 0 reads it
atomically (relaxed), because another thread may set or clear bit 6 while it reads.

- `try_lock` answers 1 when the caller holds the lock now and 0 when somebody did already, and changes nothing
  then. Nothing waits in the library: whoever gets 0 does what it wants to do about it.
- `unlock` gives it back. Only the holder may call it.
- A band that nobody works on has no lock set. The analyst names every object but the root that has one (the law
  `locks`): it belongs to somebody who is working right now, or who died. The lock of the root is the lock of the
  structure and is told by the epoch. `open` does not refuse such a band, because a reader
  that maps a live band may find one.
- The doors of the arena take the lock of the root and of no other object (see "The structure under many hands"). There
  is no lock word: bit 6 of the gate is all the lock there is. Who holds it, when somebody needs to know, would be a
  word of the extension that only the objects that want it carry.

### The extension

Bit 7 of the gate says that the caps bytes are followed by extension bytes. An extension byte has the form of the
gate in its bit 0, which is its own anchor, always 1, and a byte whose bit 0 is 0 is no extension byte. Its bits 1
to 6 switch six more words, and its bit 7 says whether another extension byte follows.

```
extension byte:   b7     b6  b5  b4  b3  b2  b1   b0
                  |      |                    |    |
                  |      +--------------------+    +-- this byte exists. Always 1.
                  |      six words: roles 20 + 6(k-1) + 0 ... 5   (k = 1 for the first extension byte)
                  +-- another extension byte follows
```

- An extension byte switches only words, and each bit switches exactly one word of 8 bytes, never a length or a
  flag. So the size of an object is the number of set bits, whatever a reader knows of the roles: a word of a
  role it has no name for is a word it can step over.
- The roles 20 to 61 have no name yet (`role_20` ... `role_61`). Their words follow the named words, in the order
  of the role numbers.
- This build reads a chain of up to seven extension bytes (the roles up to 61). A longer chain is refused
  (reserved): the chain can be longer, a reader has to know how much it reads.
- The chain stands behind the caps bytes and in front of the type. A caps byte cannot be added to an object that has
  a chain, because the chain would have to move.

```
u8 type object, 80 bytes, without an extension:
  0f e1 0f 21 | 04 | 02 | 02 | ff | words ...
  gate caps1 caps2 caps3 type name context weight

the same with the word of role 20 (one extension byte):
  8f e1 0f 21 03 | 04 | 02 | 02 | ff | pad | words ...   the prefix is 9 bytes, padded to 16
  gate caps1 caps2 caps3 E1 ...                    E1 = 0000 0011: its anchor and role 20

with the roles 20 and 39 (four extension bytes):
  8f e1 0f 21 | 83 81 81 05 | 04 | 02 | 02 | ff ...    E1 = 1000 0011: anchor, role 20, another follows
                                                   E2, E3 = 1000 0001: only the anchor and "another follows"
                                                   E4 = 0000 0101: anchor and role 39 (its bit 2)
```

## The caps bytes

The caps bytes after byte 0 hold the cap bits. A cap bit switches
something on in the object. That something is a field. Most fields are
one word of 8 bytes, and the exceptions are listed in "Every bit".

The cap bits are grouped. Bits that are sensibly switched together, or
used as a block, sit together, so that the saving is good.

A group that belongs together fits into one caps byte. Byte 0 can switch
a whole caps byte off, and an absent byte costs nothing, so such a group
can be absent as a whole.

### The groups

A value or a string is complete in byte 1. An object of an arena is also
a ring member with an identity of its own, so a list element needs byte 2
as well.

```
byte 1   type nibble (4) | payload | ring.parent | ring.prev | ring.next
byte 2   identity.me, prev, next, name_len (4) | hold.head, hold.count (2) | 2 free
byte 3   alloc.weight (1 byte of the prefix), span, prev, next (3 words) | magic, context (2) | 1 free | alloc.reserve (1)
byte 4   version.current, back, prev, next (4) | acl.allow, deny (2) | 2 free
byte 5   payload length width (4) | 4 free
         (the gate has two more bits: the lock, and the extension that switches more words)
```

The header bytes of the objects we know (a value or a string as bytes of
their own are what the format can say; an arena only makes objects with an
identity and a ring):

```
value           byte 0 + byte 1             type, payload (the type gives the length)
string          byte 0 + byte 1 + byte 5    type, payload, payload length width
list element    byte 0 to byte 2            type, ring, identity, payload
module          byte 0 + byte 1 + byte 2    type, ring, identity, hold
root            byte 0 to byte 3            type, identity, hold, alloc, magic, context
```

The root is typed, so it has byte 1, with only the type nibble set. Its
byte 0 is `0000 1111`.

### Bit positions

The position of a bit inside its byte is the order of its word in the
object: the words follow in bit order. The type nibble sits in the lower
nibble of byte 1, so `byte1 & 0x0F` is the width in bytes without a shift.

```
byte 1   bit 0  type: 1 byte        bit 4  payload
         bit 1  type: 2 bytes       bit 5  ring.parent
         bit 2  type: 4 bytes       bit 6  ring.prev
         bit 3  type: 8 bytes       bit 7  ring.next

byte 2   bit 0  identity.me         bit 4  hold.head
         bit 1  identity.prev       bit 5  hold.count
         bit 2  identity.next       bit 6  free
         bit 3  identity.name_len   bit 7  free

byte 3   bit 0  alloc.weight        bit 4  magic
         bit 1  alloc.span          bit 5  context
         bit 2  alloc.prev          bit 6  free
         bit 3  alloc.next          bit 7  alloc.reserve

byte 4   bit 0  version.current     bit 4  acl.allow
         bit 1  version.back        bit 5  acl.deny
         bit 2  version.prev        bit 6  free
         bit 3  version.next        bit 7  free

byte 5   bit 0  payload length: 1 byte    bit 4  free
         bit 1  payload length: 2 bytes   bit 5  free
         bit 2  payload length: 4 bytes   bit 6  free
         bit 3  payload length: 8 bytes   bit 7  free
```

### The name

The name is part of the object, not a separate name object. The cap bit
`identity.name_len` says that a name is present: a length of one byte in
the prefix, and the name bytes at the end of the object (see Alignment). A
name that is not set costs nothing. The root has no name: its bit is not
set.

A name has no dot. A path is written the way a python module is (`pymergetic.rxf.types.uint.u8`, see
{doc}`module-layout`), so a dot inside a name would make a path ambiguous: `make` refuses it (invalid, nothing
written), and the analyst names one that is there anyway (the law `names`).

Names are not shared. A shared name object would be referenced from many
sections, and a cut at a border could leave such a reference without its
target, an orphan. Renaming a name can change the object's size, which
involves the allocator. It is rare, while looking up a member by its name
is constant, so reading is made cheap.

## The words

There is no direct rule from a bit to a word anymore. A cap bit switches
a field, and most fields are one word of 8 bytes. The exceptions are the
type (1, 2, 4 or 8 bytes in the prefix), the payload (bytes at the end)
and the caps bytes themselves. The lengths are no words: the name length
is one byte, the context length is one byte, and the payload length is
stepwise (see Payload). The weight is no word either: it is one byte of the
prefix, behind the payload length, in the order of the prefix fields (type,
name length, context length, payload length, weight). The words follow the prefix in the order of the
bits: byte 1 first, the lowest bit first, then byte 2, and so on.

The module `pymergetic` (id 1), relative to its start. It is 96 bytes.

```
+0    1F E1 3F 01 01     byte 0, byte 1, byte 2, byte 3, byte 4
+5    05                 type = 5 (module type), 1 byte
+6    0A                 identity.name_len = 10, 1 byte
+7    FF                 alloc.weight = 255, 1 byte: the weight of the type library (the section that `core` ends)
+8    ring.parent  = 0   the root
+16   ring.prev    = 1   itself, the ring of one
+24   ring.next    = 1
+32   identity.me  = 1
+40   identity.prev = 0  the root
+48   identity.next = 2  rxf
+56   hold.head    = 2   rxf
+64   hold.count   = 1
+72   version.current = 2  the version of the ring: even while nobody changes it
+80   "pymergetic"       10 bytes, at the end
+90   padding            6 bytes, to the multiple of 8
+96   end
```

Every object that holds children carries `version.current` (the arena adds the word to a holder when it is made). A
writer of the ring makes it odd before it changes the ring and even after; a reader that finds it odd, or finds it
changed when it has read, reads again.

The root (id 0). It is 424 bytes. It holds the band, so it has no version word of its own: the epoch of the structure,
the last world word, is its version.

```
+0    2F 11 37 3F 02     byte 0, byte 1, byte 2, byte 3, byte 5
+5    06                 type = 6 (root type), 1 byte
+6    0A                 context length = 10 words
+7    00 01              payload length = 256, 2 bytes
+9    FF                 alloc.weight = 255, 1 byte, pinned
+10   padding            6 bytes, the prefix is padded to 16
+16   identity.me   = 0
+24   identity.prev = 41  the tail of the circle
+32   identity.next = 1  pymergetic
+40   hold.head     = 1  pymergetic
+48   hold.count    = 1
+56   alloc.span    = 424
+64   alloc.prev    = 0  nothing before
+72   alloc.next    = 424  pymergetic
+80   magic         = "rxf0bj!"
+88   world.limit        = the capacity of the arena
+96   world.frontier     = 7344  the fill marker
+104  world.mint         = 42
+112  world.hole_head    = 3328  the lowest hole, 0 when there is none
+120  world.hole_count   = 7  the seven rooms before the borders
+128  world.free_ids     = 0  the id of the register of the free ids, 0 while there is none
+136  world.epoch        = the epoch of the structure: odd while a door writes, at least two higher after every write
+144  world.tight        = 0  from this weight the sections are tight (see "A section grows"), 0: none
+152  world.index        = 0  where the index of the ids stands (a position), 0 while there is none
+160  world.hole_max      = 0  a bound: no hole is bigger (see "Weights and sections"), 0 while there is none
+168  payload: the lengths    256 bytes, one per type id, 0xFF = none
+424  end
```

The type `module` (id 5). It is 80 bytes.

```
+0    0F E1 0F 21        byte 0, byte 1, byte 2, byte 3
+4    04                 type = 4 (the type of the types), 1 byte
+5    06                 identity.name_len = 6
+6    02                 context length = 2 words
+7    FF                 alloc.weight = 255, 1 byte
+8    ring.parent = 3    types
+16   ring.prev   = 4    type
+24   ring.next   = 6    root type
+32   identity.me   = 5
+40   identity.prev = 4
+48   identity.next = 6
+56   number of bases = 1   the context starts here
+64   base = 4               type
+72   "module"           6 bytes, at the end
+78   padding            2 bytes
+80   end
```

The first seven bootstrap objects in the band. All 41 are in "Bootstrap
objects".

```
id  object        at    size
0   root          0     424
1   pymergetic    424   96
2   rxf           520   88
3   types         608   88
4   type          696   96
5   module        792   80
6   root (type)   872   112
```

### Every bit

What each bit adds to the object when it is set. A bit that is not set adds
nothing.

| byte | bit | field | adds | where |
|---|---|---|---|---|
| 0 | 0 | byte 0 | 1 byte, always | prefix |
| 0 | 1 to 5 | caps byte 1 to 5 | 1 byte each | prefix |
| 0 | 6 | lock | nothing: a flag of the gate | - |
| 0 | 7 | extension | the chain of extension bytes, 1 byte each | prefix |
| 1 | 0 to 3 | type, 1, 2, 4 or 8 bytes (at most one bit) | 1, 2, 4 or 8 bytes | prefix |
| 1 | 4 | payload | as many payload bytes as its length says, see Payload | end |
| 1 | 5 | ring.parent | 8 bytes | words |
| 1 | 6 | ring.prev | 8 bytes | words |
| 1 | 7 | ring.next | 8 bytes | words |
| 2 | 0 | identity.me | 8 bytes | words |
| 2 | 1 | identity.prev | 8 bytes | words |
| 2 | 2 | identity.next | 8 bytes | words |
| 2 | 3 | identity.name_len | 1 byte, the length, and as many name bytes as it says | prefix, end |
| 2 | 4 | hold.head | 8 bytes | words |
| 2 | 5 | hold.count | 8 bytes | words |
| 3 | 0 | alloc.weight | 1 byte, the weight class (0 to 255), behind the payload length | prefix |
| 3 | 1 to 3 | alloc.span, prev, next | 8 bytes each | words |
| 3 | 4 | magic | 8 bytes | words |
| 3 | 5 | context | 1 byte, the number of context words, and that many words | prefix, words |
| 3 | 7 | alloc.reserve | 8 bytes, the wanted reserve in percent, on borders | words |
| 4 | 0 to 3 | version.current, back, prev, next | 8 bytes each | words |
| 4 | 4 to 5 | acl.allow, acl.deny | 8 bytes each | words |
| 5 | 0 to 3 | payload length width, 1, 2, 4 or 8 bytes (at most one bit) | 1, 2, 4 or 8 bytes | prefix |
| ext k | 1 to 6 | word of the role 20 + 6(k-1) + bit - 1 (the bit 0 is the anchor, the bit 7 "another follows") | 8 bytes | words |

A word bit is a set bit whose place in the table is "words".

### The size of an object

1. The prefix is byte 0, the caps bytes the mask names, the type width,
   the lengths (name, context, payload) and the weight byte. The number of caps bytes
   after byte 0 is the number of set bits in byte 0 below bit 6, minus one;
   behind them stand the extension bytes, as many as the chain has.
2. If words follow, the prefix is padded to a multiple of 8.
3. The words are 8 bytes for every set word bit.
4. The context words follow the words.
5. The payload bytes and the name bytes stand last, in this order.
6. The whole is padded to a multiple of 8.

The place of a word is the padded prefix plus 8 times the number of set
word bits below it. The popcount stays, for the words.

A reader accepts a caps byte that names nothing (it is empty), and refuses a
set bit in a free place: bits 6 and 7 of bytes 2 and 4, bit 6 of byte 3 and bits 4 to 7 of byte 5. It also refuses an extension
byte without its anchor (gate), a chain that is cut (cut) or longer than it reads (reserved), a payload width
without the payload bit, and a width nibble with more than one bit. A reader that skipped
these bits would read another format.

## Types

The type is a field with a shortened width, a shortcut. The lengths are
shortened too (see Payload). Every other field stays a full word.

The root is typed: it is a special case of a module, and it has no name.
Wanted: the root type inherits from the module type, and the module type
inherits from a general type. That general type is itself just an object
and nothing else. It is the origin of the types. It carries no type: it
is the one object with type width 0.

The type value takes 0, 1, 2, 4 or 8 bytes. Four cap bits choose the
width, and at most one of them is set at a time: one bit for 1, 2, 4 and
8 bytes each, none set for no type. This is checkable without compares.

The four bits are one nibble of a caps byte, in this order. Read as a
number, the nibble is the width in bytes:

```
bits   number   width
0001   1        1 byte
0010   2        2 bytes
0100   4        4 bytes
1000   8        8 bytes
0000   0        no type
```

### The fields of a type

A type says what the context words of its instances mean: it has fields. A field
is an object of the base type `field`, a child of the type whose instances it
describes, so a type that has fields holds (the base types `type`, `root`,
`border` and `field` do, and are 16 bytes bigger for it). The name of the object
is the name of the field, and its context is three words:

- the kind: 0, a number, or 1, the id of an object
- the position: the index of the context word of an instance that the field
  describes
- the run: all ones for one word, or the index of the context word of the
  instance that says how many words, from the position on, the field describes

The bases of a type are the one case that needs a run: a type's context is a
count and then that many ids, so `type` has a field `count` (a number, position
0) and a field `bases` (ids, position 1, the run counted by word 0). The other
base fields: a border has `equipment` and `build` (numbers), the root has its
world (`limit`, `frontier`, `mint`, `hole_head`, `hole_count` and the id
`free_ids`), and `field` describes itself (`kind`, `position`, `run`). The
origin of the types has no type, so nothing says what its context means.

Two things use the fields. The arena, when an object is released: a context
word that a field says is an id must not be left pointing at nothing. And the
reader of an object, which can call its context words by name. The check of a
release reads the fields of the kind id in one walk of the band and the contexts
of their instances in a second, so it needs no index and is as long as the band.
Fields come with a step of their own behind the image (`fill_schema`), and every
arena made by `new_arena` takes it: 58 objects and the 7 rooms, the band ends at 7344 bytes, and the
fields stand in the room in front of `original`, not behind the borders. The
42 bootstrap objects below are the part of it that is the same in every arena;
an arena made without the step does not know which context words are ids. The
fields of a type are not moved to another type: a field describes the type it
hangs under, so a moved field changes the meaning of the words of that type.

## Bootstrap objects

Some objects and types must be assumed to exist. Ids are counted in the
order the objects are created, the root is 0. These ids are taken, so
they are not available as small types.

The tree at the start. An object that is no type says which type it is an
instance of, a type says its base. Every type but `type` itself is an
instance of `type` (id 4).

```
0   (root)                  instance of root
1   pymergetic              instance of module
2   rxf                     instance of module
3   types                   instance of module
4   |- type                 base: -
5   |- module               base: type
6   |- root                 base: module
7   |- border               base: type
8   |- uint                 instance of module
9   |   |- u8               base: type
10  |   |- u16              base: type
11  |   |- u32              base: type
12  |   `- u64              base: type
13  |- int                  instance of module
14  |   |- i8               base: type
15  |   |- i16              base: type
16  |   |- i32              base: type
17  |   `- i64              base: type
18  |- float                instance of module
19  |   |- f32              base: type
20  |   `- f64              base: type
21  |- bool                 base: type
22  |- bytes                base: type
23  |- string               base: bytes
24  |- list                 base: type
25  |- map                  base: type
26  |- class                base: type
27  |- function             base: type
28  |- none                 base: type
29  |- ref                  base: type
30  |- struct               base: type
31  |- method               base: function
32  |- intrinsic            base: type
33  `- field                 base: type
```

This is the bootstrap: the base types and the modules that hold them, and
nothing else. Everything else is created outside the bootstrap, by steps that
run behind it, so the bootstrap does not grow. The image and its borders are the
first such step; the native code, and whatever comes later, are steps of their
own. No id is set aside for them: what is made behind the base types takes the
next id that is free, so the image is 34. The start of the band stays compact by
the weight of its objects, not by the numbers of their ids.

```
34  image                   instance of module, a child of rxf
35  |- core                 instance of border
36  |- original             instance of border
37  |- changed              instance of border
38  |- state                instance of border
39  |- registers            instance of border
40  |- index                instance of border
41  `- temp                 instance of border
```

Everything that inherits nothing else inherits `type`. Only `type` itself
has no base. The root has no name, the others carry their names inline.
The type of the root is id 6, the type of a module is id 5. The
inheritance is root type (6), module type (5), type (4).

Their places in the band:

```
id  object      at    size      id  object      at    size
0   root        0     424       14  i8          1592  80
1   pymergetic  424   96        15  i16         1672  80
2   rxf         520   88        16  i32         1752  80
3   types       608   88        17  i64         1832  80
4   type        696   96        18  float       1912  88
5   module      792   80        19  f32         2000  80
6   root        872   112       20  f64         2080  80
7   border      984   112       21  bool        2160  80
8   uint        1096  88        22  bytes       2240  80
9   u8          1184  80        23  string      2320  80
10  u16         1264  80        24  list        2400  80
11  u32         1344  80        25  map         2480  80
12  u64         1424  80        26  class       2560  80
13  int         1504  88        27  function    2640  80

28  none        2720  80
29  ref         2800  80
30  struct      2880  80
31  method      2960  80
32  intrinsic   3040  88
33  field       3128  112

34  image       3240  88
    (room       3328  336, a tenth of the type library: the room of what is made again)
35  core        3664  104
    (room       3768  1664, the room of the fields of the base types)
36  original    5432  104
    (room       5536  256)
37  changed     5792  104
    (room       5896  256)
38  state       6152  104
    (room       6256  256)
39  registers   6512  112
    (room       6624  256)
40  index       6880  104
    (room       6984  256)
41  temp        7240  104                      end 7344
```

Inheritance concerns the types, so it belongs to the type, not to the
object format. The number of bases is a word of the type's own context,
followed by the base ids in order of importance. These are plain inline
fields: a type has no payload for them. A type can have more than one
base. The other words of a type follow in the same way, as inline fields
of its context.

## Payload

The cap bit `payload` (byte 1, bit 4) switches the payload. Its bytes
stand at the end of the object (see Alignment).

Not everything needs a length word. The payload length is stepwise, to
save bytes. It is either given by the type, which is a flag, or, if that flag is
not set, it has a width of 1, 2, 4 or 8 bytes, one bit per width. The flag
is the absence of all width bits.

The width bits of the payload length sit in caps byte 5, bits 0 to 3, as a
nibble like the type: one bit for 1, 2, 4 and 8 bytes, at most one set.
Byte 5 is only there when the payload has a length of its own. The payload
bit and its width bits are the one group split over two caps bytes, on
purpose: small objects whose payload length comes from the type then need
no byte 5. The lengths stand in the prefix, behind the type, in the order
of the bits.

### The lengths the types give

A value of a type that gives its length (a `u8` has 1 byte, a `u64` 8) says no
length of its own. The reader of one object sees only that object's bytes, and
the walk of the band needs the size of every object, so the length of a type has
to be found without walking the band that is being walked. The root holds it: its
payload is 256 bytes, one for each type id below 256, the payload length of its
instances, or 0xFF when the type gives none. A type says
its length before it has instances, and cannot change it after: the sizes of
those objects would change. The bootstrap says them for the base types: `none` 0,
`u8`, `i8` and `bool` 1, `u16` and `i16` 2, `u32`, `i32` and `f32` 4, `u64`,
`i64`, `f64` and `ref` 8. A type with an id from 256 up gives none: its instances say their
length themselves. Releasing a type takes its length back.

The name length is not a word either. It is one byte, stored as it is,
like the other lengths: a name has at most 255 bytes, per module level.
The limit counts bytes, not characters. A set name bit with length 0 is an
empty name, a name bit that is not set means no name.

## Alignment

Memory is always padded. The unit is 8 bytes.

- Every object starts on an 8-byte boundary, and its size is a multiple
  of 8. At most 7 bytes are lost, at the end.
- Inside an object the order is: prefix, words, bytes.
  - The prefix is byte 0, the caps bytes and the type. When words follow,
    it is padded to 8, so all words lie on 8-byte boundaries.
  - The words follow in bit order.
  - The bytes of variable length stand last: first the payload, then the
    name bytes. So they never push a word out of the grid, and in every
    object with words the payload starts on an 8-byte boundary.
- An object without words (a value, a string) has no grid to keep. Its
  prefix, its context and its bytes follow each other directly, and it is
  padded once, at the end. A `u8` value is 8 bytes.

Because the prefix is padded anyway, a type of 1, 2 or 4 bytes costs
nothing extra in an object with words. Only the width 8 needs another
word.

Numbers are stored little endian, on every host: an image is the same bytes
wherever it is opened.

The 34 base objects end at 3240, the root being 424 bytes of them. Together with
the image and its borders (42 objects) the band ends at 7344: the borders have the room of their sections in front
of them, five holes of 256 bytes, one of 336 and one of 1664 (see "Weights and sections"). Without those rooms it ends
at 4064.

## Releasing, holes and free ids

An object is released in two steps, one after the other. First the links
around it go: it leaves the ring of its parent and the circle of the ids, so it
is unknown. Then it is cleaned up at once: its id is free to be given again, its
bytes are zeroed, and its room is a hole.

Refused, and nothing is written: the root; the register of the free ids; an
object that still holds children (they would be left without a parent); a type
that objects still have, because no object stands without its type; and an
object whose id stands in a context word that a field of its type says is an id
(see "The fields of a type"). `make` keeps the same law from the other side: the
type of a new object has to be an object that exists. The bootstrap is the one
exception, because it is circular: the module `types` has the type `module`,
which `types` holds, so its objects name types that are made later. A context
word that no field describes is only a number to the arena: whoever put an id
there takes it away first.

### Holes

A hole is the room of a released object: a valid, empty object (no identity, no
type, no name, no context, only zeros) of exactly the size it has, so that the
band can always be walked. Its prefix is the gate `23`, the caps bytes 1 and 5
(a payload, and the width of its length) and the length; the rest of its size is
the payload, all zeros. Two holes that touch are one hole, and a hole at the end
of the band is room again: the frontier moves back. `make` puts a new object into
the lowest hole that it fits (exactly, or with room for a hole of at least 8
bytes behind it) before it takes room at the frontier. The world counts the holes
and says where the lowest one is.

### Free ids

An id is given again. The released ids are kept as ranges (a start and a number,
sorted, apart from each other) in the register, an object of the band: a child
of the root, named `free ids`, whose context is the number of ranges it holds and
whose payload is the room for them. It is made when the first id is released, with
room for 4 ranges, and replaced by one of twice the room when it is full: the new
one is made, the ranges are copied, the world points at it, and the old one is
released, so its id and its room are free again like any other. The world says its
id. A release puts its id into the register, next to a range it touches, and
`make` takes the lowest free id before it takes the mint. The register is the
arena's own: it is not released by the doors, and it is no type. It has the weight 96 (the arena says so:
`PYMERGETIC_RXF_ARENA_REGISTER_WEIGHT`), so it stands in the section that the border `registers` ends, and a larger
register, which needs room next to the old one, makes that section grow like any other. (A door that makes the
register may therefore move the objects behind that border: `release` reads the position of its object after the
register is there.) The check of the
ids (walk the band, say every gap, write them into the register) is for a band
that was damaged or written by hand: after the doors alone, the register knows
every id they released, and a register that names the id of an object is refused.

### The place in the ring

`make` and `move` hang an object last in the ring of its parent, or in front of
one of the children of that parent. Hanging in front of the first child makes the
object the first. `move` keeps the id and the place in the band; anything can hang
under the root, the root itself cannot move (it is in no ring), and a target
inside the object's own subtree is refused.

## Kinds

There is only one object. A kind is a pattern of cap bits plus a type
value. The reader is the same for all of them.

| kind | header bytes | example | size |
|---|---|---|---|
| list element, value | `07 F1 07` | `u64`, the type gives the length, with an id and a ring | 64 |
| list element, string | `27 F1 07 01` | `"rxf"`, own length of 1 byte, with an id and a ring | 64 |
| node with children | `07 E1 3F` | module, list, class (name `items`) | 80 |
| type | `0F E1 0F 20` | `module` with one base (without a weight; the types of the bootstrap have one: `0F E1 0F 21`) | 80 |
| border | `0F E1 0F AD` | `original`, with 2 context words for equipment and build | 104 |
| root | `2F 11 37 3F 02` | the world and the lengths of the types | 424 |

A node of an arena that holds children also carries `version.current` (see the module `pymergetic` above): the header bytes
are `17 E1 3F 01` and the object is 8 bytes larger than in this table.

A module, a list and a class have the same header bytes, `07 E1 3F`. Only
the type value says what they are.

A border is a ring member with an identity block, with the alloc words
`weight`, `prev`, `next` and `reserve`, and with a context for equipment
and build.

### Values inline

An element becomes an object of its own only when it needs an id: when it
is shared, edited, or referenced from somewhere else. Everything else
lies inline, in the payload of its container.

The list `[10, 20, 30]` of `u64` shows the difference. As a node with
three elements it takes 80 + 3 x 64 = 272 bytes. With the values inline
it is one object of 88 bytes, header bytes `27 F1 0F 01`, with a payload
of 24 bytes.

## Native code

The type `intrinsic` (id 32) carries small snippets of machine code, the
ones that let us operate the processor. An instance is an object with a
payload: the bytes are the code, and its length is a length of its own
(caps byte 5). The payload starts on an 8-byte boundary, see Alignment.

The machine is told by the type. The module `native` holds one type per
machine, and all of them inherit `intrinsic`. A snippet exists once per
machine, as an object of the matching type. The equipment of a border
names the machines, so an image cut for one machine keeps only its code.

The module `native`, the machine types and the intrinsics are no part of
the bootstrap: they are created behind it, like the image, and the list of
machines can grow. The first machine is x86_64.

The code is position independent, because positions are relative and an
image is opened at any address.

### The library is snippets

The doors of the object library are written so that the same function serves
twice: as the host library (the C++ views, the python module) and, compiled
alone, as the code of an intrinsic. Such a function is a snippet: fixed-width
integers, structs and bit-fields, pointers, `if` and loops, and nothing else.
No C library, no globals, no function pointers, no floating point, no builtins
that can become a library call. A snippet is built into its caller by the
compiler, so a function that is compiled alone has no neighbour to call and
comes out as flat bytes: no relocation, no data section.

## Proof

- `tests/test_rxf_caps.py` builds `tests/rxf_c/caps_bits.c` and `caps_access.c`
  with every C compiler of the machine (gcc, clang): every field of every caps
  byte sits in its bit, and the getters and setters of the caps bytes agree.
- `tests/test_rxf_layout.py` holds the core to a second reading of this page
  (`tests/rxf_model.py`, which shares no code with it): the kinds of "Kinds"
  have the header bytes and the size listed there; for random objects of every
  shape the caps can say, the core writes the very bytes the model writes and
  reads them back; what is no object is refused for the reason that makes it
  none, and an object that is cut is never read.
- `tests/test_rxf_shared.py`: an arena over a buffer is that buffer (a byte written into it is read through
  the view); a buffer that holds an arena is opened as it is; a read-only attach refuses every door that
  writes; what is no arena, is too short for its root, or is not on a grid of 8 is refused; a reader sees what
  the writer makes without attaching again; a second python process and a C process
  (`tests/rxf_c/shm_tool.c`, built with both compilers under the sanitizers), a C++ process
  (`tests/rxf_cpp/shm_peek.cpp`) and a Rust process (`tests/rxf_rust/shm_peek.rs`) list the same arena as the
  writer; an object that the C process makes is found by the python arena that was attached before it ran.
- `tests/test_rxf_native.py`: for every compiler and optimisation level, the blobs are every function of the
  library; `fill` makes the module, the machine type that inherits `intrinsic` and one object per function with
  the bytes as its payload; the arena stays lawful, survives its own bytes, and refuses to release what the
  code stands on; and the `layout` that stands in the band runs and answers, for every object of that band,
  what the views of the arena answer.
- `tests/test_rxf_weight.py`: an object of a weight stands in the room before the border its section
  ends at, a full section says `no_space` and writes nothing, an object without a weight does not take that
  room, a border stands at the frontier, a high weight is not the child of a lower one, the analyst names
  what stands in the wrong section, an opened band keeps its rooms, and random weighted makes, releases
  and moves keep every law.
- Long runs: `RXF_SEEDS=3000 pytest tests/test_rxf_*.py -n 88` and `RXF_FUZZ_SEEDS=1500 pytest
  tests/test_rxf_sanitized.py -n 88` run the random tests and the fuzzer with that many seeds each.
- `tests/test_rxf_arena.py`: the fill makes the 42 objects at the positions and
  with the sizes of "Bootstrap objects", the band ends at 7344 with the seven rooms in front of the borders, the tree is the
  one listed, the root carries the world; the laws of the band (`analyst.py`:
  the walk covers the band, every id lives once, the circle and the rings close,
  counts are true, nothing is an orphan, spans are sizes, types are objects)
  hold on the fill and on random bands; the analyst names the law that a
  damage behind the doors breaks; a refused `make` leaves no trace; room is
  reserved and then committed; an arena opened from its bytes is the same arena.
- `tests/test_rxf_release.py`: finding a child by its name, hanging an object
  elsewhere (`move`), releasing it. Between two calls of a door the laws hold;
  a refused door has written nothing; a count that no band could hold is
  refused instead of walked. Releasing leaves holes of every size (the length of
  a hole takes 1, 2 and 4 bytes), merges holes that touch, gives the room at the
  end back, and gives ids and room to the next `make` (lowest first); a type that
  objects still have is not released; the register of the free ids is made, and
  made larger, as an object, and knows every id the doors released. `make` and
  `move` hang in front of a child. Random operations (makes, releases, moves,
  finds) agree with a model of the tree that is nothing but lists in python.
- `tests/test_rxf_schema.py`: the base types that have context words have fields
  (and the type library describes itself); the bytes of every object of the fill,
  fields included, are the ones the second reading writes; the context words are
  called by name; an object that a context word names as an id is not released,
  for every id of a run, and a number that looks like the id does not count; and the
  analyst names a field that has no kind and an id that is no object.
- `tests/test_rxf_snippets.py`: the functions of `object/__impl__.c`, built
  freestanding at every optimisation level by gcc and clang, are flat (no
  relocation, no data, no helper left behind); their bytes, run from an
  executable page, answer what the library built the usual way answers and what
  the model says.
- `tests/test_rxf_sanitized.py`: the core runs clean under the address and
  undefined-behaviour sanitizers on random bytes, random forms, random arenas
  (makes, releases, moves, finds), arenas with damaged objects, and bytes from
  elsewhere damaged anywhere, the root too, that `open` has to judge, in
  buffers of exactly the size the core may look at. Every section and seed is
  a test of its own, so that the tests run side by side on many cores.
- `tests/test_rxf_module.py`: the python module's ids are the ones listed here,
  and its stub is the one stubgen makes of the built module.

## Open questions

- **More kinds of fields.** A field is a number or an id. Names for the other
  things a context word can be (a position in the band, a length, a text) are not
  decided, and neither is a field that says more than one context word as a whole
  (a pair of numbers).
- **Does a schema inherit.** The fields of a type describe its direct instances,
  and the build does not make an instance of a derived type take the fields of its
  base. That was taken during the night run, see `docs/night-decisions.md`, and is
  not yet confirmed.
- **The weight, and a compact start.** No id is set aside any more. Decided: the
  band keeps its start compact by the weight of its objects (the band is sorted by
  weight, see Boundaries). Built during the night run, see "Weights and sections":
  a weight puts an object into the room of its section. Not decided: how a full
  section grows, and the weights and reserves of the borders (a first guess).

Taken while building, so far not confirmed on this page:

- The lengths of the types are held for the ids below 256 only, one byte each.
- The register of the free ids starts with room for 4 ranges and doubles.
- `make` takes the lowest hole that fits, first fit from the bottom.
- The circle of the ids is in the order the objects were made, not in the
  order of the ids, because ids are given again.
- The check of a release looks at no more than 64 fields of the kind id.
- The run of a field is counted by a context word of the same object, not by a
  number in the field.
