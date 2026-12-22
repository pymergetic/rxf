"""The seed band: the docs' tree as a real band.

The seed is the first RXF image (docs/specs/architecture/seed.md):
365 objects in walk order — the name tree (root, modules, Faces),
the Impls, the Sources and Headers (the floor's OWN texts — 40
units and 40 headers ship as payloads), the Binaries (the
placeholder signatures this round; the floor's own compiler emits
the real bytes in the self-host round).

The builder lays every object with the tree words (bag/item/link
rings from the parent links), the version words (head/current
from the info fields), the code words on the Impls (source.text,
binary pairs after the last word), and proves the answer with the
floor's own reader: open finds the stamp, walk counts 365, find
resolves pymergetic.rxf.intrinsic.core.measure to its id, lookup
answers every id, the source of measure reads back as its own
unit's bytes.
"""

from __future__ import annotations

import pytest

from pymergetic.rxf.intrinsic.band import open as band_open
from pymergetic.rxf.intrinsic.band import save as band_save
from pymergetic.rxf.intrinsic.band import walk as band_walk
from pymergetic.rxf.intrinsic.core import bytes_get, find, word_get
from pymergetic.rxf.intrinsic.index import lookup
from pymergetic.rxf.tools.writer.seed import (
    binary_bytes_of,
    header_bytes_of,
    parse_info,
    parse_seed,
    source_bytes_of,
)

# the caps bits (types/object.h)
C2_ME = 0x01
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
C6_BORDER_WEIGHT = 0x01
C6_WORLD_MINT = 0x10
C6_WORLD_SIZE = 0x08
C6_MAGIC = 0x80
C7_SOURCE_TEXT = 0x01
C7_INCLUDE_COUNT = 0x02
C7_BINARY_COUNT = 0x04
C7_BINARY_ARCH = 0x08
C7_BINARY_ENTRY = 0x10
C7_USE_COUNT = 0x40
C7_EDITION_BIND = 0x80

ARCH_X86_64 = 40
ARCH_AARCH64 = 41
ARCH_WASM32 = 42
ARCHS = {"x86_64": ARCH_X86_64, "aarch64": ARCH_AARCH64, "wasm32": ARCH_WASM32}
BINARY_FACE = 9
SOURCE_FACE = 10
HEADER_FACE = 11
MAGIC = 0x216A6230667872


def put_word(band: bytearray, off: int, value: int) -> None:
    band[off : off + 8] = int(value).to_bytes(8, "little")


def pad8(band: bytearray) -> None:
    while len(band) % 8:
        band.append(0)


def make_obj(
    name: bytes | None,
    words: list[tuple[int, int, int]],
    pairs: bytes = b"",
    payload: bytes | None = None,
    payload_long: bool = False,
) -> bytes:
    """One object: gate, caps, prefix (name_len), words in bit order, pairs, payload."""
    # collect the caps bytes
    caps: dict[int, int] = {}
    for caps_k, bit, _ in words:
        caps[caps_k] = caps.get(caps_k, 0) | bit
    has_name = name is not None
    if has_name:
        caps[2] = caps.get(2, 0) | 0x08  # name_len
    need_ext = bool(caps.get(6) or caps.get(7))
    gate = 0x01
    for k in (1, 2, 3, 4, 5):
        if caps.get(k):
            gate |= 1 << (k + 1)
    if need_ext:
        gate |= 0x80
    out = bytearray()
    out.append(gate)
    if need_ext:
        ext = 0x04 if caps.get(6) else 0
        ext |= 0x08 if caps.get(7) else 0
        out.append(ext)
    for k in range(1, 8):
        if caps.get(k):
            out.append(caps[k])
    # the small fields: name_len at the end of the prefix
    if has_name:
        out.append(len(name))
    pad8(out)
    # the words in bit order (caps byte, then bit)
    for caps_k, bit, value in sorted(words, key=lambda w: (w[0], w[1])):
        out.extend(int(value).to_bytes(8, "little"))
    out.extend(pairs)
    if payload is not None:
        out.extend(payload)
    # the name rides at the END (bit-map.md: the name bytes follow the
    # payload; the length sits in the prefix)
    if has_name:
        out.extend(name)
    pad8(out)
    return bytes(out)


