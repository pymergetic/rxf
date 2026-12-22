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
the word of a band (magic.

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
(Stage 6); save freezes what stands. Naming (docs/specs/architecture/module-layout.md):
the file is the path — every name below carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_band_save`

```c
int pymergetic_rxf_intrinsic_band_save(uint8_t *band, size_t band_len, size_t frontier)
```

Freeze the band: rebuild the root's index pairs from a walk (index.build collected
them), rewrite world.size to the frontier. The caller holds the root's gate lock (a
world word is a root edit, groups.md). The pairs must be in rising id order and fit the
root's table (count <= index.size); a band that needs a second table is a later stage —
the seed's root holds every pair. Returns 0 on success; -1 when the band is malformed
or the pairs do not fit.

**Refusals.** Returns 0 on success; -1 when the band is malformed or the pairs do not
fit.

**C++** — `pymergetic::rxf::intrinsic::band::save`:

```cpp
static inline int save(uint8_t *band, size_t band_len, size_t frontier)
```

**Python** — `from pymergetic.rxf.intrinsic.band import save`.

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
8-aligned in length.

**C++** — `pymergetic::rxf::intrinsic::band::write`:

```cpp
static inline int write(uint8_t *band, size_t band_len, size_t &frontier, const uint8_t *obj, size_t obj_len, size_t &out_off)
```

**Python** — `from pymergetic.rxf.intrinsic.band import write`.

