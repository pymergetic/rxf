# The arena, byte by byte

```{admonition} Status: built
The format of the band. The code in `src/pymergetic/rxf/object/` speaks this
page, and the proofs run against it: `tests/test_rxf_object_model.py` (what
goes in through a setter comes out of a getter, over random objects and
bands), `tools/band_analyst.py` (the band read word by word and held to its
laws) and `tools/sample_bootstrap.py` (the empty arena and its fill). The
first format, the word grid, is history: {doc}`arena-words`.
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

## Byte 0

Byte 0 is the first byte of the caps. It stands for the caps bytes: each
of its 8 bits says whether one of the 8 bytes of the caps exists.

```
byte 0:   b7  b6  b5  b4  b3  b2  b1  b0
          |                           |
          |                           +-- byte 0 exists. Always 1.
          +-- byte 7 exists
```

Bit 0 stands for byte 0 itself. It is always 1, so byte 0 gives itself
the 1. This is a necessity of self-description: the first byte allows
itself. A 0 there would be the negative, byte 0 denying itself, and then
nothing would allow the other bytes: byte 0 is the one that allows them.

```
0000 0001   only byte 0 exists
0000 0011   bytes 0 and 1 exist
0000 0111   bytes 0, 1 and 2 exist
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
byte 3   alloc.weight, span, prev, next (4) | magic, context, lock (3) | alloc.reserve (1)
byte 4   version.current, back, prev, next (4) | acl.allow, deny (2) | 2 free
byte 5   payload length width (4) | 4 free
byte 6-7 free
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
         bit 2  alloc.prev          bit 6  lock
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
stepwise (see Payload). The words follow the prefix in the order of the
bits: byte 1 first, the lowest bit first, then byte 2, and so on.

The module `pymergetic` (id 1), relative to its start. It is 88 bytes.

```
+0    07 E1 3F           byte 0, byte 1, byte 2
+3    05                 type = 5 (module type), 1 byte
+4    0A                 identity.name_len = 10, 1 byte
+5    padding            3 bytes, the prefix is padded to 8
+8    ring.parent  = 0   the root
+16   ring.prev    = 1   itself, the ring of one
+24   ring.next    = 1
+32   identity.me  = 1
+40   identity.prev = 0  the root
+48   identity.next = 2  rxf
+56   hold.head    = 2   rxf
+64   hold.count   = 1
+72   "pymergetic"       10 bytes, at the end
+82   padding            6 bytes, to the multiple of 8
+88   end
```

The root (id 0). It is 128 bytes.

```
+0    0F 01 37 3F        byte 0, byte 1, byte 2, byte 3
+4    06                 type = 6 (root type), 1 byte
+5    05                 context length = 5 words
+6    padding            2 bytes, the prefix is padded to 8
+8    identity.me   = 0
+16   identity.prev = 260 the tail of the circle
+24   identity.next = 1  pymergetic
+32   hold.head     = 1  pymergetic
+40   hold.count    = 1
+48   alloc.weight  = max, pinned
+56   alloc.span    = 128
+64   alloc.prev    = 0  nothing before
+72   alloc.next    = 128  pymergetic
+80   magic         = "rxf0bj!"
+88   world.limit   = the capacity of the arena
+96   world.frontier = 3224  the fill marker
+104  world.mint    = 261
+112  world.wreck_head  = 0
+120  world.wreck_count = 0
+128  end
```

The type `module` (id 5). It is 80 bytes.

