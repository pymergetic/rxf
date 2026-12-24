# The `alloc` cluster

pymergetic.rxf.intrinsic.alloc — the C face of the allocation & sections machinery. The
cluster (docs/specs/architecture/intrinsics.md — Allocation & sections): make, free,
compact, of. Objects come and go; the band stays whole. Growth is an alloc, not a
format rule (code.md): a run that outgrows its place is made anew. The section law
(docs/specs/architecture/object/caps/size.md — Growth is an alloc): sections of low
weight stand toward the end of the band; temp works like an elastic band — objects are
placed where there is room, the section stretches toward the frontier; holes between
objects, trash behind released ones, the ordinary churn of a living section. A
compacted band re-tightens it. Round 1 of the cluster carries the doors that work
without the section arithmetic: make (the hole search on a linear band — the first fit
at or after the frontier of a section), free (mark — the gate lock flips, the pair
stays until compaction), of (the weight arithmetic), compact (the pull-together of a
linear range). The section/border arithmetic lands when the seed band carries the
borders. Naming (docs/specs/architecture/module-layout.md): the file is the path —
every name below carries the prefix of this folder.

## The constants of `pymergetic.rxf.intrinsic.alloc`

| constant | value | says |
|---|---|---|
| `PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_ROOT` | `255u` | the root's section: the heaviest, the band's own metadata |
| `PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_BOOTSTRAP` | `240u` | the boot chain's minimal closure (round W1's boundary) |
| `PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_CORE` | `224u` | the floor's own doors and headers |
| `PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_STDLIB` | `208u` | the standard library objects (round S3: ships empty, the border reserves the room) |
| `PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_DRIVER` | `192u` | the driver objects (round S3: empty, reserved) |
| `PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_OS` | `184u` | the os objects (round S3: empty, reserved) |
| `PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_ORIGINAL` | `176u` | the user program's original objects |
| `PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_STATE` | `144u` | the long-lived state objects |
| `PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_TEMP` | `80u` | the temp section: elastic, stretches toward the frontier |
| `PYMERGETIC_RXF_INTRINSIC_ALLOC_WEIGHT_CLOSING` | `0u` | the closing border (round S4): the band's last object, reserve 0, the floor behind the lightest content |

## `pymergetic.rxf.intrinsic.alloc.compact`

pymergetic.rxf.intrinsic.alloc.compact — pull the band together up to a border; pinned
objects stay. The job (docs/specs/architecture/intrinsics.md — Allocation & sections):
re-tighten a section that stretched like an elastic band (size.md). The law of the move
(header.md — The lock protocol): new bytes first, rebind last, id order for the locks;
pinned objects (use.count > 0) stay where they are. Round 1: the linear compaction of a
range [from, to) — the objects move down to the range's start, the gaps close; the
index pairs rebind (save's law rebuilt through index.build + the root's table). The
answer names the new frontier of the range: everything behind it is free. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_alloc_compact`

```c
int pymergetic_rxf_intrinsic_alloc_compact(uint8_t *band, size_t band_len, size_t from, size_t to, size_t *out_frontier)
```

Compact the range [from, to): every object moves down (the new bytes first, the copy is
forward for downward moves), the index pairs of the moved objects rebind, the answer
names the new frontier (the free room behind). Objects with use.count set (caps 7 bit
6) stay in place. Returns 0 on success; -1 when the range is malformed. out_frontier
answers where the compacted objects end.

**Refusals.** Returns 0 on success; -1 when the range is malformed. out_frontier
answers where the compacted objects end.

**C++** — `pymergetic::rxf::intrinsic::alloc::compact`:

```cpp
static inline int compact(uint8_t *band, size_t band_len, size_t from, size_t to, size_t &out_frontier)
```

**Python** — no binding this round: the cluster's doors work through the C, C++ and
firmware seats (a missing fill is a stub the prove names, not a dark port).

## `pymergetic.rxf.intrinsic.alloc.free`

pymergetic.rxf.intrinsic.alloc.free — release an object: mark, reusable once nothing
points at it. The job (docs/specs/architecture/intrinsics.md — Allocation & sections):
the free of a living band. Round 1 answers the mark: the object's offset (the caller
flips the gate lock and lets compaction reclaim the bytes — the trash behind a released
object is the ordinary churn, size.md). The reuse law: a hole serves the next
alloc.make that fits it. Naming (docs/specs/architecture/module-layout.md): the file is
the path — every name below carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_alloc_free`

