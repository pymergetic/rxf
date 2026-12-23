# The `compress` cluster

pymergetic.rxf.intrinsic.compress — the C face of the LZ4 sealed bytes. The cluster
(docs/specs/architecture/intrinsics.md — Compression): pack, unpack. Intrinsic sources
rarely travel alone; they ship as an image. An image may carry sealed bytes: payload of
an object compressed as a whole, the law of the compression named inside the seal. The
floor offers LZ4 (the leaf names the job, the module the law — compress.pack,
compress.unpack). Both are streaming (the floor law): a cursor in, a cursor out, a
block at a time. The seal lives in the object's payload — no caps bit, no format rule:
compression is a payload shape (intrinsics.md — Compression). Round 1 carries the raw
LZ4 BLOCK format (reference: the LZ4 block format — a sequence of token byte, literals,
match offset, match length); the frame layer and the streaming windows are later
rounds. Naming (docs/specs/architecture/module-layout.md): the file is the path — every
name below carries the prefix of this folder.

## The constants of `pymergetic.rxf.intrinsic.compress`

| constant | value | says |
|---|---|---|
| `PYMERGETIC_RXF_INTRINSIC_COMPRESS_SEAL` | `0x30346C7Aull` | "lz40" little endian |

## `pymergetic.rxf.intrinsic.compress.deflate`

pymergetic.rxf.intrinsic.compress.deflate — a byte range to raw DEFLATE bytes (RFC
1951, the fixed-Huffman encoder). The job (docs/specs/architecture/intrinsics.md —
Compression): DEFLATE is the second compression law beside LZ4 — the standard for
Source and Header payloads (higher compression, the seal names the law). The ENCODER
writes the honest simple subset: stored blocks and fixed-Huffman blocks — a greedy LZ77
match search over the 32 KiB window (a hash chain, the head and the links), the longest
match wins, literals fill the gaps, no dynamic trees (the compression ratio is modest
but real; the DECODER reads the whole standard — the asymmetry is the law: write
simple, read standard). The stream is RAW DEFLATE (RFC 1951): no zlib wrapper, no gzip
header — the seal of the payload (intrinsics.md — Compression) names the law outside,
the stream stands on its own. Naming (docs/specs/architecture/module-layout.md): the
file is the path — every name below carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_compress_deflate`

```c
int pymergetic_rxf_intrinsic_compress_deflate(void *ctx, const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_cap, size_t *out_len)
```

Deflate the byte range into raw DEFLATE bytes. ctx is the CALLER'S working room —
deflate_room() names its size; allocate that many bytes (align 8), stack or heap, and
hand the pointer. The door touches only the ctx room and the dst range: two doors with
two contexts in one process race nothing (round N1 — the floor goes reentrant). dst's
room names the cap; the answer names the written length. The encoder falls back to
stored blocks when the window finds nothing (the incompressible case rides plain, 5
bytes overhead a block), so the worst case is src_len + 5 per 65535 bytes plus the tail
— the caller gives the cap src_len + src_len/65535*5 + 16. Returns 0 on success; -1 on
a malformed call or short room.

**Refusals.** Returns 0 on success; -1 on a malformed call or short room.

### `pymergetic_rxf_intrinsic_compress_deflate_room`

```c
size_t pymergetic_rxf_intrinsic_compress_deflate_room(void)
```

the byte count the deflate door's ctx must hold

**C++** — `pymergetic::rxf::intrinsic::compress::deflate`:

```cpp
static inline int deflate(void *ctx, const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_cap, size_t &out_len)
```

**Python** — no binding this round: the cluster's doors work through the C, C++ and
firmware seats (a missing fill is a stub the prove names, not a dark port).

## `pymergetic.rxf.intrinsic.compress.inflate`

pymergetic.rxf.intrinsic.compress.inflate — raw DEFLATE bytes to a byte range (RFC
1951, the full decoder). The job (docs/specs/architecture/intrinsics.md — Compression):
the DEFLATE law's read side. The decoder reads the WHOLE standard — stored blocks,
fixed Huffman blocks, dynamic Huffman blocks (the code-length alphabet included) —
because the point of a standard is that the floor reads what any writer writes: the
floor's own deflate door (the simple subset), and the streams real zlib emits too. The
asymmetry is the law: write simple, read standard. The stream is RAW DEFLATE (RFC
1951): no zlib wrapper — the payload seal (intrinsics.md — Compression) names the law
outside, this door reads from the first block header. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_compress_inflate`