def real_binary_bytes_of(
    impl_id: int, entries: list[dict], by_id: dict, info: dict
) -> bytes | None:
    """The REAL machine bytes for a binary the floor's compiler
    reads (round 12a — seed.md's self-host law). None when the unit
    is outside today's subset: the seed keeps the signature.

    The registries (round 12b/12c): the bridge stands in for the
    alias-table resolution (the seed's binaries carry the slot
    tables as Impl metadata — code.md; the run-time resolution is
    the flow rounds'), the member offsets and the type sizes are
    the layout_t truth the header walk spells."""
    from pymergetic.rxf.intrinsic.compiler import emit as compiler_emit

    arch = info.get("arch", 0)
    src = source_bytes_of(impl_id, entries, by_id)
    if not src:
        return None

    def bridge(_slot: int, *_args: int) -> int:
        return 0  # the alias-table stand-in: resolution is run time

    members = {
        "total_len": 192,
        "payload_bytes": 152,
        "payload_off": 144,
        "size_off": 0,
        "prefix_len": 0,
        "words_start": 0,
    }
    types = {"pymergetic_rxf_intrinsic_core_layout_t": 208}

    try:
        if arch == ARCH_X86_64:
            code = compiler_emit(src, 40, bridge, members, types)
        elif arch == ARCH_AARCH64:
            code = compiler_emit(src, 41, bridge, members, types)
        else:
            return None  # wasm32: the module form is a later round's payload law
    except Exception:  # noqa: BLE001 — the subset law: outside units keep the signature
        return None
    if code is None:
        return None
    return bytes(code)