```
+0    0F E1 0F 20        byte 0, byte 1, byte 2, byte 3
+4    04                 type = 4 (the type of the types), 1 byte
+5    06                 identity.name_len = 6
+6    02                 context length = 2 words
+7    padding            1 byte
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

The first seven bootstrap objects in the band. All 38 are in "Bootstrap
objects".

```
id  object        at    size
0   root          0     128
1   pymergetic    128    88
2   rxf           216    80
3   types         296    80
4   type          376    72
5   module        448    80
6   root (type)   528    80
```

### Every bit

What each bit adds to the object when it is set. A bit that is not set adds
nothing.

| byte | bit | field | adds | where |
|---|---|---|---|---|
| 0 | 0 | byte 0 | 1 byte, always | prefix |
| 0 | 1 to 7 | caps byte 1 to 7 | 1 byte each | prefix |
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
| 3 | 0 to 3 | alloc.weight, span, prev, next | 8 bytes each | words |
| 3 | 4 | magic | 8 bytes | words |
| 3 | 5 | context | 1 byte, the number of context words, and that many words | prefix, words |
| 3 | 6 | lock | 8 bytes | words |
| 3 | 7 | alloc.reserve | 8 bytes, the wanted reserve in percent, on borders | words |
| 4 | 0 to 3 | version.current, back, prev, next | 8 bytes each | words |
| 4 | 4 to 5 | acl.allow, acl.deny | 8 bytes each | words |
| 5 | 0 to 3 | payload length width, 1, 2, 4 or 8 bytes (at most one bit) | 1, 2, 4 or 8 bytes | prefix |

A word bit is a set bit whose place in the table is "words".

### The size of an object

1. The prefix is byte 0, the caps bytes the mask names, the type width
   and the lengths (name, context, payload). The number of caps bytes
   after byte 0 is the number of set bits in byte 0, minus one.
2. If words follow, the prefix is padded to a multiple of 8.
3. The words are 8 bytes for every set word bit.
4. The context words follow the words.
5. The payload bytes and the name bytes stand last, in this order.
6. The whole is padded to a multiple of 8.

The place of a word is the padded prefix plus 8 times the number of set
word bits below it. The popcount stays, for the words.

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
32  `- intrinsic            base: type
```

This is the minimal start. The ids 33 to 255 stay free for later types.
What is not needed to make types, the image and its borders, is created
behind them: the mint is set to 256 first, so these ids do not take the
room of the small types.

```
256 image                   instance of module, a child of rxf
257 |- original             instance of border
258 |- changed              instance of border
259 |- state                instance of border
260 `- temp                 instance of border
```

Everything that inherits nothing else inherits `type`. Only `type` itself
has no base. The root has no name, the others carry their names inline.
The type of the root is id 6, the type of a module is id 5. The
inheritance is root type (6), module type (5), type (4).

Their places in the band:

```
id  object      at    size      id  object      at    size
0   root        0     128       14  i8          1168   80
1   pymergetic  128    88       15  i16         1248   80
2   rxf         216    80       16  i32         1328   80
3   types       296    80       17  i64         1408   80
4   type        376    72       18  float       1488   80
5   module      448    80       19  f32         1568   80
6   root        528    80       20  f64         1648   80
7   border      608    80       21  bool        1728   80
8   uint        688    80       22  bytes       1808   80
9   u8          768    80       23  string      1888   80
10  u16         848    80       24  list        1968   80
11  u32         928    80       25  map         2048   80
12  u64         1008   80       26  class       2128   80
13  int         1088   80       27  function    2208   80

28  none        2288   80
29  ref         2368   80
30  struct      2448   80
31  method      2528   80
32  intrinsic   2608   88

256 image       2696   80
257 original    2776  112
258 changed     2888  112
259 state       3000  112
260 temp        3112  112                      end 3224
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
  prefix and its bytes follow each other directly, and it is padded once,
  at the end. A `u8` value is 8 bytes.

Because the prefix is padded anyway, a type of 1, 2 or 4 bytes costs
nothing extra in an object with words. Only the width 8 needs another
word.

The 38 bootstrap objects take 3028 bytes without padding and 3224 with
it.

## Kinds

There is only one object. A kind is a pattern of cap bits plus a type
value. The reader is the same for all of them.

| kind | header bytes | example | size |
|---|---|---|---|
| list element, value | `07 F1 07` | `u64`, the type gives the length, with an id and a ring | 64 |
| list element, string | `27 F1 07 01` | `"rxf"`, own length of 1 byte, with an id and a ring | 64 |
| node with children | `07 E1 3F` | module, list, class (name `items`) | 80 |
| type | `0F E1 0F 20` | `module` with one base | 80 |
| border | `0F E1 0F AD` | `original`, with 2 context words for equipment and build | 112 |
| root | `0F 01 37 3F` | | 128 |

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

The code is position independent, because positions are relative and an
image is opened at any address.

## Proof

The numbers on this page (the sizes, the positions, the end of the band at
3224 bytes) are not claimed, they are read from the band that the fill makes:
`tools/band_analyst.py` prints them, and `tests/test_rxf_object_model.py`
holds the model to itself:

- what `encode` puts in, `decode` gives back, for random objects of every
  shape the caps can say, and a cut object is never read
- what a setter writes a getter reads, on every word of a random band
- the laws of the band hold on the fill and on random bands: the walk covers
  the band, every id is found where it lives, the circle and the rings close,
  nothing is an orphan, a refused object leaves no trace
- the analyst names what was broken behind the doors
- the C core runs clean under the address and undefined-behaviour sanitizers
  on random bytes and random bands

## Open questions

- Which machine types does the module `native` hold? The list comes from
  the native toolchain.
