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
| `PYMERGETIC_RXF_INTRINSIC_INDEX_PAIR_BYTES` | `16u` | the id word then the offset word: 8 + 8 |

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

## `pymergetic.rxf.intrinsic.index.chain`

pymergetic.rxf.intrinsic.index.chain — the chain resolver: the truth walk under the
index. THE TRUTH CHAIN (the owner's law, settled 2026-12-24): the prev/next chains are
the band's ground truth, the index is speed, not truth — its authority is derived, and
a door that finds the two in disagreement resolves FOR THE CHAIN. This door is the
chain's reader: it answers id→offset with NO tables at all, the walk identity.md itself
spells (*Finding an id*): "it reads me, and if that is not the id it wants, it steps
over the object by its size and reads the next one" — the walk that needs nothing but
the band. THE MODES this door serves (id-index.md — *The truth chain*): -
ULTRA-COMPACT: a band may ship without tables; this door answers every id the walk
reaches. - REPAIR: a corrupt index (a pair that lies) is healed from OUTSIDE:
chain_lookup names the truth, build + save rebuild the index from the census.
chain_verify crosses the two and names the first disagreement — the repair's own probe.
The circle words (identity.prev/next, identity.md — *The circle*) are the truth DATA
this round wires on the writers' side (the mint-and-lay doors thread them); this door
reads identity.me alone — the walk is the resolver, the circle is the ordering the
walk's answers can be checked against. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_index_chain_lookup`

```c
int pymergetic_rxf_intrinsic_index_chain_lookup(const uint8_t *band, size_t band_len, uint64_t id, size_t *out_offset)
```

The offset of an id through the chain alone — NO alloc pair is read. The walk
(identity.md — *Finding an id*): read me, step over the object by its size, repeat to
the band's end. Returns 0 on success; -1 when the id is not in the band or an object is
malformed.

**Refusals.** Returns 0 on success; -1 when the id is not in the band or an object is
malformed.

### `pymergetic_rxf_intrinsic_index_chain_verify`

```c
int pymergetic_rxf_intrinsic_index_chain_verify(const uint8_t *band, size_t band_len, uint64_t *out_id, size_t *out_chain_off)
```

The disagreement the repair heals: walk the chain and cross every id against the index.
Answers 0 when the two agree, 1 when they disagree — *out_id and *out_chain_off name
the first offender (the chain's answer for it: the offset the truth says), and -1 on a
malformed band. The index is trusted 1:1 in the normal mode (lookup never calls this);
this door is the OUTSIDE probe — the tool a repair runs before it rebuilds through
index.build + band.save.

**C++** — `pymergetic::rxf::intrinsic::index::chain_lookup`:

```cpp
static inline int chain_lookup(const uint8_t *band, size_t band_len, uint64_t id, size_t &out_offset)
```

**C++** — `pymergetic::rxf::intrinsic::index::chain_verify`:

```cpp
static inline int chain_verify(const uint8_t *band, size_t band_len, uint64_t &out_id, size_t &out_chain_off)
```

**Python** — `from pymergetic.rxf.intrinsic.index import chain_lookup, chain_verify`.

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

**Refusals.** Returns 0 on success; -1 when the table is the root or malformed. out_len
answers the dropped object's length (the room it held).

**C++** — `pymergetic::rxf::intrinsic::index::drop`:

```cpp
static inline int drop(uint8_t *band, size_t band_len, size_t table_off, size_t &out_len)
```

**Python** — the binding of this package carries no name of this leaf.

## `pymergetic.rxf.intrinsic.index.fill`

pymergetic.rxf.intrinsic.index.fill — lay a fresh placeholder series behind the temp
frontier, under the register's words. THE FILL
(docs/specs/architecture/object/addressing/id-index.md — *The placeholder mint*): when
the register's cursor is exhausted (or the register is fresh), fill(register_id, n)
lays a series of n placeholder objects at the temp frontier — a BATCH WRITE under the
register's lock, then ONE root edit (the world.mint move rides the M1 wrap-safe mint —
drawn ids stay drawn, an id the index knows is walked past). Each placeholder is a real
object: identity.me (its id), ring.inst .prev/next (self-closed, the batch's own
order), and the NEW placeholder.owner word (caps 8 bit 3) naming the register — the
ownership. The register's words rebind to the new series: hold.inst.head (the first
placeholder's id), hold.inst.count (n), ring.inst.next (the cursor, reset to the head).
The whole fill is one root edit: the ids are taken from world.mint (the mint's own
law), the objects are laid at the frontier, the register rebinds — the caller holds the
root's gate lock and the register's, in ascending id order (header.md's lock protocol).
Naming (docs/specs/architecture/module-layout.md): the file is the path — every name
below carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`,
{doc}`../architecture/object/addressing/id-index`.

### `pymergetic_rxf_intrinsic_index_fill`

```c
int pymergetic_rxf_intrinsic_index_fill(uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t register_id, uint64_t n)
```

Fill the register's series with n fresh placeholders: mint the ids (world.mint,
wrap-safe), lay the objects at the frontier (the batch write), rebind the register's
words (hold.inst.head the first id, hold.inst.count n, ring.inst.next the cursor at the
head). The pairs: each new placeholder's pair lands in the root's table like every made
object's (the same law edition.make and run.make follow). Returns 0 on success; -1 when
the register does not resolve or carry the register's words, the mint refuses, the band
lacks room, or the root's table is full.

**Refusals.** Returns 0 on success; -1 when the register does not resolve or carry the
register's words, the mint refuses, the band lacks room, or the root's table is full.

**C++** — `pymergetic::rxf::intrinsic::index::fill`:

```cpp
static inline int fill(uint8_t *band, size_t band_len, size_t &frontier, uint64_t register_id, uint64_t n)
```

**Python** — `from pymergetic.rxf.intrinsic.index import fill`.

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

## `pymergetic.rxf.intrinsic.index.mint_pool`

pymergetic.rxf.intrinsic.index.mint_pool — draw ids from a CPU register's placeholder
series, without touching world.mint. THE PLACEHOLDER MINT
(docs/specs/architecture/object/addressing/id-index.md — *The placeholder mint*): a CPU
that will mint many objects draws them from a POOL — a register object (temp, weight
80: light, short-lived, built for this) that names a series of placeholder ids. The
draw is the register's own cursor walking (two word reads and one word write): no root
lock, no world walk — the world.mint frontier moves only when the series is FILLED
(pool_fill mints the series through the M1 wrap-safe mint, one root edit under the
root's gate). The register's lawful shape (id-index.md): plain words on a temp-section
object — identity.me (its own id), hold.inst.head (the series head: the id of the first
placeholder), hold.inst .count (the series length), ring.inst.next (the cursor: the
next id the pool hands out — the holder's member-word pointing at the next member). The
placeholders carry placeholder.owner (caps 8 bit 3) naming the register back — the
ownership is bilateral, like the team law. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`,
{doc}`../architecture/object/addressing/id-index`.

### `pymergetic_rxf_intrinsic_index_mint_pool`

```c
int pymergetic_rxf_intrinsic_index_mint_pool(uint8_t *band, size_t band_len, uint64_t register_id, uint64_t n, uint64_t *out_ids)
```

Draw n ids from the register's placeholder series: the answers are out_ids[0..n-1],
rising from the register's cursor; the cursor walks (ring.inst.next moves past the
drawn ids). The door never touches world.mint — the series was filled ahead
(pool_fill); the draw is the register's own edit. The caller holds the register's gate
lock (the cursor is a register edit — header.md's lock protocol). Returns 0 on success;
-1 when the register does not resolve, does not carry the register's words, its cursor
sits outside the series, or the series holds fewer than n undrawn ids (the caller fills
first).

**Refusals.** Returns 0 on success; -1 when the register does not resolve, does not
carry the register's words, its cursor sits outside the series, or the series holds
fewer than n undrawn ids (the caller fills first).

**C++** — `pymergetic::rxf::intrinsic::index::mint_pool`:

```cpp
static inline int mint_pool(uint8_t *band, size_t band_len, uint64_t register_id, uint64_t n, uint64_t *out_ids)
```

**Python** — `from pymergetic.rxf.intrinsic.index import mint_pool`.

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

**Refusals.** Returns 0 on success; -1 when the root is malformed or carries no
world.mint word.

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

### `pymergetic_rxf_intrinsic_index_mint_last`

```c
int pymergetic_rxf_intrinsic_index_mint_last(const uint8_t *band, size_t band_len, uint64_t *out_id)
```

The circle's cursor: the id the mint answered LAST (the newest minted object's
identity.me), or 0 when the mint has answered none yet since the words were threaded.
The mint-and-lay doors (index.fill, band.save's table mint) read this word to thread a
fresh object into the id circle (identity.md — *The circle*): the new object's prev is
the cursor's id, and the words close through the root. Returns 0 on success; -1 when
the root carries no identity.prev word (a pre-chain root — the caller threads nothing
and documents the shape).

**Refusals.** Returns 0 on success; -1 when the root carries no identity.prev word (a
pre-chain root — the caller threads nothing and documents the shape).

**C++** — `pymergetic::rxf::intrinsic::index::next`:

```cpp
static inline int next(const uint8_t *band, size_t band_len, uint64_t &out_id)
```

**C++** — `pymergetic::rxf::intrinsic::index::mint`:

```cpp
static inline int mint(uint8_t *band, size_t band_len, uint64_t &out_id)
```

**C++** — `pymergetic::rxf::intrinsic::index::mint_last`:

```cpp
static inline int mint_last(const uint8_t *band, size_t band_len, uint64_t &out_id)
```

**Python** — `from pymergetic.rxf.intrinsic.index import mint, next`.

## `pymergetic.rxf.intrinsic.index.take`

pymergetic.rxf.intrinsic.index.take — the consume path: a real object takes a
placeholder's id (the relocation). THE MOVE LAW
(docs/specs/architecture/object/header.md — The lock protocol): when a real object
takes a placeholder's id, the move writes the real object's bytes at the destination
WITH the placeholder's id (no placeholder.owner word — it is real now), then flips the
index pair to the new offset; the placeholder's old bytes become trash (alloc.free's
mark-then-compact law — the bytes are the allocation's business). Locks in ascending id
order: placeholder + destination. The caller hands the real object's made bytes
(core.make wrote them); this door performs the swap: the bytes land at the destination
offset (the caller's placement — alloc.make's answer, or the frontier), the id the pair
names stays the placeholder's, the pair flips. The placeholder's owner word rides the
trash mark: the door zeroes the old bytes' gate anchor (a walk past freed bytes steps
over trash, never reads a half-object). Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/module-layout`, {doc}`../architecture/object/header`.

### `pymergetic_rxf_intrinsic_index_take`

```c
int pymergetic_rxf_intrinsic_index_take(uint8_t *band, size_t band_len, uint64_t placeholder_id, size_t dst_off, const uint8_t *obj, size_t obj_len)
```

Consume the placeholder: the real object (obj, obj_len bytes — already made, carrying
NO placeholder.owner word) takes the placeholder's id and lands at dst_off. The move
law: the bytes land first, the pair flips last; the placeholder's old bytes become
trash (the gate anchor zeroes — the walk steps over them). The caller holds the locks
in ascending id order (placeholder + destination). Returns 0 on success; -1 when the id
does not resolve, the object at it is not a placeholder, or the destination lies
outside the band.

**Refusals.** Returns 0 on success; -1 when the id does not resolve, the object at it
is not a placeholder, or the destination lies outside the band.

**C++** — `pymergetic::rxf::intrinsic::index::take`:

```cpp
static inline int take(uint8_t *band, size_t band_len, uint64_t placeholder_id, size_t dst_off, const uint8_t *obj, size_t obj_len)
```

**Python** — `from pymergetic.rxf.intrinsic.index import take`.

## `pymergetic.rxf.intrinsic.index.take_seat`

pymergetic.rxf.intrinsic.index.take_seat — the seat's trampoline for the take door
(ROUND DS). The header is the ABI: one function forwarding the take door's own C ABI —
the trampoline the seed's Binary carries when the door's real body stays outside the
subset (the seat's service, take_seat.c's own law).

### `pymergetic_rxf_intrinsic_index_take_seat`

```c
int pymergetic_rxf_intrinsic_index_take_seat(uint8_t *band, size_t band_len, uint64_t placeholder_id, size_t dst_off, const uint8_t *obj, size_t obj_len)
```

The seat trampoline: flip the drawn placeholder's pair to the laid object (band,
band_len, placeholder_id, dst_off, obj, obj_len) — the one baked bridge word hands the
words to the take door, the door owns the flip (the pair names the object).

**C++** — `pymergetic::rxf::intrinsic::index::take_seat`:

```cpp
static inline int take_seat(uint8_t *band, size_t band_len, uint64_t placeholder_id, size_t dst_off, const uint8_t *obj, size_t obj_len)
```

**Python** — the binding of this package carries no name of this leaf.

