"""flow.lower — the read door: .rx text to band objects (round 13).

language.md's lowering table, proven construct by construct on the
tour subset (docs/samples/echo_subset.rx — echo.rx stays untouched):
the docstring lowers to a doc object, ## notes to note objects, the
imports to import objects that REFER (type.face names the resolved
Face), the const to a named value object, the struct to a type Face
+ Impl with layout.width + layout.field.count and the field objects
carrying layout.offset/ref/marker, the def to a function Face +
Impl whose payload IS the step stream — and the stream RUNS through
round 12's live bind: swap() on a Packet-like value object swaps
the words, length_of() past the MTU refuses (the status word).

The refused constructs refuse with the word that names them
(templates, class, while, elif, enum — the MVP cut).
"""

from __future__ import annotations

import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))  # the test helpers

from pymergetic.rxf.intrinsic.band import write as band_write
from pymergetic.rxf.intrinsic.bootstrap import setup
from pymergetic.rxf.intrinsic.core import make, word_get
from pymergetic.rxf.intrinsic.flow import lower
from pymergetic.rxf.intrinsic.index import lookup

SUBSET = (HERE.parent / "docs" / "samples" / "echo_subset.rx").read_bytes()

# the caps bits (types/object.h)
C2_ME = 0x01
C2_INDEX_SIZE = 0x10
C2_INDEX_COUNT = 0x20
C3_BAG_HEAD = 0x01
C3_BAG_COUNT = 0x02
C3_ITEM_PREV = 0x04
C3_ITEM_NEXT = 0x08
C3_LINK_PARENT = 0x10
C4_FACE_HEAD = 0x01
C4_FACE_COUNT = 0x02
C4_FACE_CURRENT = 0x04
C4_IMPL_PREV = 0x08
C4_IMPL_NEXT = 0x10
C4_IMPL_BIND = 0x20
C5_LAYOUT_WIDTH = 0x04
C5_LAYOUT_FIELD_COUNT = 0x08
C5_LAYOUT_OFFSET = 0x10
C5_LAYOUT_REF_FACE = 0x20
C5_LAYOUT_REF_IMPL = 0x40
C5_LAYOUT_MARKER = 0x80
C6_BORDER_WEIGHT = 0x01
C6_WORLD_OFFSET = 0x04
C6_WORLD_MINT = 0x10
C6_WORLD_SIZE = 0x08
C6_MAGIC = 0x80
# caps 7 (the code group): binary/entry/use/edition — the op
# cluster wiring (round 15) and the alias pairs ride them
C7_BINARY_COUNT = 0x04
C7_BINARY_ARCH = 0x08
C7_BINARY_ENTRY = 0x10
C7_USE_COUNT = 0x40
C7_EDITION_BIND = 0x80
C7_ALIAS_COUNT = 0x20

MAGIC = 0x216A6230667872

# the refuse words (lower.h)
REFUSE_TEMPLATE = 1
REFUSE_CLASS = 2
REFUSE_WHILE = 3
REFUSE_ELIF = 4
REFUSE_ENUM = 5
REFUSE_STMT = 6
REFUSE_TYPE = 7
REFUSE_NAME = 8
REFUSE_SYNTAX = 9
REFUSE_OVERFLOW = 10
REFUSE_MODULE = 11
REFUSE_ROOM = 12

# the operator slots (lower.h)
SLOT_WORD_GT = 6
SLOT_FIELD_GET = 13
SLOT_FIELD_SET = 14
SLOT_VALUE_COPY = 15

STEP_CALL = 0
STEP_BRANCH = 1
STEP_JUMP = 2
STEP_RETURN = 3


def _layout_of(band: bytearray, off: int) -> dict[str, int]:
    """The object's derived places (the same walk the C header does):
    header, prefix, words, pairs, payload, name. Mirrors
    core/__init__.h's layout_read — the reader's law, spelled
    once for the tests."""
    from pymergetic.rxf.intrinsic.core import measure

    obj_len = measure(band, off)
    assert obj_len is not None and obj_len > 0
    gate = band[off]
    assert gate & 0x01, "an object starts here"
    # WHICH caps bytes are named (core/__init__.h's header_read,
    # spelled once): the gate's bits 2..6 name caps 1..5; the
    # extension chain's bits 2..6 name five more each — the k-th
    # ext byte (k from 0) names caps 5k+6..5k+10 (the first: 6..10
    # — bit 4 names caps 8, ROUND DS: the door shape words ride it),
    # bit 7 continues the chain (the demonstrated reach ends at 4).
    present = [False] * 26
    for bit in range(2, 7):
        if gate & (1 << bit):
            present[bit - 1] = True
    at = 1
    nexts = 0
    if gate & 0x80:
        nxt = True
        while nxt:
            assert nexts < 4, "the chain runs past the walk's reach"
            ext = band[off + at]
            assert (ext & 3) == 0, "ext bits 0/1 are always 0"
            nxt = bool(ext & 0x80)
            for bit in range(2, 7):
                if ext & (1 << bit):
                    k = 5 * nexts + bit + 4
                    assert k <= 25, "a caps byte past the reach"
                    present[k] = True
            nexts += 1
            at += 1
    # the named caps bytes stand after the gate and its chain, in
    # NUMBER ORDER
    caps: dict[int, int] = {}
    for k in range(1, 26):
        if present[k]:
            caps[k] = band[off + at]
            at += 1
    # the small fields
    prefix = at
    c1 = caps.get(1, 0)
    prefix += 8 if (c1 & 0x01) else 0  # type.face
    prefix += 8 if (c1 & 0x02) else 0  # type.impl
    prefix += 1 if (c1 & 0x04) else 0  # size.short
    prefix += 8 if (c1 & 0x08) else 0  # size.long
    prefix += 1 if (c1 & 0x10) else 0  # payload.short
    prefix += 8 if (c1 & 0x20) else 0  # payload.long
    prefix += 1 if (c1 & 0x40) else 0  # trash.short
    prefix += 8 if (c1 & 0x80) else 0  # trash.long
    c2 = caps.get(2, 0)
    prefix += 1 if (c2 & 0x08) else 0  # name_len
    # the words
    nwords = 0
    for k in range(2, 26):
        cb = caps.get(k, 0)
        for b in range(8):
            if cb & (1 << b):
                if k == 2 and (1 << b) == 0x08:
                    continue  # name_len: a prefix field
                nwords += 1
    words_start = (prefix + 7) & ~7 if nwords else prefix
    return {
        "payload_off_placeholder": 0,  # computed below
        "words_start": words_start,
        "nwords": nwords,
        "prefix_len": prefix,
        "total_len": obj_len,
    }