```c
int pymergetic_rxf_intrinsic_alloc_free(uint8_t *band, size_t band_len, uint64_t id, size_t *out_off)
```

Release the object (by id): answer its offset (the caller marks it — the gate lock, the
trash — through the word doors). Returns 0 on success; -1 when the id does not resolve.

**Refusals.** Returns 0 on success; -1 when the id does not resolve.

**C++** — `pymergetic::rxf::intrinsic::alloc::free_`:

```cpp
static inline int free_(uint8_t *band, size_t band_len, uint64_t id, size_t &out_off)
```

**Python** — no binding this round: the cluster's doors work through the C, C++ and
firmware seats (a missing fill is a stub the prove names, not a dark port).

## `pymergetic.rxf.intrinsic.alloc.make`

pymergetic.rxf.intrinsic.alloc.make — place a new object in its section: the hole
search, the gate write. The job (docs/specs/architecture/intrinsics.md — Allocation &
sections): the living band's placement door — where does a made object land? Between
objects that already stand: the hole search walks the section's range for the first gap
that fits; the object lands there, the index rebinds. This is the door every growth
story ends in (code.md — Growth is an alloc). Round 1: the linear hole search over a
range [from, to) — the walk steps object by object (band.walk's law), the gap between
the end of one object and the next aligned place is the hole; the first fit wins. When
no hole fits, the frontier answer is the place (the caller extends the band). Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_alloc_make`

```c
int pymergetic_rxf_intrinsic_alloc_make(const uint8_t *band, size_t band_len, size_t from, size_t to, size_t obj_len, size_t *out_off)
```

Find the place for an object of obj_len bytes (a multiple of 8) in the range [from,
to): the first hole that fits, or the range's end when none does (the caller extends).
Returns 0 on success; -1 when the range is malformed. out_off answers the place.

**Refusals.** Returns 0 on success; -1 when the range is malformed. out_off answers the
place.

**C++** — `pymergetic::rxf::intrinsic::alloc::make`:

```cpp
static inline int make(const uint8_t *band, size_t band_len, size_t from, size_t to, size_t obj_len, size_t &out_off)
```

**Python** — no binding this round: the cluster's doors work through the C, C++ and
firmware seats (a missing fill is a stub the prove names, not a dark port).

## `pymergetic.rxf.intrinsic.alloc.of`

pymergetic.rxf.intrinsic.alloc.of — the weight arithmetic: which section an object of
this weight lands in. The job (docs/specs/architecture/intrinsics.md — Allocation &
sections; docs/specs/architecture/object/addressing/id-index. md — A border: weight and
reserve): the band is sorted by the weight of its borders, heaviest first; a border
OPENS its section (the section-opener law). The `of` job answers the section
arithmetic: an object lands in the section its weight names — the section of the NEXT
HEAVIER border, the border that opens it. The leaf names the job without the stem
(section.of). Round S4 — THE CLOSING BORDER: the band's last object is a border of
weight 0, reserve 0, standing behind the lightest section's content (the seed's temp
section). of(x) names the border that OPENS the section x lands in; the closing border
opens NO section — behind it is nothing — so the ladder reads it as the FLOOR: of(0) =
0 (the closing border names itself), and every weight at or below the lightest section
border (the seed's temp, 80) lands in temp's section, never behind the closing border.
A weight of 0 is the closing border's own answer; a plain object never carries weight
0. Naming (docs/specs/architecture/module-layout.md): the file is the path — every name
below carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_alloc_of`

```c
static inline uint64_t pymergetic_rxf_intrinsic_alloc_of(uint64_t weight)
```

The section rank of a weight: the band's borders stand heaviest first; every weight
between two border weights lands in the section of the NEXT HEAVIER border — the border
that OPENS the section (its weight is the smallest border weight at or above the
object's own). The answer names the section by its border's weight: 255 (root section),
240 (bootstrap, round W1 — the boot chain's border between root and core), 224 (core),
208 (stdlib), 192 (driver), 184 (os), 176 (original), 144 (state), 80 (temp) — the
round-S3 anchors sit between core and original, their sections empty today. A weight
heavier than root is root's; a weight at or below temp's border (the lightest section)
is temp's — the closing border (0, round S4) opens no section, it is the floor
everything lands above: of(0) = 0 names it, and no positive weight answers it.

**C++** — `pymergetic::rxf::intrinsic::alloc::of`:

```cpp
static inline uint64_t of(uint64_t weight)
```

**Python** — no binding this round: the cluster's doors work through the C, C++ and
firmware seats (a missing fill is a stub the prove names, not a dark port).

