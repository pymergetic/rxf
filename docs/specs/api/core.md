# The `core` cluster

The snippet primitives and the shared header walk of the core doors. The five
operations every intrinsic is built from (docs/specs/architecture/intrinsics.md — The
canonical accessors) are static helpers in this header, compiled into every unit that
touches bytes — the header law of Intrinsic and function. No libc, no builtins: a byte
is read and written through a uint8_t lvalue, everything else is arithmetic. This is
the C face of the package pymergetic.rxf.intrinsic.core
(docs/specs/architecture/module-layout.md — a module's C face is __init__.h). Besides
the snippet primitives it holds the **header walk** every core door shares: gate,
extension and caps of an object, the prefix places of the small fields, the words start
(docs/specs/architecture/object/index.md). It is a helper in a header — no Face, no
slot, compiled into every door that needs it; no door is compiled from it. Naming: the
file is the path. The C face of pymergetic.rxf.intrinsic.core.<name> is
pymergetic_rxf_intrinsic_core_<name>; the C++ face is
pymergetic::rxf::intrinsic::core::<name>. Same path in the image and on the host.

## `pymergetic_rxf_intrinsic_core_byte_get`

```c
static inline uint8_t pymergetic_rxf_intrinsic_core_byte_get(const uint8_t *p)
```

one byte, read or written — always through a uint8_t lvalue

## `pymergetic_rxf_intrinsic_core_byte_set`

```c
static inline void pymergetic_rxf_intrinsic_core_byte_set(uint8_t *p, uint8_t v)
```

write one byte — the mirror of byte_get (the place arithmetic of intrinsics.md's five
primitives: a byte through a uint8_t lvalue, nothing else)

## `pymergetic_rxf_intrinsic_core_word_read`

```c
static inline uint64_t pymergetic_rxf_intrinsic_core_word_read(const uint8_t *p, unsigned w)
```

a little-endian value of width w (1, 2, 4, 8)

## `pymergetic_rxf_intrinsic_core_word_write`

```c
static inline void pymergetic_rxf_intrinsic_core_word_write(uint8_t *p, unsigned w, uint64_t v)
```

write a little-endian value of width w (1, 2, 4, 8) — the mirror of word_read; the
bytes go out least-significant first the same way they came in (the border's word law,
both directions)

## `pymergetic_rxf_intrinsic_core_bit_count`

```c
static inline unsigned pymergetic_rxf_intrinsic_core_bit_count(uint8_t byte)
```

the number of set bits of a byte — the place of a word follows from the bits before it;
by plain arithmetic, no builtin

## `pymergetic_rxf_intrinsic_core_align_up`

```c
static inline size_t pymergetic_rxf_intrinsic_core_align_up(size_t n)
```

round a length up to a multiple of 8 — the words stay aligned

## `pymergetic_rxf_intrinsic_core_is_word_bit`

```c
static inline int pymergetic_rxf_intrinsic_core_is_word_bit(unsigned caps_k, uint8_t bit)
```

Is a caps bit a word bit? Every set bit of caps 2..8 switches a word on — except
`alloc.identity.name_len` (caps 2 bit 3), a prefix field with name bytes at the end
(docs/specs/architecture/object/caps/bit-map.md: "prefix, end", not "words"). Caps 8's
named bits (index.range.low/high, tier.code.word, placeholder.owner — round P2A) are
words like every other named bit; a set bit of caps 9 and up is refused by the named
mask before this question is asked, and a later floor that names them grows this.

## `pymergetic_rxf_intrinsic_core_header_len`

```c
static inline size_t pymergetic_rxf_intrinsic_core_header_len(const pymergetic_rxf_intrinsic_core_header_t *h)
```

How many header bytes the object has: the gate, the extension bytes, the caps bytes.
Small fields follow at this offset.

## `pymergetic_rxf_intrinsic_core_header_read`

```c
static inline int pymergetic_rxf_intrinsic_core_header_read(const uint8_t *obj, pymergetic_rxf_intrinsic_core_header_t *out)
```

Read the header of an object: the gate, the extension chain, the caps bytes, in number
order. Returns 0 on success. Fails (-1) when the anchor bit is clear, an extension byte
has bit 0 or 1 set, or the chain runs past the demonstrated reach (MAX_EXT).

**Refusals.** Returns 0 on success.

## `pymergetic_rxf_intrinsic_core_caps_get`

```c
static inline uint8_t pymergetic_rxf_intrinsic_core_caps_get(const pymergetic_rxf_intrinsic_core_header_t *h, unsigned k)
```

Which caps byte k (1..MAX_CAPS) the header holds, or 0 when it does not.

## `pymergetic_rxf_intrinsic_core_header_grammar`

```c
static inline int pymergetic_rxf_intrinsic_core_header_grammar(const pymergetic_rxf_intrinsic_core_header_t *h)
```

The grammar check: a set bit the grammar does not name is refused (bit-map.md — Known
grammar, unknown bits; a free bit must be 0). The named mask of each caps byte lives in
the bit map (types/object.h); a later floor grows it by naming new bytes. Returns 0
when every present caps byte holds only named bits, -1 otherwise.

**Refusals.** Returns 0 when every present caps byte holds only named bits, -1
otherwise.

## `pymergetic_rxf_intrinsic_core_pairs_len`

```c
static inline int pymergetic_rxf_intrinsic_core_pairs_len(const uint8_t *obj, const pymergetic_rxf_intrinsic_core_layout_t *lay, size_t *out_len)
```

The length of the pair lists the counts produce (bit-map.md): inherit N Face+Impl pairs
of 16, include N ids of 8, binary N arch+binary pairs of 16, alias N slot+Impl pairs of
16 — in bit order after the last word. The counts themselves ride as words; their
places come from the same word arithmetic. Returns 0 on success, -1 on a malformed
header.

**Refusals.** Returns 0 on success, -1 on a malformed header.

## `pymergetic_rxf_intrinsic_core_layout_read`

```c
static inline int pymergetic_rxf_intrinsic_core_layout_read(const uint8_t *obj, pymergetic_rxf_intrinsic_core_layout_t *out)
```

Walk the whole layout of an object: header, small fields, words, pairs, payload, name,
trash. Returns 0 on success; -1 on a malformed header, a refused length pair (both bits
set), or a size field that names a payload start before the walk end (the writer wrote
a length that no longer fits — refused; size.md).

**Refusals.** Returns 0 on success; -1 on a malformed header, a refused length pair
(both bits set), or a size field that names a payload start before the walk end (the
writer wrote a length that no longer fits — refused; size.md).

## `pymergetic_rxf_intrinsic_core_word_place`

```c
static inline int pymergetic_rxf_intrinsic_core_word_place(const pymergetic_rxf_intrinsic_core_layout_t *lay, unsigned caps_k, uint8_t bit, size_t *out_place)
```

The word place of a caps bit: gate + words_start + 8 bytes for every set word bit
before it, in bit order (object/index.md). Returns 0 on success; -1 when the bit is
clear or not a word bit of caps 2..7. The place is derived, never cached (size.md —
What size guarantees).

**Refusals.** Returns 0 on success; -1 when the bit is clear or not a word bit of caps
2..7.

## `pymergetic_rxf_intrinsic_core_header_t`

The header of an object as the walk sees it: the caps bytes at their number — caps[k-1]
is caps byte k, 0 when the header does not name it. ncaps counts how many are present;
the named bytes stand on the band in number order.

| member | says |
|---|---|
| `gate` | byte 0 as loaded |
| `ncaps` | how many caps bytes the object has, 0..25 |
| `nexts` | how many extension bytes the chain has, 0..MAX_EXT |
| `caps` | caps 1..25, by number |

## `pymergetic_rxf_intrinsic_core_layout_t`

The layout of an object as the doors see it: the places a reader derives from the caps
bits alone. Field offsets are never promised (size.md — What size guarantees): every
reader derives them anew, every time. prefix = header + small fields (type ids, size,
payload and trash lengths, name_len) + the pad to 8, when words follow
(object/index.md) words = 8 bytes per set word bit, in bit order: caps byte 2 first,
lowest bit first (name_len is not a word) pairs = the count-produced lists after the
last word: inherit Face+Impl pairs, then include ids, then binary pairs, then alias
pairs — in bit order payload, name, trash follow, each from its length field

| member | says |
|---|---|
| `header` | gate, extension, caps |
| `type_face` | 1 when type.face is set: an 8-byte id |
| `type_impl` | 1 when type.impl is set: an 8-byte id |
| `size_short` | 1 when size.short is set: a 1-byte length |
| `size_long` | 1 when size.long is set: an 8-byte length |
| `payload_short` | 1 when payload.short is set |
| `payload_long` | 1 when payload.long is set |
| `trash_short` | 1 when trash.short is set |
| `trash_long` | 1 when trash.long is set |
| `name_len` | 1 when identity.name_len is set: a 1-byte length (caps 2 bit 3) |
| `header_len` | gate + extension + caps |
| `prefix_len` | header + small fields, unpadded |
| `size_off` | the size field, when set |
| `payload_len_off` | the payload length field, when set |
| `trash_len_off` | the trash length field, when set |
| `name_len_off` | the name length field, when set |
| `words_start` | prefix padded to 8 — the first word; == prefix_len when no words follow |
| `nwords` | how many set word bits (caps 2..7) |
| `words_len` | nwords * 8 |
| `pairs_len` | the count-produced lists after the last word |
| `payload_off` | gate-to-payload: the payload start |
| `payload_bytes` | the payload length |
| `name_off` | the name start |
| `name_bytes` | the name length |
| `trash_off` | the trash start |
| `trash_bytes` | the trash length |
| `total_len` | the whole object, padded to 8 |

## The constants of `pymergetic.rxf.intrinsic.core`

| constant | value | says |
|---|---|---|
| `PYMERGETIC_RXF_INTRINSIC_CORE_MAX_EXT` | `4` | the extension chain's demonstrated reach: four extension bytes |
| `PYMERGETIC_RXF_INTRINSIC_CORE_MAX_CAPS` | `25` | the highest caps byte the walk holds (the reach of `84 80 80 40`) |

## `pymergetic.rxf.intrinsic.core.bytes_get`

pymergetic.rxf.intrinsic.core.bytes_get — read a byte range of an object (payload,
name). The job (docs/specs/architecture/intrinsics.md — Object doors): a cursor over a
byte range of an object. The range is the payload or the name; the length comes from
the length fields (len_get), the place from the walk. This is the streaming read: bytes
in as a pointer plus a length, a cursor out — nothing on the floor slurps a whole input
(docs/specs/architecture/intrinsics.md — Streaming). Naming
(docs/specs/architecture/module-layout.md): the C face of
pymergetic.rxf.intrinsic.core.bytes_get is pymergetic_rxf_intrinsic_core_bytes_get; the
C++ face is pymergetic::rxf::intrinsic::core::bytes_get.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_core_bytes_get`

```c
int64_t pymergetic_rxf_intrinsic_core_bytes_get(const uint8_t *obj, pymergetic_rxf_intrinsic_core_bytes_which_t which, uint8_t *dst, size_t dst_len)
```

Copy at most dst_len bytes of the range into dst. Returns the number of bytes copied;
-1 on a malformed header. A range that is off has length 0: the answer is 0, not an
error.

**Refusals.** Returns the number of bytes copied; -1 on a malformed header.

### `pymergetic_rxf_intrinsic_core_bytes_which_t`

Which byte range (the end parts of the object)

| member | says |
|---|---|
| `pymergetic_rxf_intrinsic_core_bytes_payload` | the payload |
| `pymergetic_rxf_intrinsic_core_bytes_name` | the name (identity.name_len) |

**C++** — `pymergetic::rxf::intrinsic::core::bytes_get`:

```cpp
static inline int64_t bytes_get(const uint8_t *obj, bytes_which_t which, uint8_t *dst, size_t dst_len)
```

**Python** — `from pymergetic.rxf.intrinsic.core import bytes_get, bytes_name,
bytes_payload`.

## `pymergetic.rxf.intrinsic.core.bytes_set`

pymergetic.rxf.intrinsic.core.bytes_set — write a byte range: the companion of
bytes_get. The job (docs/specs/architecture/intrinsics.md — Object doors): copy a
cursor of bytes into a payload or a name. The same place and length arithmetic as
bytes_get; the caller holds the gate lock (docs/specs/architecture/object/header.md —
The lock protocol). The payload must already have the room — make wrote the length;
growth is an alloc (docs/specs/architecture/code.md — Growth is an alloc). Naming
(docs/specs/architecture/module-layout.md): the C face of
pymergetic.rxf.intrinsic.core.bytes_set is pymergetic_rxf_intrinsic_core_bytes_set; the
C++ face is pymergetic::rxf::intrinsic::core::bytes_set.

The law: {doc}`../architecture/code`, {doc}`../architecture/intrinsics`,
{doc}`../architecture/module-layout`, {doc}`../architecture/object/header`.

### `pymergetic_rxf_intrinsic_core_bytes_set`

```c
int64_t pymergetic_rxf_intrinsic_core_bytes_set(uint8_t *obj, pymergetic_rxf_intrinsic_core_bytes_set_which_t which, const uint8_t *src, size_t src_len)
```

Copy src (src_len bytes) into the range. The range must already have the room. Returns
the number of bytes written; -1 on a malformed header. The caller holds the gate lock.

**Refusals.** Returns the number of bytes written; -1 on a malformed header.

### `pymergetic_rxf_intrinsic_core_bytes_set_which_t`

Which byte range the write fills (the same ends as bytes_get)

| member | says |
|---|---|
| `pymergetic_rxf_intrinsic_core_bytes_set_payload` | the payload range |
| `pymergetic_rxf_intrinsic_core_bytes_set_name` | the name range |

**C++** — `pymergetic::rxf::intrinsic::core::bytes_set`:

```cpp
static inline int64_t bytes_set(uint8_t *obj, bytes_set_which_t which, const uint8_t *src, size_t src_len)
```

**Python** — `from pymergetic.rxf.intrinsic.core import bytes_set, bytes_set_name,
bytes_set_payload`.

## `pymergetic.rxf.intrinsic.core.call`

pymergetic.rxf.intrinsic.core.call — the bind: name or slot → Impl → binary → entry,
with pin and jump. The job (docs/specs/architecture/intrinsics.md — Object doors;
docs/specs/architecture/code.md — A call runs in four steps): 1. Bind: resolve live (a
name → Face → version.face.current → Impl) or pinned (the Impl id itself), pick the
binary for the running arch from code.binary.count. 2. Pin: code.use.count +1 on the
Binary, before the jump. 3. Jump to code.binary.entry with the stack pointer of the
run. 4. Unpin: code.use.count −1 on the way back. The host seats (C, C++, nanobind,
python) bind only — no machine jump happens here; the pin pair and the jump are the
firmware seat's half, on the run a CPU already holds. This door answers the bind: the
binary object and its entry. Naming (docs/specs/architecture/module-layout.md): the
file is the path — every name below carries the prefix of this folder.

The law: {doc}`../architecture/code`, {doc}`../architecture/intrinsics`,
{doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_core_call_live`

```c
int pymergetic_rxf_intrinsic_core_call_live(const uint8_t *band, size_t band_len, const uint8_t *path, size_t path_len, uint64_t arch_id, pymergetic_rxf_intrinsic_core_call_t *out)
```

Bind live: a dotted path names the Face, version.face.current names the Impl,
code.binary.count holds the arch+binary pairs, the pair of the wanted arch names the
Binary. Returns 0 on success; -1 when the path has no match, the Face carries no
current, the Impl holds no binary for the arch, or a step is malformed.

**Refusals.** Returns 0 on success; -1 when the path has no match, the Face carries no
current, the Impl holds no binary for the arch, or a step is malformed.

### `pymergetic_rxf_intrinsic_core_call_pin`

```c
int pymergetic_rxf_intrinsic_core_call_pin(uint8_t *band, size_t band_len, uint64_t binary_id, uint64_t *out_count)
```

Pin: code.use.count +1 on the Binary (use.md: not exclusive, atomic steps; the pin
comes before the jump, never between resolve and jump). The caller of the jump holds
the pin. Returns 0 on success; -1 on a malformed object.

**Refusals.** Returns 0 on success; -1 on a malformed object.

### `pymergetic_rxf_intrinsic_core_call_unpin`

```c
int pymergetic_rxf_intrinsic_core_call_unpin(uint8_t *band, size_t band_len, uint64_t binary_id, uint64_t *out_count)
```

Unpin: code.use.count −1 on the Binary — the way back.

### `pymergetic_rxf_intrinsic_core_call_t`

The bind answers: the Impl the call reaches, the binary for the arch, and its entry
word.

| member | says |
|---|---|
| `impl_id` | the Impl the call binds |
| `binary_id` | the Binary for the arch |
| `arch_id` | the arch of the binary |
| `entry` | code.binary.entry of the Binary |

**C++** — `pymergetic::rxf::intrinsic::core::call_live`:

```cpp
static inline int call_live(const uint8_t *band, size_t band_len, const uint8_t *path, size_t path_len, uint64_t arch_id, call_t &out)
```

**C++** — `pymergetic::rxf::intrinsic::core::call_pin`:

```cpp
static inline int call_pin(uint8_t *band, size_t band_len, uint64_t binary_id, uint64_t &out_count)
```

**C++** — `pymergetic::rxf::intrinsic::core::call_unpin`:

```cpp
static inline int call_unpin(uint8_t *band, size_t band_len, uint64_t binary_id, uint64_t &out_count)
```

**Python** — `from pymergetic.rxf.intrinsic.core import call_live, call_pin,
call_unpin`.

## `pymergetic.rxf.intrinsic.core.find`

pymergetic.rxf.intrinsic.core.find — the name walk: a path of names to the object that
carries it. The job (docs/specs/architecture/intrinsics.md — Object doors;
docs/specs/architecture/object/addressing/index.md — From a path to the bytes): a
dotted path names an object by where it hangs. The tree turns the path into an id (down
by tree.bag.head, sideways by tree.item.next, comparing names —
docs/specs/architecture/object/addressing/tree.md — Finding a child by name), the id
turns into an offset through the alloc pairs (id-index.md). Names carry no dot (a path
is names joined by dots) and are at most 255 bytes (identity.md). Naming
(docs/specs/architecture/module-layout.md): the C face of
pymergetic.rxf.intrinsic.core.find is pymergetic_rxf_intrinsic_core_find; the C++ face
is pymergetic::rxf::intrinsic::core::find.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`,
{doc}`../architecture/object/addressing/index`,
{doc}`../architecture/object/addressing/tree`.

### `pymergetic_rxf_intrinsic_core_find`

```c
int pymergetic_rxf_intrinsic_core_find(const uint8_t *band, size_t band_len, const uint8_t *path, size_t path_len, size_t *out_offset)
```

Resolve a dotted path against the band: start at the root, down by bag.head, sideways
by item.next, one level per name. Returns 0 on success; -1 when a name has no match, an
object on the way is malformed, or the band is too small for the words it names.
out_offset answers the band offset of the found object.

**Refusals.** Returns 0 on success; -1 when a name has no match, an object on the way
is malformed, or the band is too small for the words it names. out_offset answers the
band offset of the found object.

### `pymergetic_rxf_intrinsic_core_find_cache_init`

```c
void pymergetic_rxf_intrinsic_core_find_cache_init(pymergetic_rxf_intrinsic_core_find_cache_t *cache)
```

Zero the cache (a fresh reading pass).

### `pymergetic_rxf_intrinsic_core_find_cached`

```c
int pymergetic_rxf_intrinsic_core_find_cached(const uint8_t *band, size_t band_len, const uint8_t *path, size_t path_len, pymergetic_rxf_intrinsic_core_find_cache_t *cache, size_t *out_offset)
```

The cache-aware find: the same law, the same answers, the same refusals as
pymergetic_rxf_intrinsic_core_find — consulted through the cache first (a hit answers
the remembered offset), the walk fills a slot on a miss. A path past 192 bytes bypasses
the cache (the walk answers, nothing is remembered — the honest cut, never a wrong
answer).

### `pymergetic_rxf_intrinsic_core_find_entry_t`

| member | says |
|---|---|
| `path_len` | the remembered path's length (0: unused) |
| `offset` | the object's band offset it resolved to |
| `path` | the path bytes (the tree's own bound: LOWER_MAX_PATH's shape, 255 max — 192 covers every path this floor spells) |

### `pymergetic_rxf_intrinsic_core_find_cache_t`

The cache's room: N entries, caller-held (zero them — find_cache_init does it — then
hand the same struct to every find_cached call of one reading pass).

| member | says |
|---|---|
| `entries` | the remembered paths, oldest first |
| `cursor` | the round-robin hand (the oldest parts first) |

### The constants of `pymergetic.rxf.intrinsic.core.find`

| constant | value | says |
|---|---|---|
| `PYMERGETIC_RXF_INTRINSIC_CORE_FIND_CACHE` | `16u` | ROUND P1 — THE PATH CACHE (the reader path's own remember-room, in the DOOR'S RAM — the caller's stack, never the band): a reader that resolves the same paths again and again (the docs chapters, the viewer's graph, a lowering that binds imports by name) walks the whole tree per path today. The cache remembers the last N resolved paths -> the objects' band offsets, a plain array in the CALLER'S frame (the same law the flow runner's caches keep: STACK, never static — the seats run their tests in parallel threads). PREMISE the cache stands on: the tree words and the objects' places are stable while the reader holds no writer lock — a path that resolved once answers the same offset until a writer moves objects (band.write, the saves); a caller that writes between finds empties the cache (find_cache_clear) or drops it — the door never trusts a stale entry across a write. Consulted BEFORE the walk; a hit answers without a single tree step. |

**C++** — `pymergetic::rxf::intrinsic::core::find`:

```cpp
static inline int find(const uint8_t *band, size_t band_len, const uint8_t *path, size_t path_len, size_t &out_offset)
```

**C++** — `pymergetic::rxf::intrinsic::core::find_cache_init`:

```cpp
static inline void find_cache_init(find_cache_t &cache)
```

**C++** — `pymergetic::rxf::intrinsic::core::find_cached`:

```cpp
static inline int find_cached(const uint8_t *band, size_t band_len, const uint8_t *path, size_t path_len, find_cache_t &cache, size_t &out_offset)
```

**Python** — `from pymergetic.rxf.intrinsic.core import find, find_cached`.

## `pymergetic.rxf.intrinsic.core.init`

pymergetic.rxf.intrinsic.core.init — seat hand-off: resolve the arch, name the binary,
make the first call. The job (docs/specs/architecture/intrinsics.md — Object doors):
the last bootstrap step. A seat has unpacked the image, setup made the band usable;
init walks the names to the floor's own Impl (docs/specs/architecture/seed.md — a seat
walks names from root to pymergetic.rxf.intrinsic.init), binds it for the running arch
(the live Impl names the binary for that architecture) and pins it once — the first
binary stays alive for the life of the band
(docs/specs/architecture/object/caps/use.md). The first call itself is the machine's
jump; the host seats answer the bind. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`,
{doc}`../architecture/object/caps/use`, {doc}`../architecture/seed`.

### `pymergetic_rxf_intrinsic_core_init`

```c
int pymergetic_rxf_intrinsic_core_init(uint8_t *band, size_t band_len, uint64_t arch_id, pymergetic_rxf_intrinsic_core_call_t *out_bind, uint64_t *out_pin)
```

The hand-off: resolve the arch (the arch object the band carries for this machine),
bind pymergetic.rxf.intrinsic.init live for it (the Face's current names the Impl, the
Impl's binary pair names the Binary), pin it once. The arch object carries its own id;
the seed's arch tree lives under pymergetic.rxf.arch (seed.md). out_bind answers the
bind (the impl, the binary, the entry); out_pin answers the use count after the pin (1
— the seat pins init once and never unpins). Returns 0 on success; -1 when the path
does not resolve or the arch holds no binary.

**Refusals.** Returns 0 on success; -1 when the path does not resolve or the arch holds
no binary.

**C++** — `pymergetic::rxf::intrinsic::core::init`:

```cpp
static inline int init(uint8_t *band, size_t band_len, uint64_t arch_id, call_t &out_bind, uint64_t &out_pin)
```

**Python** — `from pymergetic.rxf.intrinsic.core import init`.

## `pymergetic.rxf.intrinsic.core.len_get`

pymergetic.rxf.intrinsic.core.len_get — read a length (small field): the 1- or 8-byte
counts. The job (docs/specs/architecture/intrinsics.md — Object doors): the length
fields of an object — size, payload, trash, name — each 1 byte (short) or 8 bytes
(long), switched by their caps bits (docs/specs/architecture/object/caps/bit-map.md).
The place of each field is the prefix walk. Naming
(docs/specs/architecture/module-layout.md): the C face of
pymergetic.rxf.intrinsic.core.len_get is pymergetic_rxf_intrinsic_core_len_get; the C++
face is pymergetic::rxf::intrinsic::core::len_get.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`,
{doc}`../architecture/object/caps/bit-map`.

### `pymergetic_rxf_intrinsic_core_len_get`

```c
int pymergetic_rxf_intrinsic_core_len_get(const uint8_t *obj, pymergetic_rxf_intrinsic_core_len_which_t which, uint64_t *out_value)
```

Read a length field of the object. Returns 0 on success; -1 when the field is off
(neither bit set), both bits are set, or the header is malformed.

**Refusals.** Returns 0 on success; -1 when the field is off (neither bit set), both
bits are set, or the header is malformed.

### `pymergetic_rxf_intrinsic_core_len_which_t`

Which length field (the caps bit families of caps 1 and 2)

| member | says |
|---|---|
| `pymergetic_rxf_intrinsic_core_len_size` | size.short / size.long: gate to payload |
| `pymergetic_rxf_intrinsic_core_len_payload` | body.payload.short / long |
| `pymergetic_rxf_intrinsic_core_len_trash` | body.trash.short / long |
| `pymergetic_rxf_intrinsic_core_len_name` | alloc.identity.name_len (1 byte) |

**C++** — `pymergetic::rxf::intrinsic::core::len_get`:

```cpp
static inline int len_get(const uint8_t *obj, len_which_t which, uint64_t &out_value)
```

**Python** — `from pymergetic.rxf.intrinsic.core import len_get, len_name, len_payload,
len_size, len_trash`.

## `pymergetic.rxf.intrinsic.core.make`

pymergetic.rxf.intrinsic.core.make — write an object: gate, caps, prefix, words,
section placement. The job (docs/specs/architecture/intrinsics.md — Object doors): the
writer side of measure. A spec says what the object carries; make writes the bytes: the
header (gate, extension, caps in number order), the small fields in prefix walk order,
the words in bit order, then payload, name, trash — everything at the place a reader
derives (docs/specs/architecture/object/index.md). Section placement is alloc.make's
job (Stage 6); make answers the bytes. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`,
{doc}`../architecture/object/index`.

### `pymergetic_rxf_intrinsic_core_make_measure`

```c
int pymergetic_rxf_intrinsic_core_make_measure(const pymergetic_rxf_intrinsic_core_make_t *spec, size_t *out_len)
```

Measure the bytes make will write: the whole object, padded to a multiple of 8. Returns
0 on success; -1 when the spec is invalid (both bits of a length pair, too many words).

**Refusals.** Returns 0 on success; -1 when the spec is invalid (both bits of a length
pair, too many words).

### `pymergetic_rxf_intrinsic_core_make_write`

```c
int pymergetic_rxf_intrinsic_core_make_write(const pymergetic_rxf_intrinsic_core_make_t *spec, uint8_t *dst, size_t dst_len)
```

Write the object into dst (room for make_measure bytes). Returns 0 on success; -1 when
the spec is invalid. The gate is written unlocked; the caller takes the lock when the
object is in a living band.

**Refusals.** Returns 0 on success; -1 when the spec is invalid.

### `pymergetic_rxf_intrinsic_core_make_len_t`

The length fields: exactly one of short/long, or off.

| member | says |
|---|---|
| `type_face` | the id, when face_is_set |
| `type_impl` | the id, when impl_is_set |
| `face_is_set` | type.face rides the prefix |
| `impl_is_set` | type.impl rides the prefix |
| `size_short` | size.short: 1 byte in the prefix |
| `size_long` | size.long: 8 bytes in the prefix |
| `payload_short` | payload.short: 1-byte count |
| `payload_long` | payload.long: 8-byte count |
| `trash_short` | trash.short: 1-byte count |
| `trash_long` | trash.long: 8-byte count |
| `name_len_is_set` | name_len: 1 byte in the prefix |
| `payload` | payload bytes, when a payload field is set |
| `payload_bytes` | how many payload bytes |
| `name` | name bytes, when name_len_is_set |
| `name_bytes` | how many name bytes |
| `trash_bytes` | trash is zero bytes make writes |

### `pymergetic_rxf_intrinsic_core_make_word_t`

The words: caps byte k (1..7), bit mask, value.

| member | says |
|---|---|
| `caps_k` | the caps byte's number, 1..7 |
| `bit` | the bit mask inside that byte |
| `value` | the word's value |

### `pymergetic_rxf_intrinsic_core_make_t`

The object spec.

| member | says |
|---|---|
| `len` | the length fields |
| `words` | the caps words, bit order |
| `nwords` | how many words the spec carries |
| `pairs` | the raw pair-list bytes, laid after the last word |
| `pairs_bytes` | how many pair-list bytes |

### The constants of `pymergetic.rxf.intrinsic.core.make`

| constant | value | says |
|---|---|---|
| `PYMERGETIC_RXF_INTRINSIC_CORE_MAKE_MAX_WORDS` | `32` | What one word of the object says: the caps bit that switches it on (caps byte k, bit mask) and its value. Up to MAKE_MAX_WORDS entries, in bit order. |

**C++** — `pymergetic::rxf::intrinsic::core::make_measure`:

```cpp
static inline int make_measure(const make_t &spec, size_t &out_len)
```

**C++** — `pymergetic::rxf::intrinsic::core::make_write`:

```cpp
static inline int make_write(const make_t &spec, uint8_t *dst, size_t dst_len)
```

**Python** — `from pymergetic.rxf.intrinsic.core import make`.

## `pymergetic.rxf.intrinsic.core.measure`

pymergetic.rxf.intrinsic.core.measure — the size arithmetic: how many bytes an object
with these caps needs. The job (docs/specs/architecture/intrinsics.md — Object doors):
one answer, the whole object: gate, caps, small fields, words, pairs, payload, name,
trash — rounded up to a multiple of 8 (docs/specs/architecture/object/index.md). The
place of every part follows from the caps bits alone; nothing is cached. The ABI of
this leaf is canonical types only (docs/specs/architecture/intrinsics.md — Canonical
types): bytes in as a pointer, a u64 out. This header is the ABI; the unit measure.c
includes it and nothing else of the floor. Naming
(docs/specs/architecture/module-layout.md): the C face of
pymergetic.rxf.intrinsic.core.measure is pymergetic_rxf_intrinsic_core_measure; the C++
face is pymergetic::rxf::intrinsic::core::measure.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`,
{doc}`../architecture/object/index`.

### `pymergetic_rxf_intrinsic_core_measure`

```c
int pymergetic_rxf_intrinsic_core_measure(const uint8_t *obj, uint64_t *out_size)
```

Measure the whole object at obj: the byte count from the gate to the end, padded to a
multiple of 8. Returns 0 on success; -1 on a malformed header (the reader refuses what
it does not know).

**Refusals.** Returns 0 on success; -1 on a malformed header (the reader refuses what
it does not know).

**C++** — `pymergetic::rxf::intrinsic::core::measure`:

```cpp
static inline int measure(const uint8_t *obj, uint64_t &out_size)
```

**Python** — `from pymergetic.rxf.intrinsic.core import measure`.

## `pymergetic.rxf.intrinsic.core.word_get`

pymergetic.rxf.intrinsic.core.word_get — read one word of an object at a known place.
The job (docs/specs/architecture/intrinsics.md — Object doors): one word of an object,
at the place the bit map gives it. The place is derived from the caps bits alone — walk
the bytes, count the set bits before it — never cached, computed every time
(docs/specs/architecture/object/caps/size.md — What size guarantees — and what it does
not). A word is named by its caps bit: the byte it rides (caps 2..7) and the bit in it.
The door walks the layout and answers the word at that place, little endian. The ABI of
this leaf is canonical types only: bytes in as a pointer, a caps bit named as two u8
(byte k, bit b), a u64 out. Naming (docs/specs/architecture/module-layout.md): the C
face of pymergetic.rxf.intrinsic.core.word_get is
pymergetic_rxf_intrinsic_core_word_get; the C++ face is
pymergetic::rxf::intrinsic::core::word_get.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`,
{doc}`../architecture/object/caps/size`.

### `pymergetic_rxf_intrinsic_core_word_get`

```c
int pymergetic_rxf_intrinsic_core_word_get(const uint8_t *obj, uint8_t caps_k, uint8_t bit, uint64_t *out_value)
```

Read the word that the caps bit (caps byte k, bit b) switches on. Returns 0 on success;
-1 when the header is malformed or the bit is clear (no word there).

**Refusals.** Returns 0 on success; -1 when the header is malformed or the bit is clear
(no word there).

**C++** — `pymergetic::rxf::intrinsic::core::word_get`:

```cpp
static inline int word_get(const uint8_t *obj, uint8_t caps_k, uint8_t bit, uint64_t &out_value)
```

**Python** — `from pymergetic.rxf.intrinsic.core import word_get`.

## `pymergetic.rxf.intrinsic.core.word_set`

pymergetic.rxf.intrinsic.core.word_set — write one word of an object at a known place.
The job (docs/specs/architecture/intrinsics.md — Object doors): the write side of
word_get, the same place arithmetic, the same law. The place is derived from the caps
bits alone (never cached); the writer that changes the object holds the gate lock
(docs/specs/architecture/object/header.md — The lock protocol). Naming
(docs/specs/architecture/module-layout.md): the C face of
pymergetic.rxf.intrinsic.core.word_set is pymergetic_rxf_intrinsic_core_word_set; the
C++ face is pymergetic::rxf::intrinsic::core::word_set.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`,
{doc}`../architecture/object/header`.

### `pymergetic_rxf_intrinsic_core_word_set`

```c
int pymergetic_rxf_intrinsic_core_word_set(uint8_t *obj, uint8_t caps_k, uint8_t bit, uint64_t value)
```

Write the word that the caps bit (caps byte k, bit b) switches on. Returns 0 on
success; -1 when the header is malformed or the bit is clear. The caller holds the gate
lock.

**Refusals.** Returns 0 on success; -1 when the header is malformed or the bit is
clear.

**C++** — `pymergetic::rxf::intrinsic::core::word_set`:

```cpp
static inline int word_set(uint8_t *obj, uint8_t caps_k, uint8_t bit, uint64_t value)
```

**Python** — `from pymergetic.rxf.intrinsic.core import word_set`.