def _payload_off_of(band: bytearray, off: int) -> int:
    """The payload start: walk words + pairs (the layout's own law).
    The pairs after the last word: layout.field.count /
    inherit.bases.count / include.count / binary.count /
    alias.count produce their lists."""
    lay = _layout_of(band, off)
    at = lay["words_start"] + lay["nwords"] * 8
    # the pair lists (the counts live in the words — word_get answers
    # None when the caps byte is absent: no pairs of that kind)
    from pymergetic.rxf.intrinsic.core import word_get

    n = word_get(band, off, 3, 0x40)  # inherit.bases.count
    if n:
        at += 16 * n
    n = word_get(band, off, 5, 0x08)  # layout.field.count
    if n:
        at += 16 * n
    n = word_get(band, off, 7, 0x02)  # code.include.count
    if n:
        at += 8 * n
    n = word_get(band, off, 7, 0x04)  # code.binary.count
    if n:
        at += 16 * n
    n = word_get(band, off, 7, 0x20)  # code.alias.count
    if n:
        at += 16 * n
    return at


def _payload_of(band: bytearray, off: int) -> bytes:
    """The object's payload bytes (the length from len_get, the
    place from the walk)."""
    from pymergetic.rxf.intrinsic.core import len_get, len_payload

    start = _payload_off_of(band, off)
    plen = len_get(band, off, len_payload)
    assert plen is not None and plen > 0
    return bytes(band[off + start : off + start + plen])


def module_off_of(band: bytearray, module_id: int) -> int:
    """The module node's offset through the index pairs."""
    off = lookup(band, module_id)
    assert off is not None
    return off


def _word_of(band: bytearray, oid: int) -> int:
    """The value object's payload word through the derived places."""
    off = lookup(band, oid)
    assert off is not None, f"id {oid} resolves"
    payload = _payload_of(band, off)
    assert len(payload) >= 8
    return int.from_bytes(payload[:8], "little")


def _caps_byte_at(band: bytearray, off: int, k: int) -> int:
    """The offset of caps byte k inside the object."""
    gate = band[off]
    at = 1
    if gate & 0x80:
        at = 2
    for kk in range(1, 8):
        if gate & (1 << (kk + 1)):
            if kk == k:
                return at
            at += 1
    raise AssertionError(f"caps byte {k} not present")


