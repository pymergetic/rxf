# The `index` cluster

pymergetic.rxf.intrinsic.index — the C face of the id & index machinery. The cluster
(docs/specs/architecture/intrinsics.md — Id & index machinery): next, build, lookup,
drop. The id→offset tables are the fast door behind id addressing
(docs/specs/architecture/object/addressing/id-index.md); their upkeep is the band's
job. This header is the package face: the shapes the leaves share — nothing here
compiles into a unit of its own. Naming (docs/specs/architecture/module-layout.md): the
file is the path — every name below carries the prefix of this folder.

## The constants of `pymergetic.rxf.intrinsic.index`

| constant | value | says |
|---|---|---|
| `PYMERGETIC_RXF_INTRINSIC_INDEX_PAIR_BYTES` | `16u` | — |

## `pymergetic.rxf.intrinsic.index.build`

pymergetic.rxf.intrinsic.index.build — rebuild an id→offset table after churn. The job
(docs/specs/architecture/intrinsics.md — Id & index machinery): the pairs follow the
objects (docs/specs/architecture/object/addressing/id-index.md — The pairs are sorted,
sorted by id over all alloc objects together). After churn the tables no longer say
what stands: build walks the band, collects the id of every object that carries
identity.me, sorts the pairs and rewrites the tables — the root first, new alloc
objects behind it while the pairs do not fit. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`,
{doc}`../architecture/object/addressing/id-index`.

### `pymergetic_rxf_intrinsic_index_build_collect`

```c
int pymergetic_rxf_intrinsic_index_build_collect(const uint8_t *band, size_t band_len, uint64_t *out_pairs, size_t max_pairs, pymergetic_rxf_intrinsic_index_built_t *out)
```

Walk the band and collect the id/offset pairs: every object that carries identity.me,
in rising id order (ids are made in rising order; a walk in offset order is not id
order — build sorts). out_pairs answers count pairs (id, offset), the caller provides
room for max_pairs. Returns 0 on success; -1 when the band is malformed.

**Refusals.** Returns 0 on success; -1 when the band is malformed.

### `pymergetic_rxf_intrinsic_index_built_t`

The rebuild plan: what the walk found, and how the tables will look. The caller hands
the answers to band.write (the tables are objects like the others — the builder of
stage 3 lays them onto fresh space).

| member | says |
|---|---|
| `count` | how many ids the band holds |
| `first_table_size` | the room of the root's table (unchanged) |
| `consistent` | 1 when the found ids are strictly rising, 0 otherwise |

**C++** — `pymergetic::rxf::intrinsic::index::build_collect`:

```cpp
static inline int build_collect(const uint8_t *band, size_t band_len, uint64_t *out_pairs, size_t max_pairs, built_t &out)
```

**Python** — `from pymergetic.rxf.intrinsic.index import build`.

## `pymergetic.rxf.intrinsic.index.drop`

pymergetic.rxf.intrinsic.index.drop — drop a table that no longer pays. The job
(docs/specs/architecture/intrinsics.md — Id & index machinery): the upkeep end of the
id→offset tables. A table whose pairs no reader walks (a compacted band rebuilt the
index into fewer tables) costs payload without paying lookups — drop unhooks it from
the alloc ring and answers its offset; the bytes are the allocation's business
(alloc.free). Naming (docs/specs/architecture/module-layout.md): the file is the path —
every name below carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_index_drop`

```c
int pymergetic_rxf_intrinsic_index_drop(uint8_t *band, size_t band_len, size_t table_off, size_t *out_len)
```

Drop the alloc table at table_off: close the alloc ring around it (the neighbours'
index.prev/next), answer its offset (the caller frees the bytes). The root itself never
drops — the first table stays (id-index.md: the root is the first alloc object).
Returns 0 on success; -1 when the table is the root or malformed. out_len answers the
dropped object's length (the room it held).

**Refusals.** Returns 0 on success; -1 when the table is the root or malformed.

**C++** — `pymergetic::rxf::intrinsic::index::drop`:

```cpp
static inline int drop(uint8_t *band, size_t band_len, size_t table_off, size_t &out_len)
```

**Python** — the binding of this package carries no name of this leaf.

## `pymergetic.rxf.intrinsic.index.lookup`

pymergetic.rxf.intrinsic.index.lookup — the id of an object to its band offset, the
fast door. The job (docs/specs/architecture/intrinsics.md — Id & index machinery): read
the pairs of the alloc objects and answer the offset at once. The walk is how the
tables are checked and made again
(docs/specs/architecture/object/addressing/id-index.md); this door is what everything
faster builds on. Naming (docs/specs/architecture/module-layout.md): the file is the
path — every name below carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`,
{doc}`../architecture/object/addressing/id-index`.

### `pymergetic_rxf_intrinsic_index_lookup`

```c
int pymergetic_rxf_intrinsic_index_lookup(const uint8_t *band, size_t band_len, uint64_t id, size_t *out_offset)
```

The offset of an id through the alloc pairs: walk the alloc objects from the root, read
their pairs, follow index.next until the ring closes on the root again. Returns 0 on
success; -1 when the id is not in the band or a table is malformed.

**Refusals.** Returns 0 on success; -1 when the id is not in the band or a table is
malformed.

**C++** — `pymergetic::rxf::intrinsic::index::lookup`:

```cpp
static inline int lookup(const uint8_t *band, size_t band_len, uint64_t id, size_t &out_offset)
```

**Python** — `from pymergetic.rxf.intrinsic.index import lookup`.

## `pymergetic.rxf.intrinsic.index.next`

pymergetic.rxf.intrinsic.index.next — mint the next id: the world word
(`band.world.mint`) names the frontier. The job (docs/specs/architecture/intrinsics.md
— Id & index machinery): the next fresh id. Minting takes it: the caller writes the id
into the new object and the world word moves under the root's gate lock
(docs/specs/architecture/object/caps/groups.md — the world words are the band's own
metadata). Naming (docs/specs/architecture/module-layout.md): the file is the path —
every name below carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`,
{doc}`../architecture/object/caps/groups`.

### `pymergetic_rxf_intrinsic_index_next`

```c
int pymergetic_rxf_intrinsic_index_next(const uint8_t *band, size_t band_len, uint64_t *out_id)
```

The next fresh id of the band. Returns 0 on success; -1 when the root is malformed or
carries no world.mint word.

**Refusals.** Returns 0 on success; -1 when the root is malformed or carries no world.

### `pymergetic_rxf_intrinsic_index_mint`

```c
int pymergetic_rxf_intrinsic_index_mint(uint8_t *band, size_t band_len, uint64_t *out_id)
```

Mint: take the next id and move the frontier. The caller holds the root's gate lock
(the world words are a root edit). The id is verified against the index (M1,
id-index.md): after a counter wrap the candidate may be taken by a living object, so
the door probes lookup and walks the counter past every id the index resolves before it
answers — unwrapped the first probe misses at once (near-O(1) amortized), only a
wrapped counter skips. Returns 0 on success; -1 on a malformed root.

**Refusals.** Returns 0 on success; -1 on a malformed root.

**C++** — `pymergetic::rxf::intrinsic::index::next`:

```cpp
static inline int next(const uint8_t *band, size_t band_len, uint64_t &out_id)
```

**C++** — `pymergetic::rxf::intrinsic::index::mint`:

```cpp
static inline int mint(uint8_t *band, size_t band_len, uint64_t &out_id)
```

**Python** — `from pymergetic.rxf.intrinsic.index import mint, next`.