def build_seed() -> tuple[bytearray, dict]:
    """The seed band: 365 objects in walk order + the id→offset map."""
    entries = parse_seed()
    by_id = {e["id"]: e for e in entries}
    children: dict[int, list[dict]] = {}
    for e in entries:
        if e["parent"] is not None:
            children.setdefault(e["parent"], []).append(e)

    band = bytearray()
    offsets: dict[int, int] = {}

    def lay(obj: bytes, oid: int) -> int:
        off = len(band)
        band[off : off + len(obj)] = obj
        offsets[oid] = off
        return off

    # first pass: compute the tree rings (item prev/next per parent)
    # and the edition rings per face
    item_ring: dict[int, tuple[int, int]] = {}  # id -> (prev_id, next_id)
    for parent, kids in children.items():
        ids = [k["id"] for k in kids if k["kind"] in ("module", "face", "arch")]
        for i, kid in enumerate(ids):
            prev_k = ids[(i - 1) % len(ids)] if len(ids) > 1 else kid
            next_k = ids[(i + 1) % len(ids)] if len(ids) > 1 else kid
            item_ring[kid] = (prev_k, next_k)

    # second pass: lay every object in id (walk) order
    for e in sorted(entries, key=lambda x: x["id"]):
        oid = e["id"]
        kind = e["kind"]
        info = parse_info(e["info"])
        parent = e["parent"]

        if kind == "root":
            # the root: identity, index (512 pairs), bag, border, world, magic
            words = [
                (2, C2_ME, oid),
                (2, 0x10, 512),  # index.size
                (2, 0x20, 0),  # index.count (filled by save)
                (2, 0x40, 0),  # index.prev
                (2, 0x80, 0),  # index.next
                (3, C3_BAG_HEAD, 1),  # pymergetic
                (3, C3_BAG_COUNT, 1),
                (6, C6_BORDER_WEIGHT, 255),
                (6, C6_WORLD_MINT, 365),
                (6, C6_WORLD_SIZE, 0),
                (6, C6_MAGIC, MAGIC),
            ]
            payload = bytes(512 * 16)  # the index table room
            obj = make_leaf(None, words, b"", payload)
            lay(obj, oid)
            continue

        # the name (every object but the root carries one)
        name = e["name"].encode() if e["name"] not in ("Impl",) else None
        if kind == "impl":
            name = None

        words: list[tuple[int, int, int]] = [(2, C2_ME, oid)]
        pairs = b""

        if kind in ("module", "face", "arch"):
            prev_id, next_id = item_ring[oid]
            words += [
                (3, C3_ITEM_PREV, prev_id),
                (3, C3_ITEM_NEXT, next_id),
                (3, C3_LINK_PARENT, parent),
            ]
            kids = children.get(oid, [])
            kid_ids = [k["id"] for k in kids if k["kind"] in ("module", "face", "arch")]
            words += [
                (3, C3_BAG_HEAD, kid_ids[0] if kid_ids else 0),
                (3, C3_BAG_COUNT, len(kid_ids)),
            ]
            if kind == "face":
                # the version words (version.md — Faces carry version.face.*):
                # head/count/current — the current names the live Impl
                impl_kids = [k["id"] for k in kids if k["kind"] == "impl"]
                current = info.get("version.face.current", 0)
                words += [
                    (4, C4_FACE_HEAD, impl_kids[0] if impl_kids else 0),
                    (4, C4_FACE_COUNT, len(impl_kids)),
                    (4, C4_FACE_CURRENT, current),
                ]
        elif kind == "impl":
            # the edition ring: self (single edition), bind -> the Face
            face_id = parent
            words += [
                (3, C3_LINK_PARENT, 0),  # an Impl has no tree parent words? The
                # seed's Impls sit under the Face in the NAME tree but the impl
                # words are version.impl.*: prev/next/bind
                (3, 0x40, 0),  # inherit.bases.count
                (3, 0x80, 0),  # inherit.reverse.count
                (4, C4_IMPL_PREV, oid),  # self: single edition
                (4, C4_IMPL_NEXT, oid),
                (4, C4_IMPL_BIND, face_id),
            ]
            # the code words: source.text + include.count + binary.count
            src_kids = [k for k in children.get(oid, []) if k["kind"] == "source"]
            hdr_kids = [k for k in children.get(oid, []) if k["kind"] == "header"]
            bin_kids = [k for k in children.get(oid, []) if k["kind"] == "binary"]
            if src_kids:
                words.append((7, C7_SOURCE_TEXT, src_kids[0]["id"]))
            if hdr_kids:
                words.append((7, C7_INCLUDE_COUNT, len(hdr_kids)))
            if bin_kids:
                words.append((7, C7_BINARY_COUNT, len(bin_kids)))
            # the pairs after the last word: include ids, then binary pairs
            pair_parts = []
            for h in hdr_kids:
                pair_parts.extend(int(h["id"]).to_bytes(8, "little"))
            for b in bin_kids:
                arch = ARCHS[b["name"]]
                pair_parts.extend(int(arch).to_bytes(8, "little"))
                pair_parts.extend(int(b["id"]).to_bytes(8, "little"))
            pairs = bytes(pair_parts)
        elif kind in ("source", "header", "binary"):
            # the leaf objects: identity + the tree words (they hang in the
            # Impl's name tree) + the binary words; the type face rides the
            # object's own type (the seed's info names it — the builder
            # records it in the offsets map for the test)
            prev_id, next_id = item_ring.get(oid, (oid, oid))
            words += [
                (3, C3_ITEM_PREV, prev_id),
                (3, C3_ITEM_NEXT, next_id),
                (3, C3_LINK_PARENT, parent),
            ]
            if kind == "binary":
                arch = info.get("arch", 0)
                words += [
                    (7, C7_BINARY_ARCH, arch),
                    (7, C7_BINARY_ENTRY, 0),
                    (7, C7_USE_COUNT, 0),
                    (7, C7_EDITION_BIND, parent),
                ]

        # lay the object
        obj = make_obj(name, words, pairs=pairs)
        lay(obj, oid)

        # the payloads of source/header/binary: append after the object?
        # NO — the payload rides INSIDE the object. The make_obj above does not
        # carry payloads for leaves; the honest fix: rebuild with payload.
        if kind in ("source", "header", "binary"):
            if kind == "source":
                data = source_bytes_of(parent, entries, by_id)
            elif kind == "header":
                data = header_bytes_of(parent, entries, by_id)
            else:
                # the placeholder signature is door:arch — the door is
                # the FACE (the binary's tree grandparent: binary ->
                # Impl -> Face), the arch the object's own name; the
                # old code passed name twice and spelled
                # 'x86_64:x86_64' (round 12a's bug)
                impl = by_id.get(parent)
                face = by_id.get(impl["parent"]) if impl else None
                door = (face or {}).get("name") or e["name"]
                arch = e["name"]
                data = binary_bytes_of(door, arch)
                # round 12a: the REAL bytes for the units the floor's
                # own compiler reads today (seed.md: 'the real bytes
                # come from the floor's own compiler'); the rest keep
                # the signature until the compiler grows (round 10's
                # parse widening feeds this)
                real = real_binary_bytes_of(parent, entries, by_id, info)
                if real is not None:
                    data = real
            if data:
                # rebuild the object with the payload: the payload length is
                # a PREFIX field (payload.short/long on caps 1) — make_leaf
                # writes it; re-lay over the bare object
                off = offsets[oid]
                del band[off:]
                obj = make_leaf(name, words, pairs, data)
                lay(obj, oid)

    return band, offsets