def build_lower_band() -> tuple[bytearray, int, int, int]:
    """The band the lowering needs: a root with a wide index table
    and the seed's types.uint subtree — u16 (21) and u32 (22) with
    their current Impls — so `from pymergetic.rxf.types.uint import
    u16, u32` resolves through the tree (language.md: the import is
    the version requirement).

    Layout: root (id 0) → pymergetic (1) → rxf (2) → types (3) →
    uint (19) → u16/u32 Faces (21/22) with one Impl each (ids 5/6,
    head = current = self). The lowering hangs its module under
    the root (a fresh module node, id 7).
    """
    # ROUND CH — the circle words grow every laid object by two
    # words (16 bytes): the tour's ~160 objects ride ~2.5 KiB more,
    # the band grows with them (the growth-table room included).
    band = bytearray(65536)
    frontier = 0
    offsets: dict[int, int] = {}

    def lay(
        oid: int,
        words: list[tuple[int, int, int]],
        name: bytes | None,
        payload: bytes | None = None,
        pairs: bytes | None = None,
    ) -> None:
        nonlocal frontier
        spec: dict[str, object] = {"words": words}
        if name is not None:
            spec["name"] = name
        if payload is not None:
            spec["payload"] = payload
            spec["payload_long"] = True
        if pairs is not None:
            spec["pairs"] = pairs
        obj = make(spec)  # type: ignore[arg-type]
        off, frontier = band_write(band, frontier, obj)  # type: ignore[misc]
        offsets[oid] = off

    def ring_into(
        the_band: bytearray, the_offsets: dict[int, int], parent_id: int, child_id: int
    ) -> None:
        """Splice child into parent's item ring (the bag law:
        head/count on the parent, prev/next on the members)."""
        from pymergetic.rxf.intrinsic.core import word_get as wg
        from pymergetic.rxf.intrinsic.core import word_set as ws

        parent_off = the_offsets[parent_id]
        head = wg(the_band, parent_off, 3, C3_BAG_HEAD)
        count = wg(the_band, parent_off, 3, C3_BAG_COUNT)
        child_off = the_offsets[child_id]
        if count == 0:
            ws(the_band, parent_off, 3, C3_BAG_HEAD, child_id)
            ws(the_band, parent_off, 3, C3_BAG_COUNT, 1)
            ws(the_band, child_off, 3, C3_ITEM_PREV, child_id)
            ws(the_band, child_off, 3, C3_ITEM_NEXT, child_id)
        else:
            head_off = the_offsets[head]
            tail = wg(the_band, head_off, 3, C3_ITEM_PREV)
            tail_off = the_offsets[tail]
            ws(the_band, child_off, 3, C3_ITEM_PREV, tail)
            ws(the_band, child_off, 3, C3_ITEM_NEXT, head)
            ws(the_band, tail_off, 3, C3_ITEM_NEXT, child_id)
            ws(the_band, head_off, 3, C3_ITEM_PREV, child_id)
            ws(the_band, parent_off, 3, C3_BAG_COUNT, count + 1)

    # the root
    root = make(
        {
            "words": [
                (2, C2_ME, 0),
                (2, C2_INDEX_SIZE, 512),
                (2, C2_INDEX_COUNT, 0),
                (3, C3_BAG_HEAD, 1),
                (3, C3_BAG_COUNT, 1),
                (6, C6_BORDER_WEIGHT, 255),
                (6, C6_WORLD_OFFSET, 0),
                # S6: mint 100 — the op families mint above every
                # laid id (the named arch object's 40 included), so
                # the save's uniqueness law holds
                (6, C6_WORLD_MINT, 100),
                (6, C6_WORLD_SIZE, 0),
                (6, C6_MAGIC, MAGIC),
            ],
            "payload": b"\x00" * (512 * 16),
            "payload_long": True,
        }
    )
    _, frontier = band_write(band, frontier, root)

    # ROUND S6 — THE EMIT READS THE NAME: the band carries the
    # named arch object (id 40, the seed's x86_64 word) — the
    # setup resolves the id to this object's NAME
    lay(40, [(2, C2_ME, 40)], b"x86_64")

    # the module chain: pymergetic(1) rxf(2) types(3) uint(19)
    # each: me, item.prev/next self-closed, parent, bag.head/count
    def module_node(
        oid: int, name: bytes, parent: int, bag_head: int, bag_count: int
    ) -> None:
        lay(
            oid,
            [
                (2, C2_ME, oid),
                (3, C3_ITEM_PREV, oid),
                (3, C3_ITEM_NEXT, oid),
                (3, C3_LINK_PARENT, parent),
                (3, C3_BAG_HEAD, bag_head),
                (3, C3_BAG_COUNT, bag_count),
            ],
            name,
        )

    def face_node(oid: int, name: bytes, parent: int, impl: int) -> None:
        lay(
            oid,
            [
                (2, C2_ME, oid),
                (3, C3_ITEM_PREV, oid),
                (3, C3_ITEM_NEXT, oid),
                (3, C3_LINK_PARENT, parent),
                (4, C4_FACE_HEAD, impl),
                (4, C4_FACE_COUNT, 1),
                (4, C4_FACE_CURRENT, impl),
            ],
            name,
        )

    def impl_node(oid: int, parent: int, face: int, width: int = 0) -> None:
        words = [
            (2, C2_ME, oid),
            (3, C3_LINK_PARENT, parent),
            (3, 0x40, 0),  # inherit.bases.count
            (3, 0x80, 0),  # inherit.reverse.count
            (4, C4_IMPL_PREV, oid),
            (4, C4_IMPL_NEXT, oid),
            (4, C4_IMPL_BIND, face),
        ]
        if width:
            words.append((5, C5_LAYOUT_WIDTH, width))  # layout.width
        lay(oid, words, None)

    module_node(1, b"pymergetic", 0, 2, 1)
    module_node(2, b"rxf", 1, 3, 1)
    module_node(3, b"types", 2, 19, 1)
    module_node(19, b"uint", 3, 21, 3)

    # the scalar Faces: u16 (21) with Impl (5), u32 (22) with Impl (6),
    # u8 (23) with Impl (7) — the Impls carry layout.width (the genesis
    # law: a scalar's width lives once, on its type Impl); the tour's
    # Packet.direction reads u8
    face_node(21, b"u16", 19, 5)
    face_node(22, b"u32", 19, 6)
    face_node(23, b"u8", 19, 24)
    impl_node(5, 19, 21, width=2)
    impl_node(6, 19, 22, width=4)
    impl_node(24, 19, 23, width=1)

    # round 17 — the class catalog Face: pymergetic.rxf.types.class
    # (the seed's Face 34 — the class build pins its Impl's
    # type.face to it; the seed wiring lands this round and the
    # tour band carries the same shape the seed will)
    face_node(25, b"class", 3, 26)
    impl_node(26, 3, 25)
    ring_into(band, offsets, 3, 25)

    # round 17 — the templates tree (language.md — the template
    # doors): pymergetic.rxf.templates with the option and list
    # Faces — the import resolves (the import IS the version
    # requirement), and the INSTANTIATED types (option<packet>)
    # lay under the module at lowering (same arguments, same
    # object — lower.c's tmpl law). The tour band carries the
    # stub Faces the seed's templates tree will ship.
    module_node(27, b"templates", 2, 28, 2)
    ring_into(band, offsets, 2, 27)
    face_node(28, b"option", 27, 29)
    face_node(30, b"list", 27, 31)
    impl_node(29, 27, 28)
    impl_node(31, 27, 30)
    ring_into(band, offsets, 27, 28)
    ring_into(band, offsets, 27, 30)

    # the item ring of uint's two Faces: u16.prev = u32, u16.next = u32
    # (the bag walk goes sideways through item.next). The offsets
    # come from lay() — the index pairs are not built yet.
    u16_off = offsets[21]
    u32_off = offsets[22]

    def put_word(off: int, caps: int, bit: int, value: int) -> None:
        """word_set over the raw object (the same door the floor uses)."""
        from pymergetic.rxf.intrinsic.core import word_set

        assert word_set(band, off, caps, bit, value) is True

    u8_off = offsets[23]
    put_word(u16_off, 3, C3_ITEM_PREV, 23)
    put_word(u16_off, 3, C3_ITEM_NEXT, 22)
    put_word(u32_off, 3, C3_ITEM_PREV, 21)
    put_word(u32_off, 3, C3_ITEM_NEXT, 23)
    put_word(u8_off, 3, C3_ITEM_PREV, 22)
    put_word(u8_off, 3, C3_ITEM_NEXT, 21)

    # the lower module node (id 7): the text's constructs hang under it
    module_node(7, b"echo_subset", 0, 0, 0)

    # THE OP CLUSTER (round 15 — the operator doors' wiring): the
    # tree carries pymergetic.rxf.intrinsic.op.<door> as a Face +
    # Impl whose binary pair names a Binary holding the DOOR'S OWN
    # UNIT TEXT emitted to x86_64 (arch 40) by the floor compiler
    # — the same law the seed will carry when the genesis wires
    # the cluster. The lowering resolves these Faces for its
    # alias pairs; the runner calls these binaries.
    from pymergetic.rxf.intrinsic.compiler import arch_x86_64, emit, parse
    from pymergetic.rxf.intrinsic.index import mint
    from pymergetic.rxf.intrinsic.op import name_of as op_name_of

    # op (id 8) hangs under rxf (2): intrinsic (8) -> op (9) — the
    # item rings splice the chain in (find walks names through them)
    module_node(8, b"intrinsic", 2, 9, 1)
    ring_into(band, offsets, 2, 8)
    module_node(9, b"op", 8, 0, 0)

    # the door unit texts — the bodies of the op cluster's leaves
    OP_DOOR_TEXTS = {
        "word_add": b"uint64_t f(uint64_t a, uint64_t b) { return a + b; }",
        "word_sub": b"uint64_t f(uint64_t a, uint64_t b) { return a - b; }",
        "word_mul": b"uint64_t f(uint64_t a, uint64_t b) { return a * b; }",
        "word_div": b"uint64_t f(uint64_t a, uint64_t b) { return a / b; }",
        "word_mod": b"uint64_t f(uint64_t a, uint64_t b) { return a % b; }",
        "word_lt": b"uint64_t f(uint64_t a, uint64_t b) { return a < b; }",
        "word_gt": b"uint64_t f(uint64_t a, uint64_t b) { return a > b; }",
        "word_le": b"uint64_t f(uint64_t a, uint64_t b) { return a <= b; }",
        "word_ge": b"uint64_t f(uint64_t a, uint64_t b) { return a >= b; }",
        "word_eq": b"uint64_t f(uint64_t a, uint64_t b) { return a == b; }",
        "word_ne": b"uint64_t f(uint64_t a, uint64_t b) { return a != b; }",
        "word_not": b"uint64_t f(uint64_t a) { return !a; }",
        "word_neg": b"uint64_t f(uint64_t a) { return 0 - a; }",
        "field_get": (
            b"uint64_t f(uint64_t at, uint64_t width) {"
            b" uint64_t v = 0; uint64_t i = width;"
            b" while (i > 0) { i = i - 1; v = v * 256 + at[i]; }"
            b" return v; }"
        ),
        "field_set": (
            b"uint64_t f(uint64_t at, uint64_t width, uint64_t v) {"
            b" uint64_t i = 0;"
            b" while (i < width) { at[i] = v % 256; v = v / 256; i = i + 1; }"
            b" return v; }"
        ),
        "value_copy": b"uint64_t f(uint64_t v) { return v; }",
    }

    op_face_ids: dict[str, int] = {}
    for slot in range(16):
        door = op_name_of(slot)
        assert door is not None and door in OP_DOOR_TEXTS, f"slot {door} wires"
        text = OP_DOOR_TEXTS[door]
        assert parse(text) is not None, f"{door} parses"
        code = emit(text, arch_x86_64, lambda *args: 0)
        assert code is not None and len(code) > 0, f"{door} emits"

        face_id = mint(band)
        impl_id = mint(band)
        binary_id = mint(band)
        op_face_ids[door] = face_id

        # the Face under op (9); the item ring splices it in
        face_node(face_id, door.encode(), 9, impl_id)
        ring_into(band, offsets, 9, face_id)

        # the Impl: identity, the tree words, version.impl.*,
        # code.binary.count 1 + the (40, binary) pair after the
        # last word (bit-map.md — the pair list law)
        pairs = (40).to_bytes(8, "little") + binary_id.to_bytes(8, "little")
        lay(
            impl_id,
            [
                (2, C2_ME, impl_id),
                (3, C3_LINK_PARENT, face_id),
                (3, 0x40, 0),  # inherit.bases.count
                (3, 0x80, 0),  # inherit.reverse.count
                (4, C4_IMPL_PREV, impl_id),
                (4, C4_IMPL_NEXT, impl_id),
                (4, C4_IMPL_BIND, face_id),
                (7, C7_BINARY_COUNT, 1),
            ],
            None,
            pairs=pairs,
        )

        # the Binary: identity, code.binary.arch/entry, use.count 0,
        # code.edition.bind -> the Impl; the emitted bytes the payload
        lay(
            binary_id,
            [
                (2, C2_ME, binary_id),
                (7, C7_BINARY_ARCH, arch_x86_64),
                (7, C7_BINARY_ENTRY, 0),  # the entry sits at the payload start
                (7, C7_USE_COUNT, 0),
                (7, C7_EDITION_BIND, impl_id),
            ],
            None,
            payload=code,
        )

    assert setup(band, frontier, 0x40000000), "the save names the tree"
    return band, frontier, 7, 0