```c
int pymergetic_rxf_intrinsic_compress_inflate(const uint8_t *src, size_t src_len, uint8_t *out, size_t *io_out_len)
```

Inflate the raw DEFLATE bytes to the original range. The caller's room (io_out_len in)
names the cap, the answer names the written length — the same streaming shape unpack
carries (a seal that names its original length hands the cap; an unknown stream retries
with more). Returns 0 on success; -1 when the stream is malformed (a bad code, a
distance before the start, a lying stored length) or the room is short.

**Refusals.** Returns 0 on success; -1 when the stream is malformed (a bad code, a
distance before the start, a lying stored length) or the room is short.

**C++** — `pymergetic::rxf::intrinsic::compress::inflate`:

```cpp
static inline int inflate(const uint8_t *src, size_t src_len, uint8_t *out, size_t &io_out_len)
```

**Python** — no binding this round: the cluster's doors work through the C, C++ and
firmware seats (a missing fill is a stub the prove names, not a dark port).

## `pymergetic.rxf.intrinsic.compress.pack`

pymergetic.rxf.intrinsic.compress.pack — a byte range to sealed LZ4 bytes (the
streaming compressor). The job (docs/specs/architecture/intrinsics.md — Compression):
pack exists so the floor can write a compressed image again. Round 1's compressor is
the honest simple LZ77 over a window: a 4-byte-hash match search (the classic LZ4
greedy parser), the longest match wins, literals fill the gaps. The seal (4 bytes)
names the law. Naming (docs/specs/architecture/module-layout.md): the file is the path
— every name below carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_compress_pack`

```c
int pymergetic_rxf_intrinsic_compress_pack(const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_cap, size_t *out_len)
```

Pack the byte range into sealed LZ4 bytes. dst's room names the cap; the answer names
the written length. Incompressible input may exceed the room (the literals ride
uncompressed): the caller gives the cap src_len + src_len/255 + 16 for the worst case.
Returns 0 on success; -1 when the room is short.

**Refusals.** Returns 0 on success; -1 when the room is short.

**C++** — `pymergetic::rxf::intrinsic::compress::pack`:

```cpp
static inline int pack(const uint8_t *src, size_t src_len, uint8_t *dst, size_t dst_cap, size_t &out_len)
```

**Python** — no binding this round: the cluster's doors work through the C, C++ and
firmware seats (a missing fill is a stub the prove names, not a dark port).

## `pymergetic.rxf.intrinsic.compress.unpack`

pymergetic.rxf.intrinsic.compress.unpack — sealed bytes to a byte range (the streaming
decompressor). The job (docs/specs/architecture/intrinsics.md — Compression): unpack is
enough for the seat to read a compressed image; pack exists so the floor can write one
again. This leaf carries the LZ4 BLOCK decode: the seal (4 bytes: the law's name) then
the block sequence — token, literals, offset, match length. The decompression is the
honest streaming shape: a cursor in, a cursor out, a sequence at a time. Naming
(docs/specs/architecture/module-layout.md): the file is the path — every name below
carries the prefix of this folder.

The law: {doc}`../architecture/intrinsics`, {doc}`../architecture/module-layout`.

### `pymergetic_rxf_intrinsic_compress_unpack`

```c
int pymergetic_rxf_intrinsic_compress_unpack(const uint8_t *src, size_t src_len, uint8_t *out, size_t *io_out_len)
```

Unpack the sealed bytes: the seal (the law's name) then the LZ4 block. out answers the
original bytes; the caller's room (out_len in) names the cap, the answer names the
written length. Returns 0 on success; -1 when the seal is wrong, the block is
malformed, or the room is short.

**Refusals.** Returns 0 on success; -1 when the seal is wrong, the block is malformed,
or the room is short.

**C++** — `pymergetic::rxf::intrinsic::compress::unpack`:

```cpp
static inline int unpack(const uint8_t *src, size_t src_len, uint8_t *out, size_t &io_out_len)
```

**Python** — no binding this round: the cluster's doors work through the C, C++ and
firmware seats (a missing fill is a stub the prove names, not a dark port).

