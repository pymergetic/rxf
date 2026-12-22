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
    at = 1
    if gate & 0x80:
        at = 2
    caps: dict[int, int] = {}
    for k in range(1, 8):
        if gate & (1 << (k + 1)):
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
    for k in range(2, 8):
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
    band = bytearray(8192)
    frontier = 0
    offsets: dict[int, int] = {}

    def lay(oid: int, words: list[tuple[int, int, int]], name: bytes | None) -> None:
        nonlocal frontier
        spec: dict[str, object] = {"words": words}
        if name is not None:
            spec["name"] = name
        obj = make(spec)  # type: ignore[arg-type]
        off, frontier = band_write(band, frontier, obj)  # type: ignore[misc]
        offsets[oid] = off

    # the root
    root = make(
        {
            "words": [
                (2, C2_ME, 0),
                (2, C2_INDEX_SIZE, 96),
                (2, C2_INDEX_COUNT, 0),
                (3, C3_BAG_HEAD, 1),
                (3, C3_BAG_COUNT, 1),
                (6, C6_BORDER_WEIGHT, 255),
                (6, C6_WORLD_OFFSET, 0),
                (6, C6_WORLD_MINT, 23),
                (6, C6_WORLD_SIZE, 0),
                (6, C6_MAGIC, MAGIC),
            ],
            "payload": b"\x00" * (96 * 16),
            "payload_long": True,
        }
    )
    _, frontier = band_write(band, frontier, root)

    # the module chain: pymergetic(1) rxf(2) types(3) uint(19)
    # each: me, item.prev/next self-closed, parent, bag.head/count
    def module_node(oid: int, name: bytes, parent: int, bag_head: int, bag_count: int) -> None:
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
    module_node(19, b"uint", 3, 21, 2)

    # the scalar Faces: u16 (21) with Impl (5), u32 (22) with Impl (6)
    # — the Impls carry layout.width (the genesis law: a scalar's
    # width lives once, on its type Impl)
    face_node(21, b"u16", 19, 5)
    face_node(22, b"u32", 19, 6)
    impl_node(5, 19, 21, width=2)
    impl_node(6, 19, 22, width=4)

    # the item ring of uint's two Faces: u16.prev = u32, u16.next = u32
    # (the bag walk goes sideways through item.next). The offsets
    # come from lay() — the index pairs are not built yet.
    u16_off = offsets[21]
    u32_off = offsets[22]

    def put_word(off: int, caps: int, bit: int, value: int) -> None:
        """word_set over the raw object (the same door the floor uses)."""
        from pymergetic.rxf.intrinsic.core import word_set

        assert word_set(band, off, caps, bit, value) is True

    put_word(u16_off, 3, C3_ITEM_PREV, 22)
    put_word(u16_off, 3, C3_ITEM_NEXT, 22)
    put_word(u32_off, 3, C3_ITEM_PREV, 21)
    put_word(u32_off, 3, C3_ITEM_NEXT, 21)

    # the lower module node (id 7): the text's constructs hang under it
    module_node(7, b"echo_subset", 0, 0, 0)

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
        fid = int.from_bytes(band[impl_off + pairs_at + 16 * i : impl_off + pairs_at + 16 * i + 8], "little")
        foff = int.from_bytes(band[impl_off + pairs_at + 16 * i + 8 : impl_off + pairs_at + 16 * i + 16], "little")
        field_pairs.append((fid, foff))
    assert [p[1] for p in field_pairs] == [0, 4, 8], "the field offsets: src 0, dst 4, length 8"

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
    that names it — the MVP cut is a refusal, never a half-lowering."""
    cases = [
        (b"from pymergetic.rxf.templates import Option\n", REFUSE_NAME),
        (b"class Echo:\n    u32 x\n", REFUSE_CLASS),
        (b"def f() recursion none:\n    while f:\n        return\n", REFUSE_WHILE),
        (
            b"def f(u32 p) recursion none:\n    if p.src > p.dst:\n        return\n    elif p.src > p.dst:\n        return\n",
            REFUSE_ELIF,
        ),
        (b"enum Dir:\n    upstream = 1\n", REFUSE_ENUM),
    ]
    for text, want in cases:
        band, frontier, module_id, _ = build_lower_band()
        made = lower(band, frontier, module_id, text)
        assert made is not None, "the door answers"
        assert made["refuse"] == want, f"{text!r}: refuse {made['refuse']}, want {want}"
        assert made["nobjects"] == 0, "a refusal lays nothing"


def test_the_swap_stream_runs() -> None:
    """THE EXECUTION PROOF: the laid stream runs through round 12's
    live bind — swap(p) on a Packet-like value object swaps the
    words. The call targets are the operator SLOTS; the stand-in
    answers them as field.get/field.set over the band (the alias
    tables the operator doors will carry)."""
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

    # THE RUN: swap's stream — the call to the swap Face resolves
    # live; the operator slots answer through the stand-in
    fn_impl_off = lookup(band, made["first_fn_impl_id"])
    stream_bytes = _payload_of(band, fn_impl_off)
    words = list(struct.unpack(f"<{len(stream_bytes) // 8}Q", stream_bytes))

    from pymergetic.rxf.intrinsic.flow import run as flow_run

    # the stand-in answers the slots: field.get/field.set read and
    # write the INSTANCE's payload at the field object's offset —
    # the operator door's law (the offset resolved at translate
    # time, the id names the field object)
    def field_width(band: bytearray, fld_off: int) -> int:
        ref_face = word_get(band, fld_off, 5, C5_LAYOUT_REF_FACE)
        return 2 if ref_face == 21 else 4  # u16 / u32 of the test tree

    def answer_for(target, args):
        if target in (SLOT_FIELD_GET, SLOT_FIELD_SET):
            # the base object's word names the INSTANCE (the
            # reference law: a variable IS an object; a typed
            # variable holds the instance's id) — one hop
            base_id = _word_of(band, args[0])
            base_off = lookup(band, base_id)
            fld_off = lookup(band, args[1])
            assert base_off is not None and fld_off is not None
            f_off = word_get(band, fld_off, 5, C5_LAYOUT_OFFSET)
            f_w = field_width(band, fld_off)
            at = base_off + _payload_off_of(band, base_off) + f_off
            if target == SLOT_FIELD_GET:
                return int.from_bytes(band[at : at + f_w], "little")
            value = _word_of(band, args[2])
            band[at : at + f_w] = (value & ((1 << (f_w * 8)) - 1)).to_bytes(f_w, "little")
            return value
        if target == SLOT_VALUE_COPY:
            return _word_of(band, args[0])
        if target == SLOT_WORD_GT:
            return 1 if _word_of(band, args[0]) > _word_of(band, args[1]) else 0
        raise AssertionError(f"unknown slot {target}")

    # the param binding: swap's `self` frame object carries the
    # packet's id (the argv binding — the caller writes the word).
    # The first call's words: [kind, target, argc, a0, a1, result]
    # — a0 (words[3]) is the base: the `self` frame object
    param_id = words[3]
    param_off = lookup(band, param_id)
    p_at = param_off + _payload_off_of(band, param_off)
    band[p_at : p_at + 8] = int(pkt_id).to_bytes(8, "little")

    ran = flow_run(band, words, answer_for, 200)
    assert ran is not None, "the run finishes"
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

    def answer_for(target, args):
        if target == SLOT_FIELD_GET:
            base_id = _word_of(band, args[0])
            base_off = lookup(band, base_id)
            fld_off = lookup(band, args[1])
            assert base_off is not None and fld_off is not None
            f_off = word_get(band, fld_off, 5, C5_LAYOUT_OFFSET)
            width = 2 if word_get(band, fld_off, 5, C5_LAYOUT_REF_FACE) == 21 else 4
            at = base_off + _payload_off_of(band, base_off) + f_off
            return int.from_bytes(band[at : at + width], "little")
        if target == SLOT_VALUE_COPY:
            return _word_of(band, args[0])
        if target == SLOT_WORD_GT:
            return 1 if _word_of(band, args[0]) > _word_of(band, args[1]) else 0
        raise AssertionError(f"unknown slot {target}")

    from pymergetic.rxf.intrinsic.flow import run as flow_run

    ran = flow_run(band, words, answer_for, 200)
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
    assert status_id is not None, f"the status object rides the Impl's bag: {names_seen}"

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