def test_lower_lays_the_subset() -> None:
    """The tour subset lowers: the object count, the kinds, the
    struct's layout words, the def's stream."""
    band, frontier, module_id, _ = build_lower_band()
    made = lower(band, frontier, module_id, SUBSET)
    assert made is not None, "the door answers"
    assert made["refuse"] == 0, f"the subset lowers — refuse word {made['refuse']}"
    assert made["nobjects"] > 0

    # the doc object: named `doc` under the module, the payload the text
    assert made["doc_id"] != 0
    doc_off = lookup(band, made["doc_id"])
    from pymergetic.rxf.intrinsic.core import bytes_get as core_bytes_get

    doc_text = core_bytes_get(band, doc_off, 0)  # payload bytes
    assert doc_text == b"Echo: bounce a packet back to where it came from."

    # the struct: Face (lowercase `packet` — the naming law) + Impl
    assert made["struct_face_id"] != 0 and made["struct_impl_id"] != 0
    face_off = lookup(band, made["struct_face_id"])
    impl_off = lookup(band, made["struct_impl_id"])
    # layout.width = 4+4+2 = 10; layout.field.count = 3
    assert word_get(band, face_off, 2, C2_ME) == made["struct_face_id"]
    assert word_get(band, impl_off, 5, C5_LAYOUT_WIDTH) == 10
    assert word_get(band, impl_off, 5, C5_LAYOUT_FIELD_COUNT) == 3
    # the field pairs after the last word: 3 pairs of (field id, offset)
    pairs_at = _payload_off_of(band, impl_off) - 3 * 16
    field_pairs = []
    for i in range(3):
        fid = int.from_bytes(
            band[impl_off + pairs_at + 16 * i : impl_off + pairs_at + 16 * i + 8],
            "little",
        )
        foff = int.from_bytes(
            band[impl_off + pairs_at + 16 * i + 8 : impl_off + pairs_at + 16 * i + 16],
            "little",
        )
        field_pairs.append((fid, foff))
    assert [p[1] for p in field_pairs] == [0, 4, 8], (
        "the field offsets: src 0, dst 4, length 8"
    )

    # the field objects: names, layout.offset, ref.face, marker
    from pymergetic.rxf.intrinsic.core import bytes_get, bytes_name

    f0 = field_pairs[0][0]
    f2 = field_pairs[2][0]
    f0_off = lookup(band, f0)
    assert bytes_get(band, f0_off, bytes_name) == b"src"
    assert word_get(band, f0_off, 5, C5_LAYOUT_OFFSET) == 0
    assert word_get(band, f0_off, 5, C5_LAYOUT_REF_FACE) == 22  # u32
    assert word_get(band, f0_off, 5, C5_LAYOUT_REF_IMPL) == 6  # u32's Impl
    f2_off = lookup(band, f2)
    assert bytes_get(band, f2_off, bytes_name) == b"length"
    assert word_get(band, f2_off, 5, C5_LAYOUT_REF_FACE) == 21  # u16
    assert word_get(band, f2_off, 5, C5_LAYOUT_MARKER) == 0

    # the first def: swap — its stream reads back as step words
    assert made["first_fn_face_id"] != 0
    fn_impl_off = lookup(band, made["first_fn_impl_id"])
    stream = _payload_of(band, fn_impl_off)
    words = list(struct.unpack(f"<{len(stream) // 8}Q", stream))
    # swap's stream (flow.md's word law): field.get rides 6 words
    # (kind, target, argc=2, base, field, result), field.set rides
    # 7 (argc=3, the value between), return rides 1 — 27 words
    assert len(words) == 27, f"the swap stream holds 27 words — got {len(words)}"
    kinds = [words[0], words[6], words[12], words[19], words[26]]
    assert kinds == [STEP_CALL, STEP_CALL, STEP_CALL, STEP_CALL, STEP_RETURN]
    # the field steps target the operator SLOTS (language.md — the
    # operator doors): field.get 13, field.set 14
    assert words[1] == SLOT_FIELD_GET and words[13] == SLOT_FIELD_SET
    # the field argv carries the FIELD OBJECT id (the offset resolved
    # at translate time — the field object carries it)
    assert lookup(band, words[4]) is not None, "the field object resolves"


