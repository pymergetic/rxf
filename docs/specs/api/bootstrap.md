# The `bootstrap` cluster

pymergetic.rxf.intrinsic.bootstrap — the C face of the seat & band build. The cluster
(docs/specs/architecture/intrinsics.md — Bootstrap & band build): seat, setup, pack,
unpack. The bootstrap order on a machine with nothing
(docs/specs/architecture/code.md): loader bytes → unpack → setup → init → the band
lives This header is the package face: the **scan** the doors share — find the band
inside an image with loader bytes in front
(docs/specs/architecture/object/caps/groups.md — the world words are the band's own
metadata). A helper in a header, no unit of its own. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

## `pymergetic_rxf_intrinsic_bootstrap_scan`

```c
static inline int pymergetic_rxf_intrinsic_bootstrap_scan(const uint8_t *image, size_t image_len, size_t *out_band_off)
```

The scan: find the band inside an image with loader bytes in front. An image ships as
[seat binary][band] (docs/specs/architecture/intrinsics.md — the loader is a band
citizen); the band's first byte is the root's gate, and the root carries the magic
stamp (docs/specs/architecture/object/caps/magic.md). The scan walks the 8-aligned
candidates (an object starts on an 8-byte boundary,
docs/specs/architecture/object/index.md), validates each — the layout reads, the magic
word sits at its derived place — and answers the first that holds. Loader bytes that
look like a root by chance are refused by the magic check. Returns 0 on success; -1
when the image holds no band.

**Refusals.** Returns 0 on success; -1 when the image holds no band.

## `pymergetic_rxf_intrinsic_bootstrap_unpacked_t`

The opened image: what unpack answers — where the band starts inside the image, and the
world words of its root.

| member | says |
|---|---|
| `band_off` | the band's first byte, as an image offset |
| `opened` | the world words |

## `pymergetic.rxf.intrinsic.bootstrap.pack`