def make_leaf(
    name: bytes | None, words: list[tuple[int, int, int]], pairs: bytes, payload: bytes
) -> bytes:
    """A leaf object with a payload: the length rides the prefix."""
    caps: dict[int, int] = {}
    for caps_k, bit, _ in words:
        caps[caps_k] = caps.get(caps_k, 0) | bit
    has_name = name is not None
    if has_name:
        caps[2] = caps.get(2, 0) | 0x08
    long = len(payload) >= 256
    caps[1] = caps.get(1, 0) | (0x20 if long else 0x10)  # payload.long / short
    need_ext = bool(caps.get(6) or caps.get(7))
    gate = 0x01
    for k in (1, 2, 3, 4, 5):
        if caps.get(k):
            gate |= 1 << (k + 1)
    if need_ext:
        gate |= 0x80
    out = bytearray()
    out.append(gate)
    if need_ext:
        ext = 0x04 if caps.get(6) else 0
        ext |= 0x08 if caps.get(7) else 0
        out.append(ext)
    for k in range(1, 8):
        if caps.get(k):
            out.append(caps[k])
    # the prefix walk order: type ids, size, payload len, trash len —
    # name_len LAST (bit-map.md: caps 2 bit 3 rides behind the body ends)
    if long:
        out.extend(len(payload).to_bytes(8, "little"))
    else:
        out.append(len(payload))
    if has_name:
        out.append(len(name))
    pad8(out)
    for caps_k, bit, value in sorted(words, key=lambda w: (w[0], w[1])):
        out.extend(int(value).to_bytes(8, "little"))
    out.extend(pairs)
    out.extend(payload)
    # the name rides at the END (after the payload)
    if has_name:
        out.extend(name)
    pad8(out)
    return bytes(out)


@pytest.fixture()
def seed() -> tuple[bytearray, dict]:
    """The built seed band: 365 objects, saved (the pairs follow the walk)."""
    band, offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb)) is True
    return bb, offsets


def test_the_seed_holds_365_objects() -> None:
    """seed.md: 93 named objects, 72 Impls, 80 Sources and Headers, 120 Binaries."""
    entries = parse_seed()
    from collections import Counter

    kinds = Counter(e["kind"] for e in entries)
    assert kinds["root"] == 1
    assert kinds["module"] == 17
    assert kinds["face"] == 72
    assert kinds["impl"] == 72
    assert kinds["source"] == 40
    assert kinds["header"] == 40
    assert kinds["binary"] == 120
    assert kinds["arch"] == 3
    assert len(entries) == 365


def test_open_answers_the_world_words(seed: tuple[bytearray, dict]) -> None:
    bb, _ = seed
    opened = band_open(bb)
    assert isinstance(opened, dict)
    assert opened["root_off"] == 0
    assert opened["world_mint"] == 365
    assert opened["world_size"] == len(bb)
    assert opened["border_weight"] == 255


def test_the_walk_counts_every_object(seed: tuple[bytearray, dict]) -> None:
    """The band opens and walks: 365 steps, gate to gate."""
    bb, _ = seed
    steps = band_walk(bb, len(bb))
    assert isinstance(steps, list)
    assert len(steps) == 365


def test_find_resolves_the_doors(seed: tuple[bytearray, dict]) -> None:
    """The name tree: the doors resolve by their dotted paths."""
    bb, _ = seed
    for path in [
        b"pymergetic",
        b"pymergetic.rxf",
        b"pymergetic.rxf.intrinsic.core.measure",
        b"pymergetic.rxf.intrinsic.compiler.emit",
        b"pymergetic.rxf.types.object",
        b"pymergetic.rxf.arch",
    ]:
        off = find(bb, path)
        assert off is not None, f"{path!r} does not resolve"


def test_lookup_answers_every_id(seed: tuple[bytearray, dict]) -> None:
    """Every id of the seed resolves to its band offset."""
    bb, offsets = seed
    for oid, off in offsets.items():
        got = lookup(bb, oid)
        assert got == off, f"id {oid}: lookup answers {got}, laid at {off}"


def test_the_sources_ship_the_floor(seed: tuple[bytearray, dict]) -> None:
    """code.md: the Source of a door holds its own unit text — the seed
    carries its own sources, a rebuild from inside needs no filesystem."""
    bb, _ = seed
    entries = parse_seed()
    by_id = {e["id"]: e for e in entries}
    matched = 0
    for src in [e for e in entries if e["kind"] == "source"]:
        data = source_bytes_of(src["parent"], entries, by_id)
        if not data:
            continue
        off = lookup(bb, src["id"])
        text = bytes_get(bb, off, 0)
        assert text == data, f"source {src['id']} does not match its unit"
        matched += 1
    assert matched == 40  # every door's unit ships


def test_the_headers_ship_the_floor(seed: tuple[bytearray, dict]) -> None:
    """The Header objects hold the doors' header texts."""
    bb, _ = seed
    entries = parse_seed()
    by_id = {e["id"]: e for e in entries}
    matched = 0
    for hdr in [e for e in entries if e["kind"] == "header"]:
        data = header_bytes_of(hdr["parent"], entries, by_id)
        if not data:
            continue
        off = lookup(bb, hdr["id"])
        text = bytes_get(bb, off, 0)
        assert text == data, f"header {hdr['id']} does not match its text"
        matched += 1
    assert matched == 40  # every door's header ships


