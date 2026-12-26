# The `band` cluster

pymergetic.rxf.intrinsic.band — the C face of the band reader. The cluster
(docs/specs/architecture/intrinsics.md — Band reader & writer): band_open, band_walk,
band_write, band_save. Stage 2 (docs/specs/architecture/plan.md — Build order) carries
the reader half: open and walk. This header holds the shapes the two doors share — the
opened band and the walk step — nothing else. It is a helper in a header, compiled into
every band unit that needs it; no door is compiled from it. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

## `pymergetic_rxf_intrinsic_band_opened_t`

The opened band (docs/specs/architecture/object/addressing/id-index.md): the answers of
band_open — where the band lives, what its words say, where the root stands. Everything
a reader needs before it walks.

| member | says |
|---|---|
| `band` | the first byte of the band (the root's gate) |
| `band_len` | how many bytes the caller says the band has |
| `root_off` | the offset of the root: 0 — the root is the band's start |
| `world_offset` | band.world.offset: physical address of the first byte |
| `world_size` | band.world.size: size of the band in bytes |
| `world_mint` | band.world.mint: next fresh id |
| `world_end` | band.world.end: id of the last border |
| `border_weight` | border.weight of the root: the highest |

## `pymergetic_rxf_intrinsic_band_step_t`

The walk step (docs/specs/architecture/intrinsics.md — band_walk): one object at a
time, gate, size, next — the scan under everything. No index required, the frontier as
its bound.

| member | says |
|---|---|
| `off` | where the object stands (the gate) |
| `len` | its size, gate to end, padded |
| `id` | identity.me, when the object carries it; 0 otherwise |
| `has_id` | 1 when the object has the identity.me word |

## The constants of `pymergetic.rxf.intrinsic.band`

| constant | value | says |
|---|---|---|
| `PYMERGETIC_RXF_INTRINSIC_BAND_MAGIC` | `0x216A6230667872ull` | ! j b 0 f x r (LE of "rxf0bj!\0") |

## `pymergetic.rxf.intrinsic.band.open`

pymergetic.rxf.intrinsic.band.open — check the magic, the frontier, the sections;
answer the root. The job (docs/specs/architecture/intrinsics.md — Band reader): the
seat's minimum — find the band, read the root, resolve names, pick the arch, call init.
open reads the root object at the band's start, checks the magic stamp
(docs/specs/architecture/object/caps/magic.md) and answers the world words
(docs/specs/architecture/object/caps/groups.md — the world words are the band's own
metadata). Naming (docs/specs/architecture/module-layout.md): the C face of
pymergetic.rxf.intrinsic.band.open is pymergetic_rxf_intrinsic_band_open; the C++ face
is pymergetic::rxf::intrinsic::band::open.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`,
{doc}`../architecture/object/caps/groups`, {doc}`../architecture/object/caps/magic`.

### `pymergetic_rxf_intrinsic_band_open`

```c
int pymergetic_rxf_intrinsic_band_open(const uint8_t *band, size_t band_len, pymergetic_rxf_intrinsic_band_opened_t *out)
```

Open a band: read the root at band (its gate is byte 0), check the magic stamp, answer
the world words. Returns 0 on success; -1 when the root is malformed or the stamp is
not the word of a band (magic.md: different is refused).

**Refusals.** Returns 0 on success; -1 when the root is malformed or the stamp is not
the word of a band (magic.md: different is refused).

**C++** — `pymergetic::rxf::intrinsic::band::open`:

```cpp
static inline int open(const uint8_t *band, size_t band_len, opened_t &out)
```

**Python** — `from pymergetic.rxf.intrinsic.band import open`.

## `pymergetic.rxf.intrinsic.band.save`

pymergetic.rxf.intrinsic.band.save — compact, index, freeze — the image a restart can
open. The job (docs/specs/architecture/intrinsics.md — Band reader & writer): the last
writer step. The pairs follow the objects (id-index.md); save rebuilds the index tables
over the band as it stands, writes world.size (the frontier of the living band) and
freezes the image: what a restart's `open` reads back. Compaction is alloc's half
(Stage 6); save freezes what stands. Round K1 — the multi-table save (id-index.md — How
the tables grow): the root's table saturates at its own size and the overflow rides new
alloc objects behind it — every table twice the one before, up to 2^20 pairs, the ring
closed through index.prev/next. A new table is an object like the others: identity.me
(a fresh id from the mint) and the four index words, no tree words, no name —
id-index.md's picture — made at the frontier, the writer's only fresh space. The
section law (id-index.md: "an alloc object is made in the section of its parent") names
the ring's head as the parent — the root — so the tables belong to the root's section;
the owner's long-term law puts one table behind each border, the section's own lookup
room — a follow-up round wires it (the ring stays one ring today). ROUND M2 — THE
FRONTIER WORKROOM: the working set rides the band's own room, never the call stack. The
sort's scratch is the ROOT TABLE'S OWN PAYLOAD when the census fits it and no table
grows (the pairs land there anyway — the widest free room a saved band owns), else the
FRONTIER room: the new tables lay at its head (the writer's placement law — world. size
ends where the tables end), the scratch rides behind them. No fixed cap, no stack
array: the census the band carries is the census the save sorts; a room too short for
the scratch plus the planned tables is refused whole, never half-frozen (save.c's
header names the move order and the measured sort cost). Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_band_save`

```c
int pymergetic_rxf_intrinsic_band_save(uint8_t *band, size_t band_len, size_t frontier)
```

Freeze the band: rebuild the index tables from a walk (index. build collects and sorts
the pairs — the root saturates at its own index.size, the overflow rides the ring's
tail tables, new ones laid at the frontier when the room runs out), rewrite world.size
to the frontier the freeze ends at (the tables moved it). The caller holds the root's
gate lock (a world word is a root edit, groups.md). The pairs must be unique and the
mint must sit above every existing id. Returns 0 on success; -1 when the band is
malformed or the room is short (the working set rides the band's own room — the root
table's payload, the frontier room behind the planned tables; a band too tight for its
own census is refused whole).

**Refusals.** Returns 0 on success; -1 when the band is malformed or the room is short
(the working set rides the band's own room — the root table's payload, the frontier
room behind the planned tables; a band too tight for its own census is refused whole).

**C++** — `pymergetic::rxf::intrinsic::band::save`:

```cpp
static inline int save(uint8_t *band, size_t band_len, size_t frontier)
```

**Python** — `from pymergetic.rxf.intrinsic.band import save`.

## `pymergetic.rxf.intrinsic.band.save_seat`

pymergetic.rxf.intrinsic.band.save_seat — the seat's trampoline for the save door
(ROUND DS). The header is the ABI: one function forwarding the save door's own C ABI —
the trampoline the seed's Binary carries when the door's real body stays outside the
subset (the seat's service, save_seat.c's own law).

### `pymergetic_rxf_intrinsic_band_save_seat`

```c
int pymergetic_rxf_intrinsic_band_save_seat(uint8_t *band, size_t band_len, size_t frontier)
```

The seat trampoline: patch the save door's frontier word (band, band_len, frontier) and
hand the words to the door — the trampoline carries the one baked bridge word, the door
owns the freeze (the tables, world.size).

**C++** — `pymergetic::rxf::intrinsic::band::save_seat`:

```cpp
static inline int save_seat(uint8_t *band, size_t band_len, size_t frontier)
```

**Python** — the binding of this package carries no name of this leaf.

## `pymergetic.rxf.intrinsic.band.walk`

pymergetic.rxf.intrinsic.band.walk — step object by object: gate, size, next — the scan
under everything. The job (docs/specs/architecture/intrinsics.md — Band reader): the
reader of last resort. No index required, one object at a time, the frontier as its
bound. Everything faster builds on it
(docs/specs/architecture/object/addressing/index.md — Reading the band from start to
end: offsets and sizes, the walk steps over each object by its size). Naming
(docs/specs/architecture/module-layout.md): the C face of
pymergetic.rxf.intrinsic.band.walk is pymergetic_rxf_intrinsic_band_walk; the C++ face
is pymergetic::rxf::intrinsic::band::walk.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`,
{doc}`../architecture/object/addressing/index`.

### `pymergetic_rxf_intrinsic_band_walk`

```c
int pymergetic_rxf_intrinsic_band_walk(const uint8_t *band, size_t band_len, pymergetic_rxf_intrinsic_band_walk_t *cursor, pymergetic_rxf_intrinsic_band_step_t *out)
```

Step to the next object: read the one at cursor->off, answer its offset, its size and
its id (identity.me, when it carries the word). Returns 1 while an object was read, 0
at the end of the band, -1 on a malformed object (the walk stops).

**Refusals.** Returns 1 while an object was read, 0 at the end of the band, -1 on a
malformed object (the walk stops).

### `pymergetic_rxf_intrinsic_band_walk_t`

The walk cursor: where the walk stands. An object starts on an 8-byte boundary and its
size is a multiple of 8 (docs/specs/architecture/object/index.md), so the walk steps in
8s. Start at 0; each step answers the object at off and moves on.

| member | says |
|---|---|
| `off` | the next object to read; the walk ends when it reaches end |
| `end` | the bound: the frontier, band_len of open |

**C++** — `pymergetic::rxf::intrinsic::band::walk`:

```cpp
static inline int walk(const uint8_t *band, size_t band_len, walk_t &cursor, step_t &out)
```

**Python** — `from pymergetic.rxf.intrinsic.band import walk`.

## `pymergetic.rxf.intrinsic.band.write`

pymergetic.rxf.intrinsic.band.write — lay a run of objects onto fresh space, the
writer's primitive. The job (docs/specs/architecture/intrinsics.md — Band reader &
writer): the writer's primitive. A run of already-made objects (core.make wrote the
bytes) lands on fresh space: the writer appends them at the frontier and answers the
offsets. Fresh space means no hole search (alloc.make, Stage 6, is placement between
living objects); this door is what builds a band from outside — the seat's minimum and
the tools' writer. Naming (docs/specs/architecture/module-layout.md): the file is the
path — every name below carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_band_write`

```c
int pymergetic_rxf_intrinsic_band_write(uint8_t *band, size_t band_len, size_t *io_frontier, const uint8_t *obj, size_t obj_len, size_t *out_off)
```

Append one made object (obj, obj_len bytes — a whole object, already padded to 8) at
the frontier of the band. The band buffer must have the room; the caller's frontier
moves. Returns 0 on success; -1 when the room is missing or the object is not 8-aligned
in length. out_off answers where the object landed.

**Refusals.** Returns 0 on success; -1 when the room is missing or the object is not
8-aligned in length. out_off answers where the object landed.

**C++** — `pymergetic::rxf::intrinsic::band::write`:

```cpp
static inline int write(uint8_t *band, size_t band_len, size_t &frontier, const uint8_t *obj, size_t obj_len, size_t &out_off)
```

**Python** — `from pymergetic.rxf.intrinsic.band import write`.