pymergetic.rxf.intrinsic.bootstrap.pack — lay a run of objects onto a band image from
the outside: the external build's writer primitive. The job
(docs/specs/architecture/intrinsics.md — Bootstrap & band build): an image is a band
plus loader bytes in front — [seat binary for the target arch][band]. pack lays the
seat binary in front of the band and the world words already name the loader space
(groups.md: world.offset is where the band's first byte sits in physical memory — the
loader's bytes are below it, the band never moves into them). Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_bootstrap_pack`

```c
int pymergetic_rxf_intrinsic_bootstrap_pack(uint8_t *image, size_t image_len, size_t seat_len, const uint8_t *band, size_t band_len, size_t *out_band_off)
```

Lay a band into an image with loader bytes in front: copy the band (band_len bytes,
already saved/frozen) to image + seat_len and answer where the band starts (seat_len —
the caller wrote the seat bytes there first). The image buffer must hold seat_len +
band_len. Returns 0 on success; -1 when the room is missing. out_band_off answers where
the band landed.

**Refusals.** Returns 0 on success; -1 when the room is missing. out_band_off answers
where the band landed.

### `pymergetic_rxf_intrinsic_bootstrap_pack_seated`

```c
int pymergetic_rxf_intrinsic_bootstrap_pack_seated(uint8_t *image, size_t image_len, const uint8_t *band, size_t band_len, const uint8_t *seat_text, size_t seat_text_len, uint64_t arch_id, size_t *out_band_off)
```

Pack an image the target's own seat opens (round 9 — intrinsics.md: "The image builds
its own loader" + "The right stub for the target"): parse the seat unit's source text
and cross-emit it for arch_id through the floor's own compiler — the same emit every
intrinsic takes — then lay the image as [seat of the target][band]: the emitted bytes
at the image start, padded to the word boundary (the band behind them starts 8-aligned,
the scan's law — object/index.md: an object starts on an 8-byte boundary), the band
behind them through pack (the writer's primitive, unchanged). The seat source rides the
band as a source object (intrinsics.md — The loader is a band citizen: "the band
carries its source and binaries as the source of truth"); pack never reads the
filesystem — the caller hands the text the band ships. A builder on x86_64 writes an
aarch64 image: arch_id names the TARGET, not the builder. Returns 0 on success; -1 when
the text does not parse, the arch is not one the emitter knows, or the room is missing.
out_band_off answers where the band landed (behind the padded seat — the offset the
seat's own scan must name).

**Refusals.** Returns 0 on success; -1 when the text does not parse, the arch is not
one the emitter knows, or the room is missing. out_band_off answers where the band
landed (behind the padded seat — the offset the seat's own scan must name).

**C++** — `pymergetic::rxf::intrinsic::bootstrap::pack`:

```cpp
static inline int pack(uint8_t *image, size_t image_len, size_t seat_len, const uint8_t *band, size_t band_len, size_t &out_band_off)
```

**C++** — `pymergetic::rxf::intrinsic::bootstrap::pack_seated`:

```cpp
static inline int pack_seated(uint8_t *image, size_t image_len, const uint8_t *band, size_t band_len, const uint8_t *seat_text, size_t seat_text_len, uint64_t arch_id, size_t &out_band_off)
```

**Python** — `from pymergetic.rxf.intrinsic.bootstrap import pack, pack_seated`.

## `pymergetic.rxf.intrinsic.bootstrap.seat`

pymergetic.rxf.intrinsic.bootstrap.seat — the loader stub: the few hundred bytes that
find the band, read the root, resolve the arch and jump to init. The job
(docs/specs/architecture/intrinsics.md — Bootstrap & band build): the seat stub is
**one more Face of the floor** — its source is a normal source object, its binaries are
normal binary objects per arch, and the compiler emits them with the same cross-emit it
uses for every intrinsic. pack lays the stub in front of the band: the image ships as
[seat binary for the target arch][band]. The stub is special in ONE way only: it runs
before the band is opened, so the running system addresses it as loader bytes (in front
of world.offset), never as a band object. The band carries its source and binaries as
the source of truth (intrinsics.md — the loader is a band citizen). The host seat: this
leaf declares the Face; the emitted bytes are the cross-compile's business (a later
round). The law of what it does (find the magic, read the root, walk a few names, jump
— plain snippet-C) is the source's text. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_bootstrap_seat_scan`

```c
int pymergetic_rxf_intrinsic_bootstrap_seat_scan(const uint8_t *image, size_t image_len, size_t *out_band_off)
```

The seat's door: where the band starts inside the image — the stub's own law (find the
magic), the answer the loader hands to init. The entry helper (the offset the loader
jumps to) is a static inline below — the snippet law, one door per unit (code.md).

### `pymergetic_rxf_intrinsic_bootstrap_seat_entry`

```c
static inline int pymergetic_rxf_intrinsic_bootstrap_seat_entry(size_t *out_entry)
```

the stub's entry offset: the first instruction the hardware runs (the loader bytes in
front of world.offset). A snippet — the host face and the emitted bytes answer the same
constant.

**C++** — `pymergetic::rxf::intrinsic::bootstrap::seat_entry`:

```cpp
static inline int seat_entry(size_t &out_entry)
```

**Python** — the binding of this package carries no name of this leaf.

## `pymergetic.rxf.intrinsic.bootstrap.setup`

pymergetic.rxf.intrinsic.bootstrap.setup — from a fresh band's shipped objects: lay
every Impl, make the band usable — the self-build step. The job
(docs/specs/architecture/intrinsics.md — Bootstrap & band build): the second door
beside init. A fresh band ships its objects; setup makes it usable: COMPILE the floor's
sources (every Impl carrying code.source.text names its Source object; the compiler
lays the Binary per arch and the pair lands in the Impl's list — the self-host law),
write the world words the band cannot know while it is being built (world.offset —
where the loader put it), rebuild the index pairs from a walk and freeze. The subset
law: the compiler reads one function of uint64_t parameters. A unit outside the subset
refuses — the count names how many compiled, the band still becomes usable. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_bootstrap_setup`

```c
int pymergetic_rxf_intrinsic_bootstrap_setup(uint8_t *band, size_t band_len, size_t frontier, uint64_t world_offset)
```

Make a fresh band usable: write the world words (offset — the physical address the
loader hands; size — the frontier), then rebuild the index pairs from a walk and freeze
(the save law). The caller holds the root's gate lock (world words are root edits).
Returns 0 on success; -1 when the band is malformed or the pairs do not fit the root's
table.

**Refusals.** Returns 0 on success; -1 when the band is malformed or the pairs do not
fit the root's table.

### `pymergetic_rxf_intrinsic_bootstrap_setup_arch`

```c
int pymergetic_rxf_intrinsic_bootstrap_setup_arch(uint8_t *band, size_t band_len, size_t frontier, uint64_t world_offset, uint64_t arch_id, uint64_t *compiled)
```

The self-build half: compile the floor's sources for an arch. Every Impl carrying
code.source.text names its Source object; the unit text runs through the compiler, the
Binary lands on fresh space, the (arch id, binary id) pair re-writes the Impl's
code.binary.count list. compiled (when not NULL) answers how many units compiled — a
unit outside the subset refuses (the placeholder binary stays). The world words, the
index pairs and the freeze follow (the setup law). Returns 0 on success; -1 when the
band is malformed.

**Refusals.** Returns 0 on success; -1 when the band is malformed.

**C++** — `pymergetic::rxf::intrinsic::bootstrap::setup`:

```cpp
static inline int setup(uint8_t *band, size_t band_len, size_t frontier, uint64_t world_offset)
```

**C++** — `pymergetic::rxf::intrinsic::bootstrap::setup_arch`:

```cpp
static inline int setup_arch(uint8_t *band, size_t band_len, size_t frontier, uint64_t world_offset, uint64_t arch_id, uint64_t &compiled)
```

**Python** — `from pymergetic.rxf.intrinsic.bootstrap import setup, setup_arch`.

## `pymergetic.rxf.intrinsic.bootstrap.unpack`

pymergetic.rxf.intrinsic.bootstrap.unpack — open a packed image: find world.offset,
check magic, answer the band. The job (docs/specs/architecture/intrinsics.md —
Bootstrap & band build): the seat's first read of an image inside loader bytes. An
image is a band plus loader bytes in front ([seat][band]); unpack scans for the band,
checks the stamp and answers where the band lives and what its world words say. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_bootstrap_unpack`

```c
int pymergetic_rxf_intrinsic_bootstrap_unpack(const uint8_t *image, size_t image_len, pymergetic_rxf_intrinsic_bootstrap_unpacked_t *out)
```

Open a packed image: scan for the band (the shared scan of the package face), check the
stamp, answer the band offset inside the image and the world words of its root. Returns
0 on success; -1 when the image holds no band or the root is malformed.

**Refusals.** Returns 0 on success; -1 when the image holds no band or the root is
malformed.

**C++** — `pymergetic::rxf::intrinsic::bootstrap::unpack`:

```cpp
static inline int unpack(const uint8_t *image, size_t image_len, unpacked_t &out)
```

**Python** — `from pymergetic.rxf.intrinsic.bootstrap import unpack`.