def test_the_impls_wire_their_world(seed: tuple[bytearray, dict]) -> None:
    """code.md — Function Impl: the words on the Impl (bind, source.text,
    the binary pairs after the last word)."""
    bb, _ = seed
    impl_off = lookup(bb, 127)
    assert impl_off is not None
    assert word_get(bb, impl_off, 4, C4_IMPL_BIND) == 47
    assert word_get(bb, impl_off, 7, C7_SOURCE_TEXT) == 169
    assert word_get(bb, impl_off, 7, C7_BINARY_COUNT) == 3
    face_off = lookup(bb, 47)
    assert word_get(bb, face_off, 4, C4_FACE_CURRENT) == 127


def test_the_binaries_name_their_archs(seed: tuple[bytearray, dict]) -> None:
    """The Binary objects: code.binary.arch names x86_64/aarch64/wasm32."""
    bb, _ = seed
    entries = parse_seed()
    for b in [e for e in entries if e["kind"] == "binary"][:12]:
        off = lookup(bb, b["id"])
        info = parse_info(b["info"])
        assert word_get(bb, off, 7, C7_BINARY_ARCH) == info["arch"]
        assert word_get(bb, off, 7, C7_EDITION_BIND) == b["parent"]


def test_the_seed_ships_real_binaries() -> None:
    """Round 12a (seed.md: 'the real bytes come from the floor's own
    compiler — the self-host round'): every binary the compiler
    reads today carries REAL machine bytes, not the signature. The
    proof: the seed's seat binary (the floor's loader stub) EXECUTES
    from the band and finds a packed band inside an image."""
    import ctypes

    bb, _offsets = build_seed()

    # the SEAT's binary leaf: seed.md's tree names it (the seat Face
    # 80, its Impl 154, the binaries under it — the x86_64 one). A
    # calling unit's payload would bake the trampoline address (the
    # resolution is run time); the SEAT calls nothing — its bytes
    # stand alone. Look the id up and execute exactly it.
    import pymergetic.rxf.core as _ext

    entries = parse_seed()
    by_id = {e["id"]: e for e in entries}
    seat_impl = by_id[154]  # seed.md: the seat Face 80's live Impl
    bin_kids = [
        k for k in entries
        if k["parent"] == seat_impl["id"] and k["kind"] == "binary"
    ]
    x86_bin = next(k for k in bin_kids if parse_info(k["info"]).get("arch") == ARCH_X86_64)
    # the save builds the root's pair table (the lookup reads it)
    from pymergetic.rxf.intrinsic.bootstrap import setup as band_setup

    assert band_setup(bb, len(bb), 0x40000000), "the save names every object"
    off = lookup(bb, x86_bin["id"])
    assert off is not None, "the seat's x86 binary is in the band"
    # the object's honest length (the measure door) — the payload
    # rides inside; a fixed slice would cut the code mid-stream
    obj_len = _ext.intrinsic.core.measure(bb, off)
    assert obj_len is not None and obj_len > 0
    obj = bytes(bb[off : off + obj_len])
    marker = obj.find(b"\x55\x48\x89\xe5")
    assert marker >= 0, "the seat binary holds real x86 code"
    seat_code = obj[marker:]

    # the packed image: seat bytes in front, the band behind
    import sys
    from pathlib import Path

    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from test_rxf_bootstrap import build_init_band

    band, frontier, *_ = build_init_band()
    image = bytearray(4096)
    image[:64] = b"\xab" * 64
    image[64 : 64 + frontier] = band[:frontier]

    libc = ctypes.CDLL(None)
    libc.mmap.restype = ctypes.c_void_p
    addr = libc.mmap(
        ctypes.c_void_p(0),
        ctypes.c_size_t(8192),
        ctypes.c_int(7),
        ctypes.c_int(0x22),
        ctypes.c_int(-1),
        ctypes.c_size_t(0),
    )
    assert addr, "the executable page maps"
    ctypes.memmove(addr, seat_code, len(seat_code))
    fn = ctypes.CFUNCTYPE(
        ctypes.c_int, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)
    )(addr)
    out = ctypes.c_size_t(0)
    rc = fn(bytes(image), len(image), ctypes.byref(out))
    assert rc == 0, "the seed's seat binary answers the find"
    assert out.value == 64, f"the band sits behind the loader bytes, got {out.value}"