def test_lower_refuses_the_cut_constructs() -> None:
    """Every construct outside the subset refuses with the word
    that names it — never a half-lowering. Round 17 GREW the
    subset: class, template instantiation, the constructor call
    and the copy builtin LOWER now (their proofs ride the tour
    tests); the honest refusals that remain: an unresolved
    import (the net.slip law: the import IS the version
    requirement, the band without the module refuses) and an
    unknown statement shape."""
    cases = [
        # an unresolved import: the net.slip law
        (b"from pymergetic.rxf.net.slip import slip\n", REFUSE_NAME),
        # an unknown statement: the expression grammar refuses
        # (two operands, no operator — the SYNTAX word)
        (
            b"from pymergetic.rxf.types.uint import u32\ndef f(u32 p) recursion none:\n    frobnicate p\n    return p\n",
            REFUSE_SYNTAX,
        ),
    ]
    for text, want in cases:
        band, frontier, module_id, _ = build_lower_band()
        made = lower(band, frontier, module_id, text)
        assert made is not None, "the door answers"
        assert made["refuse"] == want, f"{text!r}: refuse {made['refuse']}, want {want}"
        assert made["nobjects"] == 0, "a refusal lays nothing"


def test_the_swap_stream_runs() -> None:
    """THE EXECUTION PROOF (round 15 — pure band): the laid stream
    runs WITHOUT answer_for — swap(p) on a Packet-like value object
    swaps the words through the OPERATOR DOORS: field.get/field.set
    call steps resolve through the composed Impl's alias pairs
    (code.alias.count) to the op cluster's door binaries, the
    runner does the id/place resolution, the doors do the word
    arithmetic. The whole thing runs from the band."""
    band, frontier, module_id, _ = build_lower_band()
    made = lower(band, frontier, module_id, SUBSET)
    assert made is not None and made["refuse"] == 0

    # A PACKET INSTANCE: a value object whose payload IS the struct's
    # layout (language.md: a typed slot holds the words — the field
    # offsets are payload-relative, the field objects carry them)
    payload = bytearray(16)
    payload[0:4] = (0x11111111).to_bytes(4, "little")  # src
    payload[4:8] = (0x22222222).to_bytes(4, "little")  # dst
    payload[8:10] = (100).to_bytes(2, "little")  # length
    from pymergetic.rxf.intrinsic.index import mint

    pkt_id = mint(band)
    pkt_obj = make({"words": [(2, C2_ME, pkt_id)], "payload": bytes(payload)})
    _, frontier = band_write(band, made["frontier"], pkt_obj)
    assert setup(band, frontier, 0x40000000), "the save names the packet instance"

    # THE RUN (run_of): the Impl's payload is the stream, its
    # alias pairs are the table — answer_for None proves pure
    # band execution, no python stand-in anywhere
    from pymergetic.rxf.intrinsic.compiler import arch_x86_64
    from pymergetic.rxf.intrinsic.flow import run_of

    # the param binding: swap's `self` frame object carries the
    # packet's id (the argv binding — the caller writes the word).
    # The first call's words: [kind, target, argc, a0, a1, result]
    # — a0 (words[3]) is the base: the `self` frame object
    fn_impl_off = lookup(band, made["first_fn_impl_id"])
    stream_bytes = _payload_of(band, fn_impl_off)
    words = list(struct.unpack(f"<{len(stream_bytes) // 8}Q", stream_bytes))
    param_id = words[3]
    param_off = lookup(band, param_id)
    p_at = param_off + _payload_off_of(band, param_off)
    band[p_at : p_at + 8] = int(pkt_id).to_bytes(8, "little")

    ran = run_of(band, made["first_fn_impl_id"], None, 200, arch_x86_64)
    assert ran is not None, "the pure-band run finishes"
    assert ran["ended"], "the stream returns"

    # SWAP PROOF: src and dst traded places in the instance payload
    pkt_off = lookup(band, pkt_id)
    p_base = pkt_off + _payload_off_of(band, pkt_off)
    src = int.from_bytes(band[p_base : p_base + 4], "little")
    dst = int.from_bytes(band[p_base + 4 : p_base + 8], "little")
    assert src == 0x22222222 and dst == 0x11111111, "swap traded the words"


