# The `edition` cluster

pymergetic.rxf.intrinsic.edition — the C face of the version & editions machinery. The
cluster (docs/specs/architecture/intrinsics.md — Version & editions): make, move,
release. Editions are the upgrade path: a new Impl is written beside the old, `current`
moves when the new one is live, and nothing above has to change. The ring law
(docs/specs/architecture/object/caps/version.md — Ring: newest is one step back from
head): editions form a closed ring, ordered oldest → newest along `next`; `head` is the
oldest; insert a new Impl immediately before head (classic circular-list append) — the
newest is always head → prev. `version.face.current` is independent of that geometry:
it may lag until the new edition is ready; readers that follow current still see the
old live Impl. The word law: Faces carry only version.face.*, Impls carry only
version.impl.* — never the other way around. An Impl always carries prev/next to sit in
the ring and bind naming which Face this edition belongs to. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

## `pymergetic_rxf_intrinsic_edition_made_t`

the edition answers: where the new Impl landed and its id

| member | says |
|---|---|
| `impl_off` | where band.write laid the Impl |
| `impl_id` | the id minted for it |

## `pymergetic.rxf.intrinsic.edition.make`

pymergetic.rxf.intrinsic.edition.make — write a new Impl into the `state` section:
bind, ring insert. The job (docs/specs/architecture/intrinsics.md — Version &
editions): the upgrade path's first step. A new Impl lands BESIDE the old (the band's
growing end), binds its Face (version.impl.bind), and enters the edition ring
immediately before head — the newest is head → prev (version.md — Ring). current stays
where it was until current_move names the new edition live. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_edition_make`

```c
int pymergetic_rxf_intrinsic_edition_make(uint8_t *band, size_t band_len, size_t *io_frontier, uint64_t face_id, const uint64_t *extra_words, unsigned nextra, const uint8_t *payload, size_t payload_bytes, const uint8_t *pairs, size_t pairs_bytes, pymergetic_rxf_intrinsic_edition_made_t *out)
```

Write a new Impl of a Face: mint the id, write the object (identity, both inherit
counters — every Impl always carries them, version.md —, version.impl.prev/next/bind
for the ring insert, and the caller's extra words), lay it on fresh space, insert it
into the Face's edition ring (immediately before head), bump version.face.count.
current does NOT move (that is current_move's job). The Face is looked up by id through
the alloc pairs; its ring words are rewritten under the caller's lock (the id order —
the lock protocol of header.md). extra_words: pairs of (caps_k, bit, value) appended
after the edition's own words — the caller's code.source.text, code. binary.count and
the pair lists ride as extra words + raw bytes (a later round shapes the full code
Impl). payload (round 12 — the live bind): the Impl's payload bytes. A COMPOSED
function's later edition IS a step stream (flow.md: the body is the Impl's payload);
this door lays it the same way compose.make lays the first edition's. NULL means no
payload (an intrinsic edition's code words come as extra words). pairs/pairs_bytes
(round T1 — the tier: the later round that shapes the full code Impl): the RAW PAIR
LIST laid after the last word, in bit-map.md's bit order — the binary pairs (arch id,
binary id) behind the include ids, then the alias pairs (slot, Impl id). The COUNT
words ride extra_words (code.binary.count, code.alias.count) as today; the pairs
themselves ride here, so an edition can name its binaries the hour it is laid (the
promotion's native edition: the binary pair points at a Binary the same call laid or is
about to lay — the id, never the bytes, is what the pair names). NULL/0 lays no pair
list (every caller before the tier). Returns 0 on success; -1 when the Face does not
resolve, its ring is malformed, or the band lacks room.

**Refusals.** Returns 0 on success; -1 when the Face does not resolve, its ring is
malformed, or the band lacks room.

**C++** — `pymergetic::rxf::intrinsic::edition::make`:

```cpp
static inline int make(uint8_t *band, size_t band_len, size_t &frontier, uint64_t face_id, const uint64_t *extra_words, unsigned nextra, const uint8_t *payload, size_t payload_bytes, const uint8_t *pairs, size_t pairs_bytes, made_t &out)
```

**Python** — `from pymergetic.rxf.intrinsic.edition import make`.

## `pymergetic.rxf.intrinsic.edition.move`

pymergetic.rxf.intrinsic.edition.move — move version.face.current under the ring lock;
readers follow. The job (docs/specs/architecture/intrinsics.md — Version & editions):
the upgrade path's second step. edition.make wrote the new Impl and hung it in the
ring; current still names the old live edition. move points current at the new Impl —
the readers that follow current see the new edition from the next call on; pinned
instances ignore the move (they keep type.impl). The ring order does not change:
current is independent of the geometry (version.md — Ring). Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_edition_move`

```c
int pymergetic_rxf_intrinsic_edition_move(uint8_t *band, size_t band_len, uint64_t face_id, uint64_t impl_id)
```

Move version.face.current of the Face (by id) to the Impl (by id). The caller holds the
Face's lock (a current move is a Face edit). The Impl must carry version.impl.bind
naming this Face — the law that the move cannot point at an edition of another Face.
Returns 0 on success; -1 when either id does not resolve, the Face carries no current
word, or the Impl binds another Face.

**Refusals.** Returns 0 on success; -1 when either id does not resolve, the Face
carries no current word, or the Impl binds another Face.

**C++** — `pymergetic::rxf::intrinsic::edition::move`:

```cpp
static inline int move(uint8_t *band, size_t band_len, uint64_t face_id, uint64_t impl_id)
```

**Python** — `from pymergetic.rxf.intrinsic.edition import move`.

## `pymergetic.rxf.intrinsic.edition.release`

pymergetic.rxf.intrinsic.edition.release — unhook an Impl no reader uses: reverse 0 and
not current. The job (docs/specs/architecture/intrinsics.md — Version & editions): the
upgrade path's last step. release walks the reverse count: an old edition is unhooked
when inherit.reverse.count is 0 and current has moved past it. The ring closes over the
hole; the Face's count drops; the object itself stays (its release is the allocation's
business — alloc.free). Naming (docs/specs/architecture/module-layout.md): the file is
the path — every name below carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_edition_release`

```c
int pymergetic_rxf_intrinsic_edition_release(uint8_t *band, size_t band_len, uint64_t impl_id)
```

Unhook the Impl (by id) from its Face's edition ring. The laws: inherit.reverse.count
must be 0 (someone points at this edition), and the Face's current must name another
Impl (the live edition never unhooks). The neighbours close the ring, the Face's count
drops. Returns 0 on success; -1 when the Impl does not resolve, the reverse count is
not 0, the Impl is current, or the ring is malformed.

**Round IN — the derived release transaction.** A releasing Impl that carries
`inherit.bases.count` is a derived edition going away: every base's
`inherit.reverse.count` DECREMENTS first. The transaction is all-or-nothing:
collect the base list from the pairs span (the inherit pairs ride first), verify
every base resolves and carries the reverse word, decrement all, THEN unhook the
ring — a base that fails mid-walk re-increments what the pass already wrote and
refuses (the band never keeps a half release). A corrupt count (the base's
reverse would drop below 0 — the count does not name this derived edition) hits
the same undo and the same refusal.

**Refusals.** Returns 0 on success; -1 when the Impl does not resolve, the reverse
count is not 0, the Impl is current, the ring is malformed, a base does not
resolve, a base carries no reverse word, or a base's reverse would go below 0.

**C++** — `pymergetic::rxf::intrinsic::edition::release`:

```cpp
static inline int release(uint8_t *band, size_t band_len, uint64_t impl_id)
```

**Python** — `from pymergetic.rxf.intrinsic.edition import release`.

