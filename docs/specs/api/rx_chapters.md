# The .rx chapters

```{admonition} Band-born documentation
These chapters are `.rx` files (docs/api_src/*.rx) — the
two-way law: they lower through `flow.lower` onto a band
and print back through `flow.print` to the canonical form.
The test `tests/test_rxf_apidoc.py` proves the round trip
on every chapter: lower → print → lower lays the same
objects. The constructs stay to what lower supports today:
docstrings, `##` notes, imports, consts, structs, defs.
```

The narrative chapters (round D2) grew past this page: their
sources live in `src/pymergetic/rxf/docs/api/` and their pages
render from the LOWERED OBJECTS — see the narratives.

## `api_band.rx` — The band: one byte range, every object in it

```rx
"""The band: one byte range, every object in it."""

from pymergetic.rxf.types.uint import u16, u32

u32 MAGIC = 0x62306678
"""The stamp of a band, little endian."""

## A band is self-describing: a reader that knows the object format
## walks it from the start and tells what every stretch of bytes is.
## The root object stands at offset 0 and carries the world words.

struct Root:
    """The first object of a band."""
    u32 border_weight
    u32 world_offset
    u32 world_mint
    u32 world_size

def u32 magic_word() recursion none:
    """The stamp the open door compares."""
    return MAGIC
```

## `api_doors.rx` — The object doors: read and write the words of one object

```rx
"""The object doors: read and write the words of one object."""

from pymergetic.rxf.types.uint import u16, u32

u32 CAPS_IDENTITY_ME = 1
"""The bit that switches the identity.me word on."""

## The core doors speak in caps bits: a word is named by the byte
## it rides and the bit in it, and the place follows from the caps
## alone — never cached, derived every time.

struct Header:
    """The gate, the extension, the caps of an object."""
    u32 gate
    u32 ncaps
    u32 nexts

def u32 read_word(u32 off, u32 caps_k, u32 bit) recursion none:
    """The word the caps bit switches on."""
    return off + caps_k + bit
```

## `api_flow.rx` — The flow: compose, run, and the round trip of the language

```rx
"""The flow: compose, run, and the round trip of the language."""

from pymergetic.rxf.types.uint import u16, u32

u16 SLOT_WORD_ADD = 0
"""The operator slot of word.add."""

## A composed function has no binary and no stack: its body is
## call steps in the payload of its Impl, and the runner walks
## them one step at a time. The lower door lays the steps from
## .rx text; the print door writes them back, canonical.

struct Step:
    """One record of the stream: call, branch, jump or return."""
    u16 kind
    u16 target
    u16 argc

def u32 double(u32 v) recursion none:
    """The example of a composed function body."""
    return v + v
```