def test_the_refuse_path_runs() -> None:
    """The refusal path: length_of(p) with p.length > MTU refuses —
    the status object holds the TooLong word (a value.copy of the
    refuse word object, laid under the module by the naming law)
    and the run ends with the refused word."""
    band, frontier, module_id, _ = build_lower_band()
    made = lower(band, frontier, module_id, SUBSET)
    assert made is not None and made["refuse"] == 0

    # a Packet instance with length 2000 > MTU (1500)
    payload = bytearray(16)
    payload[0:4] = (0x11111111).to_bytes(4, "little")
    payload[4:8] = (0x22222222).to_bytes(4, "little")
    payload[8:10] = (2000).to_bytes(2, "little")
    from pymergetic.rxf.intrinsic.index import mint

    pkt_id = mint(band)
    pkt_obj = make({"words": [(2, C2_ME, pkt_id)], "payload": bytes(payload)})
    _, frontier = band_write(band, made["frontier"], pkt_obj)
    assert setup(band, frontier, 0x40000000), "the save names the packet instance"

    # length_of: the second def — walk the module's bag for its Face
    from pymergetic.rxf.intrinsic.core import bytes_get, bytes_name

    fn_face_off = None
    cur = word_get(band, module_off_of(band, module_id), 3, C3_BAG_HEAD)
    count = word_get(band, module_off_of(band, module_id), 3, C3_BAG_COUNT)
    for _ in range(count):
        coff = lookup(band, cur)
        assert coff is not None
        if bytes_get(band, coff, bytes_name) == b"length_of":
            fn_face_off = coff
            break
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    assert fn_face_off is not None, "the length_of Face hangs under the module"
    current = word_get(band, fn_face_off, 4, C4_FACE_CURRENT)
    fn_impl_off = lookup(band, current)

    stream_bytes = _payload_of(band, fn_impl_off)
    words = list(struct.unpack(f"<{len(stream_bytes) // 8}Q", stream_bytes))

    # the param binding: `p` carries the packet's id (a0 of the
    # first call: words[3])
    param_id = words[3]
    param_off = lookup(band, param_id)
    p_at = param_off + _payload_off_of(band, param_off)
    band[p_at : p_at + 8] = int(pkt_id).to_bytes(8, "little")

    # THE RUN (run_of, answer_for None): length_of's stream runs
    # pure-band — field.get, word.gt and value.copy all resolve
    # through the Impl's alias pairs to the op doors' binaries;
    # the MTU comparison (p.length=2000 > 1500) goes through
    # word.gt, refuse TooLong still refuses
    from pymergetic.rxf.intrinsic.compiler import arch_x86_64
    from pymergetic.rxf.intrinsic.flow import run_of

    ran = run_of(band, current, None, 200, arch_x86_64)
    assert ran is not None and ran["ended"], "the refused run still returns"

    # THE REFUSAL PROOF: the status frame object (second child of the
    # def's Impl) holds the TooLong word object's value after the
    # refuse's value.copy — and the refuse word object hangs under
    # the module (the naming law laid it)
    status_id = None
    cur = word_get(band, fn_impl_off, 3, C3_BAG_HEAD)
    count = word_get(band, fn_impl_off, 3, C3_BAG_COUNT)
    names_seen = []
    for _ in range(count):
        coff = lookup(band, cur)
        assert coff is not None
        nm = bytes_get(band, coff, bytes_name)
        names_seen.append(nm)
        if nm == b"status":
            status_id = cur
            break
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    assert status_id is not None, (
        f"the status object rides the Impl's bag: {names_seen}"
    )

    # the TooLong word object under the module
    too_long_id = None
    cur = word_get(band, module_off_of(band, module_id), 3, C3_BAG_HEAD)
    count = word_get(band, module_off_of(band, module_id), 3, C3_BAG_COUNT)
    for _ in range(count):
        coff = lookup(band, cur)
        assert coff is not None
        if bytes_get(band, coff, bytes_name) == b"TooLong":
            too_long_id = cur
            break
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    assert too_long_id is not None, "the refuse word object hangs under the module"
    too_long_word = _word_of(band, too_long_id)
    assert too_long_word != 0, "the refuse word object carries a word"

    # the status holds the same word after the refused run
    assert _word_of(band, status_id) == too_long_word, "the status names the refusal"


def test_the_repoint_proof() -> None:
    """THE RE-POINT PROOF (code.md — the alias-table law): a NEW
    EDITION of word.gt — the inverted compare (a < b, emitted from
    its own unit text) — moved via edition.make + a current move on
    the door's Face; the SAME lowered bytes answer DIFFERENTLY on
    the next run. length_of(p) with p.length = 100 (below the MTU):
    the original word.gt answers 0 (100 > 1500 is false) — the run
    returns the length; after the move the inverted edition answers
    1 (100 < 1500) — the SAME stream refuses TooLong. No byte of the
    lowered program changed; only the band's words moved."""
    from pymergetic.rxf.intrinsic.band import write as band_write
    from pymergetic.rxf.intrinsic.bootstrap import setup
    from pymergetic.rxf.intrinsic.compiler import arch_x86_64, emit, parse
    from pymergetic.rxf.intrinsic.core import bytes_get as core_bytes_get
    from pymergetic.rxf.intrinsic.core import bytes_name
    from pymergetic.rxf.intrinsic.edition import move as edition_move
    from pymergetic.rxf.intrinsic.flow import run_of
    from pymergetic.rxf.intrinsic.index import mint

    band, frontier, module_id, _ = build_lower_band()
    made = lower(band, frontier, module_id, SUBSET)
    assert made is not None and made["refuse"] == 0

    # a Packet instance with length 100 — BELOW the MTU
    payload = bytearray(16)
    payload[0:4] = (0x11111111).to_bytes(4, "little")
    payload[4:8] = (0x22222222).to_bytes(4, "little")
    payload[8:10] = (100).to_bytes(2, "little")
    pkt_id = mint(band)
    pkt_obj = make({"words": [(2, C2_ME, pkt_id)], "payload": bytes(payload)})
    _, frontier = band_write(band, made["frontier"], pkt_obj)
    assert setup(band, frontier, 0x40000000), "the save names the packet instance"

    # length_of's Impl (the walk the refuse test spells)
    cur = word_get(band, module_off_of(band, module_id), 3, C3_BAG_HEAD)
    count = word_get(band, module_off_of(band, module_id), 3, C3_BAG_COUNT)
    fn_face_off = None
    for _ in range(count):
        coff = lookup(band, cur)
        assert coff is not None
        if core_bytes_get(band, coff, bytes_name) == b"length_of":
            fn_face_off = coff
            break
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    assert fn_face_off is not None
    fn_impl = word_get(band, fn_face_off, 4, C4_FACE_CURRENT)

    stream = _payload_of(band, lookup(band, fn_impl))
    words = list(struct.unpack(f"<{len(stream) // 8}Q", stream))
    param_id = words[3]
    param_off = lookup(band, param_id)
    p_at = param_off + _payload_off_of(band, param_off)
    band[p_at : p_at + 8] = int(pkt_id).to_bytes(8, "little")
    stream_before = bytes(stream)

    # RUN 1: the original word.gt — 100 > 1500 answers 0, the run
    # returns the length (NOT refused)
    ran1 = run_of(band, fn_impl, None, 200, arch_x86_64)
    assert ran1 is not None and ran1["ended"], "run 1 finishes"
    assert ran1["last_word"] == 100, "run 1 answers the length — not refused"

    # THE RE-POINT: the word.gt Face (the op cluster's wiring laid
    # it under op); a NEW EDITION whose binary is the inverted
    # compare (a < b). edition.make lays the Impl + the binary
    # pair rides edition.make's extra words + the pair bytes —
    # the door's binary count word and the (40, binary) pair.
    from pymergetic.rxf.intrinsic.core import find as core_find

    path = b"pymergetic.rxf.intrinsic.op.word_gt"
    gt_face_off = core_find(band, path)
    assert gt_face_off is not None, "the word_gt Face resolves through the tree"

    gt_face_id = word_get(band, gt_face_off, 2, C2_ME)
    gt_old_impl = word_get(band, gt_face_off, 4, C4_FACE_CURRENT)
    assert gt_old_impl != 0, "the door Face carries a current Impl"

    # the inverted binary: a < b, emitted from its own unit text
    inv_text = b"uint64_t f(uint64_t a, uint64_t b) { return a < b; }"
    assert parse(inv_text) is not None, "the inverted compare parses"
    inv_code = emit(inv_text, arch_x86_64, lambda *args: 0)
    assert inv_code is not None and len(inv_code) > 0, "the inverted compare emits"

    # the Binary of the new edition
    inv_bin_id = mint(band)
    inv_bin_obj = make(
        {
            "words": [
                (2, C2_ME, inv_bin_id),
                (7, C7_BINARY_ARCH, arch_x86_64),
                (7, C7_BINARY_ENTRY, 0),
                (7, C7_USE_COUNT, 0),
                (7, C7_EDITION_BIND, 0),  # patched below: the Impl id
            ],
            "payload": bytes(inv_code),
            "payload_long": True,
        }
    )
    # the new Impl: the door's words + binary.count 1 + the pair
    inv_impl_id = mint(band)
    # patch the binary's edition.bind
    inv_bin_obj = bytearray(inv_bin_id and inv_bin_obj)
    # (rewritten below — the honest lay: make again with the id)
    inv_bin_obj = make(
        {
            "words": [
                (2, C2_ME, inv_bin_id),
                (7, C7_BINARY_ARCH, arch_x86_64),
                (7, C7_BINARY_ENTRY, 0),
                (7, C7_USE_COUNT, 0),
                (7, C7_EDITION_BIND, inv_impl_id),
            ],
            "payload": bytes(inv_code),
            "payload_long": True,
        }
    )
    pairs = (40).to_bytes(8, "little") + inv_bin_id.to_bytes(8, "little")
    inv_impl_obj = make(
        {
            "words": [
                (2, C2_ME, inv_impl_id),
                (3, C3_LINK_PARENT, gt_face_id),
                (3, 0x40, 0),  # inherit.bases.count
                (3, 0x80, 0),  # inherit.reverse.count
                (4, C4_IMPL_PREV, inv_impl_id),
                (4, C4_IMPL_NEXT, inv_impl_id),
                (4, C4_IMPL_BIND, gt_face_id),
                (7, C7_BINARY_COUNT, 1),
            ],
            "pairs": pairs,
        }
    )
    _, frontier = band_write(band, frontier, inv_bin_obj)
    _, frontier = band_write(band, frontier, inv_impl_obj)
    assert setup(band, frontier, 0x40000000), "the save names the edition's objects"

    # the current move: the SAME Face points at the new Impl
    assert edition_move(band, gt_face_id, inv_impl_id) is True, "current moves"

    # RUN 2: the SAME lowered bytes — the inverted word.gt answers
    # 1 (100 < 1500), the branch refuses TooLong
    ran2 = run_of(band, fn_impl, None, 200, arch_x86_64)
    assert ran2 is not None and ran2["ended"], "run 2 finishes"

    # the refuse word landed in the status object: the re-pointed
    # answer. The refuse word object's word (the naming law)
    too_long_word = None
    cur = word_get(band, module_off_of(band, module_id), 3, C3_BAG_HEAD)
    count = word_get(band, module_off_of(band, module_id), 3, C3_BAG_COUNT)
    for _ in range(count):
        coff = lookup(band, cur)
        assert coff is not None
        if core_bytes_get(band, coff, bytes_name) == b"TooLong":
            too_long_word = _word_of(band, cur)
            break
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    assert too_long_word is not None and too_long_word != 0
    assert ran2["last_word"] == too_long_word, (
        "run 2 refuses TooLong — the SAME bytes answer differently"
    )

    # the stream bytes never changed
    assert bytes(_payload_of(band, lookup(band, fn_impl))) == stream_before, (
        "the lowered bytes never changed"
    )
    # the alias pair still names the OLD Impl id — the door's Face
    # re-resolved current (the live-follow law of run.h)
    assert word_get(band, gt_face_off, 4, C4_FACE_CURRENT) == inv_impl_id, (
        "current moved: the door's Face names the inverted edition"
    )
