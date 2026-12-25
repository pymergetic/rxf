"""The band graph: one band file decoded to the JSON the page renders.

Reader-only, off-band. The decode mirrors the C header walk
(``docs/specs/architecture/object/index.md`` — the layout every
door derives anew) for the fields the binding does not expose:
which caps bytes an object has, where the words sit, where the
raw-byte regions are. The values themselves come from the doors
(``word_get``, ``len_get``, ``bytes_get``, ``measure``) — the
faces ``tests/test_rxf_band_reader.py`` drives.

Round V2 — THE DOCS BROWSE: the graph carries a ``docs`` list —
the band's own documentation as entries (chapters, docstrings,
notes) with their anchors. The decoder is shape-only: it reads
the lowering's own laws (language.md — a ``doc``-named child is
a docstring bound to its node; an unnamed payload child is a
note; an import child's type.face names the anchor Face it
refers to) and never interprets text. Both directions resolve:
an entry's anchor opens the object's detail, the deep view's
``docs`` block lists the entries bound to the object.
Round C2 — THE MEMBERSHIP: a bag entry whose link.parent is NOT
the bag holder is a MEMBERSHIP REFERENCE, not a tree child
(credit.md — a team's bag holds member ids the way a module holds
its doors; the member hangs under its own link.parent). The tree
adopts only its own: the reference rides ``members`` and the
deep view renders it as the clickable chip row.

Round V3 — THE ID ROUTE & THE PLACEHOLDER CHIPS: the display path
of a child whose name is absent or collides within its parent
routes by id — ``<parent-path>.#<id>`` (the hash marks the
id-route, never a name collision). The language law lays the
selfhost family's temps and notes with no name, and the door's
fold-frame names (rv1v/rv1l) repeat across the fold blocks of one
Impl — the name route collides, the id route resolves: every
object on the band carries exactly ONE display path. The Impls
keep their ``@`` face route (version.impl.bind — the edition
label under the Face is unique); ``find_path`` answers the object
a display path names (the C find door keeps the NAME walk; the
display space adds what the name walk cannot spell). The
placeholder mint reads whole (id-index.md): the owner word
(alloc.placeholder.owner, caps 8 bit 3) flags the series member
(``placeholder`` + ``placeholder_owner``), the reverse read wires
the owner's ``series`` — the bilateral law, every placeholder
names its register back.

The caps bit names are the grammar of ``types/object.h`` — the
one bit map of the floor, never spelled twice.
"""

from __future__ import annotations

import os
import struct
from collections import Counter
from pathlib import Path
from typing import ClassVar

from pymergetic.rxf.intrinsic.band import open as band_open
from pymergetic.rxf.intrinsic.band import walk as band_walk
from pymergetic.rxf.intrinsic.bootstrap import unpack as image_unpack
from tools.viewer.unseal import MAGIC_DEFLATE, sealed_len, unseal

# ---- the caps bits (types/object.h — the bit map of the grammar) ----

CAPS1_TYPE_FACE = 0x01
CAPS1_TYPE_IMPL = 0x02
CAPS1_SIZE_SHORT = 0x04
CAPS1_SIZE_LONG = 0x08
CAPS1_PAYLOAD_SHORT = 0x10
CAPS1_PAYLOAD_LONG = 0x20
CAPS1_TRASH_SHORT = 0x40
CAPS1_TRASH_LONG = 0x80

CAPS2_IDENTITY_ME = 0x01
CAPS2_IDENTITY_PREV = 0x02
CAPS2_IDENTITY_NEXT = 0x04
CAPS2_IDENTITY_NAME_LEN = 0x08
CAPS2_INDEX_SIZE = 0x10
CAPS2_INDEX_COUNT = 0x20
CAPS2_INDEX_PREV = 0x40
CAPS2_INDEX_NEXT = 0x80

CAPS3_BAG_HEAD = 0x01
CAPS3_BAG_COUNT = 0x02
CAPS3_ITEM_PREV = 0x04
CAPS3_ITEM_NEXT = 0x08
CAPS3_LINK_PARENT = 0x10
CAPS3_ACL = 0x20
CAPS3_INHERIT_BASES_COUNT = 0x40
CAPS3_INHERIT_REVERSE_COUNT = 0x80

CAPS4_VERSION_FACE_HEAD = 0x01
CAPS4_VERSION_FACE_COUNT = 0x02
CAPS4_VERSION_FACE_CURRENT = 0x04
CAPS4_VERSION_IMPL_PREV = 0x08
CAPS4_VERSION_IMPL_NEXT = 0x10
CAPS4_VERSION_IMPL_BIND = 0x20
CAPS4_HOLD_INST_HEAD = 0x40
CAPS4_HOLD_INST_COUNT = 0x80

CAPS5_RING_INST_PREV = 0x01
CAPS5_RING_INST_NEXT = 0x02
CAPS5_LAYOUT_WIDTH = 0x04
CAPS5_LAYOUT_FIELD_COUNT = 0x08
CAPS5_LAYOUT_OFFSET = 0x10
CAPS5_LAYOUT_REF_FACE = 0x20
CAPS5_LAYOUT_REF_IMPL = 0x40
CAPS5_LAYOUT_MARKER = 0x80

CAPS6_BORDER_WEIGHT = 0x01
CAPS6_BORDER_RESERVE = 0x02
CAPS6_WORLD_OFFSET = 0x04
CAPS6_WORLD_SIZE = 0x08
CAPS6_WORLD_MINT = 0x10
CAPS6_WORLD_DENSITY = 0x20
CAPS6_WORLD_END = 0x40
CAPS6_MAGIC_VALUE = 0x80

CAPS7_SOURCE_TEXT = 0x01
CAPS7_INCLUDE_COUNT = 0x02
CAPS7_BINARY_COUNT = 0x04
CAPS7_BINARY_ARCH = 0x08
CAPS7_BINARY_ENTRY = 0x10
CAPS7_ALIAS_COUNT = 0x20
CAPS7_USE_COUNT = 0x40
CAPS7_EDITION_BIND = 0x80

CAPS8_INDEX_RANGE_LOW = 0x01
CAPS8_INDEX_RANGE_HIGH = 0x02
CAPS8_TIER_CODE_WORD = 0x04
CAPS8_PLACEHOLDER_OWNER = 0x08
CAPS8_DOOR_ARGV = 0x10  # ROUND DS — the door shape words
CAPS8_DOOR_ANSWER = 0x20
CAPS8_DOOR_SCRATCH = 0x40
CAPS8_DOOR_INOUT = 0x80

GATE_ANCHOR = 0x01
GATE_LOCK = 0x02
GATE_EXT = 0x80

MAGIC = 0x216A6230667872  # `rxf0bj!\0`, little endian (magic.md)

# the labeled family words: (family, field) for every word bit of
# caps 2..8, keyed (caps_k, bit) — the names of the bit map. The
# convention: the GROUP stays implicit (band's families spell
# ('border', 'weight') for band.border.weight); the docs' pages
# carry the full group.family.field names (bit-map.md)
WORD_BITS: dict[tuple[int, int], tuple[str, str]] = {
    (2, CAPS2_IDENTITY_ME): ("identity", "me"),
    (2, CAPS2_IDENTITY_PREV): ("identity", "prev"),
    (2, CAPS2_IDENTITY_NEXT): ("identity", "next"),
    (2, CAPS2_INDEX_SIZE): ("index", "size"),
    (2, CAPS2_INDEX_COUNT): ("index", "count"),
    (2, CAPS2_INDEX_PREV): ("index", "prev"),
    (2, CAPS2_INDEX_NEXT): ("index", "next"),
    (3, CAPS3_BAG_HEAD): ("bag", "head"),
    (3, CAPS3_BAG_COUNT): ("bag", "count"),
    (3, CAPS3_ITEM_PREV): ("item", "prev"),
    (3, CAPS3_ITEM_NEXT): ("item", "next"),
    (3, CAPS3_LINK_PARENT): ("link", "parent"),
    (3, CAPS3_ACL): ("access", "acl"),
    (3, CAPS3_INHERIT_BASES_COUNT): ("inherit", "bases.count"),
    (3, CAPS3_INHERIT_REVERSE_COUNT): ("inherit", "reverse.count"),
    (4, CAPS4_VERSION_FACE_HEAD): ("version.face", "head"),
    (4, CAPS4_VERSION_FACE_COUNT): ("version.face", "count"),
    (4, CAPS4_VERSION_FACE_CURRENT): ("version.face", "current"),
    (4, CAPS4_VERSION_IMPL_PREV): ("version.impl", "prev"),
    (4, CAPS4_VERSION_IMPL_NEXT): ("version.impl", "next"),
    (4, CAPS4_VERSION_IMPL_BIND): ("version.impl", "bind"),
    (4, CAPS4_HOLD_INST_HEAD): ("hold", "inst.head"),
    (4, CAPS4_HOLD_INST_COUNT): ("hold", "inst.count"),
    (5, CAPS5_RING_INST_PREV): ("ring", "inst.prev"),
    (5, CAPS5_RING_INST_NEXT): ("ring", "inst.next"),
    (5, CAPS5_LAYOUT_WIDTH): ("layout", "width"),
    (5, CAPS5_LAYOUT_FIELD_COUNT): ("layout", "field.count"),
    (5, CAPS5_LAYOUT_OFFSET): ("layout", "offset"),
    (5, CAPS5_LAYOUT_REF_FACE): ("layout", "ref.face"),
    (5, CAPS5_LAYOUT_REF_IMPL): ("layout", "ref.impl"),
    (5, CAPS5_LAYOUT_MARKER): ("layout", "marker"),
    (6, CAPS6_BORDER_WEIGHT): ("border", "weight"),
    (6, CAPS6_BORDER_RESERVE): ("border", "reserve"),
    (6, CAPS6_WORLD_OFFSET): ("world", "offset"),
    (6, CAPS6_WORLD_SIZE): ("world", "size"),
    (6, CAPS6_WORLD_MINT): ("world", "mint"),
    (6, CAPS6_WORLD_DENSITY): ("world", "density"),
    (6, CAPS6_WORLD_END): ("world", "end"),
    (6, CAPS6_MAGIC_VALUE): ("magic", "value"),
    (7, CAPS7_SOURCE_TEXT): ("code", "source.text"),
    (7, CAPS7_INCLUDE_COUNT): ("code", "include.count"),
    (7, CAPS7_BINARY_COUNT): ("code", "binary.count"),
    (7, CAPS7_BINARY_ARCH): ("code", "binary.arch"),
    (7, CAPS7_BINARY_ENTRY): ("code", "binary.entry"),
    (7, CAPS7_ALIAS_COUNT): ("code", "alias.count"),
    (7, CAPS7_USE_COUNT): ("code", "use.count"),
    (7, CAPS7_EDITION_BIND): ("code", "edition.bind"),
    # caps 8 (round P2A — the extension chain's first free bits,
    # named by dafc8a9 and this round): the index ranges, the tier
    # mark, and the placeholder's owner word — the groups stay
    # implicit (alloc's range, tier's code, alloc's placeholder)
    (8, CAPS8_INDEX_RANGE_LOW): ("index", "range.low"),
    (8, CAPS8_INDEX_RANGE_HIGH): ("index", "range.high"),
    (8, CAPS8_TIER_CODE_WORD): ("tier", "code.word"),
    (8, CAPS8_PLACEHOLDER_OWNER): ("placeholder", "owner"),
    # ROUND DS — the door shape words (bit-map.md — The door
    # shape): the groups stay implicit (code's door family)
    (8, CAPS8_DOOR_ARGV): ("door", "argv"),
    (8, CAPS8_DOOR_ANSWER): ("door", "answer"),
    (8, CAPS8_DOOR_SCRATCH): ("door", "scratch"),
    (8, CAPS8_DOOR_INOUT): ("door", "inout"),
}

# the small prefix fields (not words) the page shows as flags
PREFIX_BITS: dict[tuple[int, int], tuple[str, str]] = {
    (1, CAPS1_TYPE_FACE): ("type", "face"),
    (1, CAPS1_TYPE_IMPL): ("type", "impl"),
    (1, CAPS1_SIZE_SHORT): ("size", "short"),
    (1, CAPS1_SIZE_LONG): ("size", "long"),
    (1, CAPS1_PAYLOAD_SHORT): ("payload", "short"),
    (1, CAPS1_PAYLOAD_LONG): ("payload", "long"),
    (1, CAPS1_TRASH_SHORT): ("trash", "short"),
    (1, CAPS1_TRASH_LONG): ("trash", "long"),
    (2, CAPS2_IDENTITY_NAME_LEN): ("identity", "name_len"),
}

# the pair lists a count word produces: (caps_k, bit) -> (family,
# field, entry width in bytes) — the count-produced lists after the
# last word (bit-map.md). The graph counts the room; the deep view
# reads the entries.
PAIR_LISTS: dict[tuple[int, int], tuple[str, str, int, int]] = {
    # (family, field, word_width, words_per_pair): every pair list is
    # WORD pairs (a word is 8 bytes — bit-map.md): bases are Face+Impl
    # ids, fields are id+offset, binaries are arch+binary id, aliases
    # are slot+Impl — two 8-byte words per entry
    (3, CAPS3_INHERIT_BASES_COUNT): ("inherit", "bases", 8, 2),
    (5, CAPS5_LAYOUT_FIELD_COUNT): ("layout", "fields", 8, 2),
    (7, CAPS7_INCLUDE_COUNT): ("code", "includes", 8, 1),
    (7, CAPS7_BINARY_COUNT): ("code", "binaries", 8, 2),
    (7, CAPS7_ALIAS_COUNT): ("code", "aliases", 8, 2),
}

# the words whose value names an id the graph can resolve
ID_WORDS: dict[tuple[int, int], str] = {
    (3, CAPS3_BAG_HEAD): "tree.bag.head",
    (3, CAPS3_ITEM_PREV): "tree.item.prev",
    (3, CAPS3_ITEM_NEXT): "tree.item.next",
    (3, CAPS3_LINK_PARENT): "tree.link.parent",
    (4, CAPS4_VERSION_FACE_HEAD): "version.face.head",
    (4, CAPS4_VERSION_FACE_CURRENT): "version.face.current",
    (4, CAPS4_VERSION_IMPL_PREV): "version.impl.prev",
    (4, CAPS4_VERSION_IMPL_NEXT): "version.impl.next",
    (4, CAPS4_VERSION_IMPL_BIND): "version.impl.bind",
    (5, CAPS5_RING_INST_PREV): "ring.inst.prev",
    (5, CAPS5_RING_INST_NEXT): "ring.inst.next",
    (7, CAPS7_SOURCE_TEXT): "code.source.text",
    (7, CAPS7_EDITION_BIND): "code.edition.bind",
    (5, CAPS5_LAYOUT_REF_FACE): "layout.ref.face",
    (5, CAPS5_LAYOUT_REF_IMPL): "layout.ref.impl",
}

ARCH_IDS = {40: "x86_64", 41: "aarch64", 42: "wasm32"}

# the section weights (seed.md — The band of the seed): a border
# OPENS its section; the section of an object follows from the
# weight of the border before it, heaviest first. Round S3 anchors
# three sections between core and original (stdlib, driver, os):
# they ship empty, the borders reserve the room. Round W1 joins the
# bootstrap border (240) between root and core: the boot chain's
# own section — the weight boundary. Round S4 joins the closing
# border (0) behind temp's content: the band's end object, reserve
# 0 — the floor of the ladder, opening no section.
SECTION_ROOT = 255
SECTION_BOOTSTRAP = 240
SECTION_CORE = 224
SECTION_STDLIB = 208
SECTION_DRIVER = 192
SECTION_OS = 184
SECTION_ORIGINAL = 176
SECTION_STATE = 144
SECTION_TEMP = 80
SECTION_CLOSING = 0

SECTION_NAMES = {
    SECTION_ROOT: "root",
    SECTION_BOOTSTRAP: "bootstrap",
    SECTION_CORE: "core",
    SECTION_STDLIB: "stdlib",
    SECTION_DRIVER: "driver",
    SECTION_OS: "os",
    SECTION_ORIGINAL: "original",
    SECTION_STATE: "state",
    SECTION_TEMP: "temp",
    SECTION_CLOSING: "closing",
}


def section_of_weight(weight: int) -> str:
    """The section a border weight names — the C law mirrored
    (alloc/of.h): every weight lands in the section of the NEXT
    HEAVIER border — the border that OPENS it (the smallest border
    weight at or above the object's own; of(200) = 208, stdlib);
    heavier than root is root's. Round S4 — the closing border
    (0) is the floor: it answers "closing" only for its own
    weight; every POSITIVE weight at or below temp's border lands
    in temp, never behind the closing border (of(1) = 80, of(0)
    = 0 — the C seat's 0-arm).
    Round W1: of(230) = 240, bootstrap — the boot chain's border
    between root and core."""
    if weight == SECTION_CLOSING:
        return "closing"
    ladder = (
        (SECTION_TEMP, "temp"),
        (SECTION_STATE, "state"),
        (SECTION_ORIGINAL, "original"),
        (SECTION_OS, "os"),
        (SECTION_DRIVER, "driver"),
        (SECTION_STDLIB, "stdlib"),
        (SECTION_CORE, "core"),
        (SECTION_BOOTSTRAP, "bootstrap"),
        (SECTION_ROOT, "root"),
    )
    for bound_, name in ladder:
        if weight <= bound_:
            return name
    return "root"


def impl_label(impl: dict, by_id: dict[int, dict]) -> str:
    """The edition label of an Impl: the Face's nth edition.

    The seed names the single edition ``Impl``; later floors add
    ``Impl@2``... — the number follows from the version.impl.prev
    ring (the first edition points at itself).
    """
    steps = 0
    cur: dict | None = impl
    seen: set[int] = set()
    while cur is not None and cur["id"] is not None and cur["id"] not in seen and steps < 64:
        seen.add(cur["id"])
        prev = next(
            (
                w["value"]
                for w in cur["words"]
                if w["family"] == "version.impl" and w["field"] == "prev"
            ),
            None,
        )
        if prev is None or prev == cur["id"]:
            break  # the first edition: the ring points at itself
        cur = by_id.get(prev)
        steps += 1
    return "Impl" if steps == 0 else f"Impl@{steps + 1}"


def impl_display_path(impl: dict, by_id: dict[int, dict]) -> str:
    """The display path of an Impl — the addressing law of the
    reader: an Impl is reached through its Face.

    The seed band hangs every Impl unnamed under the root, so
    ``name or kind`` collides (four ``make`` Faces each with their
    own Impl). ``version.impl.bind`` names the Face the edition
    implements; the Face's path (already wired — faces never hang
    under Impl) plus the edition label makes the display path
    unique: ``pymergetic.rxf.intrinsic.core.make@Impl``. An Impl
    without a bind (the bootstrap band's carries identity.me and
    the binary pairs only) falls back to the edition label under
    its tree parent.
    """
    bind = next(
        (
            w["value"]
            for w in impl["words"]
            if w["family"] == "version.impl" and w["field"] == "bind"
        ),
        None,
    )
    face = by_id.get(bind) if bind is not None else None
    if face is not None and face.get("path"):
        # the edition separator is '@' — the docs' own spelling (version.md:
        # module@V3, object@V2); the Impl label rides the same law
        return f"{face['path']}@{impl_label(impl, by_id)}"
    above = by_id.get(impl["parent"]) if impl["parent"] is not None else None
    base = (above["path"] or "") if above is not None else ""
    label = impl_label(impl, by_id)
    return f"{base}.{label}" if base else label


# the kind words: what an object's words say it is — ordered, the
# first hit wins. The version words come before the code words: an
# Impl that names includes is still an Impl, never a header.
KIND_RULES: tuple[tuple[str, tuple[int, int]], ...] = (
    ("root", (6, CAPS6_MAGIC_VALUE)),
    ("impl", (4, CAPS4_VERSION_IMPL_BIND)),
    ("impl", (7, CAPS7_BINARY_COUNT)),  # the code graph holder (code.md): an
    # Impl that names binaries through code.binary.count pairs — the edition
    # words are the full form, the code words are the init-band form
    ("face", (4, CAPS4_VERSION_FACE_CURRENT)),
    ("border", (6, CAPS6_BORDER_WEIGHT)),
    ("binary", (7, CAPS7_BINARY_ARCH)),
    ("header", (7, CAPS7_INCLUDE_COUNT)),
    ("source", (7, CAPS7_SOURCE_TEXT)),
    ("placeholder", (8, CAPS8_PLACEHOLDER_OWNER)),  # the pool mint's series member (P2A)
    ("register", (4, CAPS4_HOLD_INST_HEAD)),  # the pool mint's CPU register (P2A)
    ("index", (2, CAPS2_INDEX_SIZE)),
    ("module", (3, CAPS3_BAG_HEAD)),
    ("item", (3, CAPS3_ITEM_NEXT)),
    ("value", (5, CAPS5_RING_INST_PREV)),
)


def kind_of(words: dict[tuple[int, int], int]) -> str:
    """The kind a word set spells (groups.md — Shapes)."""
    for kind, bit in KIND_RULES:
        if bit in words:
            return kind
    return "object" if words else "bare"


def family_of_kind(kind: str) -> str:
    """The palette family of a kind (the caps.css family words)."""
    return {
        "root": "world",
        "module": "bag",
        "face": "version",
        "impl": "version",
        "source": "source",
        "header": "include",
        "item": "item",
        "binary": "code",
        "index": "index",
        "border": "border",
        "value": "ring",
        "object": "identity",
    }.get(kind, "identity")


def read_word(buf: bytes, off: int) -> int:
    """A little-endian 8-byte word at off."""
    return struct.unpack_from("<Q", buf, off)[0]


def read_u8(buf: bytes, off: int) -> int:
    """One byte at off."""
    return buf[off]


class HeaderDecodeError(ValueError):
    """The header does not read: not an object start here."""


def header_read(buf: bytes, off: int) -> dict:
    """The header of the object at off: gate, ext chain, caps bytes.

    Mirrors the C header walk (core/__init__.h — header_read):
    gate, extension chain, caps bytes in number order.
    """
    if off >= len(buf):
        raise HeaderDecodeError("offset past the end")
    gate = buf[off]
    if gate & GATE_ANCHOR == 0:
        raise HeaderDecodeError("no anchor bit: not an object start")
    present: set[int] = set()
    for bit in range(2, 7):
        if gate & (1 << bit):
            present.add(bit - 1)  # gate bit k names caps byte k-1
    pos = off + 1
    nexts = 0
    nxt = bool(gate & GATE_EXT)
    while nxt:
        if pos >= len(buf):
            raise HeaderDecodeError("the extension chain runs past the end")
        if nexts >= 4:
            raise HeaderDecodeError("the chain runs past the walk's reach")
        ext = buf[pos]
        pos += 1
        if ext & 3:
            raise HeaderDecodeError("extension bits 0/1 must be 0")
        nxt = bool(ext & 0x80)
        for bit in range(2, 7):
            if ext & (1 << bit):
                k = 5 * nexts + bit + 4
                if k > 25:
                    raise HeaderDecodeError("a caps byte past the walk's reach")
                present.add(k)
        nexts += 1
    caps: dict[int, int] = {}
    for k in sorted(present):
        if pos >= len(buf):
            raise HeaderDecodeError("the caps bytes run past the end")
        caps[k] = buf[pos]
        pos += 1
    return {
        "gate": gate,
        "caps": caps,
        "header_len": pos - off,
        "ncaps": len(caps),
        "nexts": nexts,
    }


def _word_bits_before(flags: dict[tuple[int, int], bool], caps_k: int, bit: int) -> int:
    """How many set word bits stand before (caps_k, bit), in bit order."""
    before = 0
    for (k, b) in sorted(WORD_BITS):
        if (k, b) == (caps_k, bit):
            break
        if flags[(k, b)]:
            before += 1
    return before


def layout_read(buf: bytes, off: int) -> dict:
    """The derived layout of the object at off (core/__init__.h —
    layout_read): prefix small fields, words start, pairs, payload,
    name, trash — every place derived anew, never promised.

    All region offsets the answer carries are RELATIVE to the
    object start (the band adds its own offset when it slices).
    """
    head = header_read(buf, off)
    c1 = head["caps"].get(1, 0)
    flags: dict[tuple[int, int], bool] = {}
    for (k, bit) in PREFIX_BITS:
        flags[(k, bit)] = bool(head["caps"].get(k, 0) & bit)
    for (k, bit) in WORD_BITS:
        flags[(k, bit)] = bool(head["caps"].get(k, 0) & bit)
    # the length pair rule: both set is refused
    for short, long_ in (
        (CAPS1_SIZE_SHORT, CAPS1_SIZE_LONG),
        (CAPS1_PAYLOAD_SHORT, CAPS1_PAYLOAD_LONG),
        (CAPS1_TRASH_SHORT, CAPS1_TRASH_LONG),
    ):
        if (c1 & short) and (c1 & long_):
            raise HeaderDecodeError("a length pair with both bits set")

    p = off + head["header_len"]
    p += 8 if flags[(1, CAPS1_TYPE_FACE)] else 0
    p += 8 if flags[(1, CAPS1_TYPE_IMPL)] else 0
    size_off = p
    p += 1 if flags[(1, CAPS1_SIZE_SHORT)] else 0
    p += 8 if flags[(1, CAPS1_SIZE_LONG)] else 0
    payload_len_off = p
    p += 1 if flags[(1, CAPS1_PAYLOAD_SHORT)] else 0
    p += 8 if flags[(1, CAPS1_PAYLOAD_LONG)] else 0
    trash_len_off = p
    p += 1 if flags[(1, CAPS1_TRASH_SHORT)] else 0
    p += 8 if flags[(1, CAPS1_TRASH_LONG)] else 0
    name_len_off = p
    p += 1 if flags[(2, CAPS2_IDENTITY_NAME_LEN)] else 0
    prefix_len = p - off

    nwords = 0
    for (k, bit) in sorted(WORD_BITS):
        if flags[(k, bit)]:
            nwords += 1
    words_start = (prefix_len + 7) & ~7 if nwords else prefix_len

    # the pair lists the counts produce, after the last word
    pairs_len = 0
    pair_counts: dict[tuple[int, int], int] = {}
    for (k, bit), (_fam, _field, per, per_pair) in sorted(PAIR_LISTS.items()):
        if not flags[(k, bit)]:
            continue
        before = _word_bits_before(flags, k, bit)
        place = off + words_start + 8 * before
        if place + 8 > len(buf):
            raise HeaderDecodeError("a count word runs past the end")
        count = read_word(buf, place)
        pair_counts[(k, bit)] = count
        pairs_len += count * per * per_pair
    walk_end = words_start + nwords * 8 + pairs_len

    payload_off = walk_end
    if flags[(1, CAPS1_SIZE_SHORT)]:
        told = read_u8(buf, size_off)
        if told < walk_end:
            raise HeaderDecodeError("the size word names a payload before the walk end")
        payload_off = told
    elif flags[(1, CAPS1_SIZE_LONG)]:
        told = read_word(buf, size_off)
        if told < walk_end:
            raise HeaderDecodeError("the size word names a payload before the walk end")
        payload_off = told

    payload_len = 0
    if flags[(1, CAPS1_PAYLOAD_SHORT)]:
        payload_len = read_u8(buf, payload_len_off)
    elif flags[(1, CAPS1_PAYLOAD_LONG)]:
        if payload_len_off + 8 > len(buf):
            raise HeaderDecodeError("the payload length runs past the end")
        payload_len = read_word(buf, payload_len_off)
    name_len = read_u8(buf, name_len_off) if flags[(2, CAPS2_IDENTITY_NAME_LEN)] else 0
    name_off = payload_off + payload_len
    trash_off = name_off + name_len
    trash_len = 0
    if flags[(1, CAPS1_TRASH_SHORT)]:
        trash_len = read_u8(buf, trash_len_off)
    elif flags[(1, CAPS1_TRASH_LONG)]:
        if trash_len_off + 8 > len(buf):
            raise HeaderDecodeError("the trash length runs past the end")
        trash_len = read_word(buf, trash_len_off)
    total_len = (trash_off + trash_len + 7) & ~7
    if off + total_len > len(buf):
        raise HeaderDecodeError("the object runs past the end of the buffer")

    # the words at their derived places
    words: dict[tuple[int, int], int] = {}
    for (k, bit) in sorted(WORD_BITS):
        if not flags[(k, bit)]:
            continue
        before = _word_bits_before(flags, k, bit)
        place = off + words_start + 8 * before
        if place + 8 > len(buf):
            raise HeaderDecodeError("a word runs past the end")
        words[(k, bit)] = read_word(buf, place)

    return {
        **head,
        "flags": flags,
        "words": words,
        "pair_counts": pair_counts,
        "pairs_len": pairs_len,
        "words_start": words_start,
        "prefix_len": prefix_len,
        "payload_off": payload_off,
        "payload_len": payload_len,
        "name_off": name_off,
        "name_len": name_len,
        "trash_off": trash_off,
        "trash_len": trash_len,
        "total_len": total_len,
    }


def word_place(lay: dict, caps_k: int, bit: int) -> int:
    """The object-relative place of a word bit (derived, never cached)."""
    before = _word_bits_before(lay["flags"], caps_k, bit)
    return lay["words_start"] + 8 * before


def hex_dump(data: bytes, base: int, limit: int = 4096) -> list[dict]:
    """A hex dump the page renders: rows of offset, hex, ascii."""
    rows: list[dict] = []
    shown = data[:limit]
    for i in range(0, len(shown), 16):
        chunk = shown[i : i + 16]
        row_hex = " ".join(f"{b:02x}" for b in chunk)
        row_ascii = "".join(chr(b) if 32 <= b < 127 else "." for b in chunk)
        rows.append({"off": base + i, "hex": row_hex, "ascii": row_ascii})
    if len(data) > limit:
        rows.append(
            {"off": base + len(shown), "hex": f"... {len(data) - limit} more bytes", "ascii": ""}
        )
    return rows


def _pairs_len_of(lay: dict) -> int:
    """The bytes the pair lists take (the count-produced room)."""
    total = 0
    for (k, bit), (_fam, _field, _width, per_pair) in PAIR_LISTS.items():
        if (k, bit) in lay["pair_counts"]:
            total += lay["pair_counts"][(k, bit)] * _width * per_pair
    return total


def _opened_of(unpacked: dict) -> dict:
    """The world words of an unpacked image, in the open() shape."""
    return {
        "root_off": 0,
        "world_offset": unpacked["world_offset"],
        "world_size": unpacked["world_size"],
        "world_mint": unpacked["world_mint"],
        "world_end": unpacked["world_end"],
        "border_weight": unpacked["border_weight"],
    }


def _open_truncated_root(image: bytearray) -> dict | None:
    """Open a plain band whose file ends before world.size says.

    The magic stamp still reads (the root is the first object); a
    truncated FILE is a quirk, not a refusal — the viewer renders
    what parsed. The doors cannot answer this one (open refuses a
    world.size past the buffer — its law), so this helper re-reads
    the root words the same way open does, on the buffer as it is.
    """
    try:
        lay = layout_read(bytes(image), 0)
    except (HeaderDecodeError, struct.error):
        return None
    flags = lay["flags"]
    if not flags[(6, CAPS6_MAGIC_VALUE)]:
        return None
    if lay["words"].get((6, CAPS6_MAGIC_VALUE)) != MAGIC:
        return None
    words = lay["words"]
    return {
        "root_off": 0,
        "world_offset": words.get((6, CAPS6_WORLD_OFFSET), 0),
        "world_size": words.get((6, CAPS6_WORLD_SIZE), 0),
        "world_mint": words.get((6, CAPS6_WORLD_MINT), 0),
        "world_end": words.get((6, CAPS6_WORLD_END), 0),
        "border_weight": words.get((6, CAPS6_BORDER_WEIGHT), 0),
    }


class BandFile:
    """One band file: the buffer, the frontier, the graph answer.

    A plain band file opens directly (the root is the first
    object); a packed ``[seat][band]`` image opens via the magic
    scan (``unpack``) — the law of tests/test_rxf_pack_seated.py.
    """

    def __init__(self, path: str | Path) -> None:
        self.path = Path(path)
        with open(self.path, "rb") as fh:
            self.image = bytearray(fh.read())
        self.band_off = 0
        self.frontier = len(self.image)
        opened = band_open(self.image)
        truncated = False
        if opened is None:
            # the root's world.size may lie past the file's end: a
            # truncated plain band still opens when the stamp reads
            opened = _open_truncated_root(self.image)
            truncated = opened is not None
        if opened is None:
            # not a plain band: a packed image opens via the scan
            unpacked = image_unpack(self.image)
            if unpacked is None:
                raise ValueError(
                    f"{self.path}: no band inside (neither a plain band root "
                    "nor a packed [seat][band] image)"
                )
            self.band_off = int(unpacked["band_off"])
            self.frontier = self.band_off + int(unpacked["world_size"])
            self.band = bytearray(self.image[self.band_off : self.frontier])
            self.opened = _opened_of(unpacked)
        else:
            self.band = self.image
            if opened["world_size"] and not truncated:
                self.frontier = int(opened["world_size"])
            self.opened = dict(opened)
        self._graph: dict | None = None

    # ---- the graph ----

    def graph(self) -> dict:
        """The full graph JSON: objects, world words, quirks (cached)."""
        if self._graph is None:
            self._graph = self._build_graph()
        return self._graph

    def _walk(self) -> tuple[list[dict], list[str]]:
        """The walk, with quirks: what parsed, what the reader refused.

        The reader answers what it answers: a truncated band steps
        as far as it goes (probe decreasing ends) and the tail is
        marked, never guessed.
        """
        end = len(self.band)
        steps = band_walk(self.band, end)
        if isinstance(steps, list):
            return steps, []
        quirks: list[str] = []
        steps = []
        good = end
        while good > 0:
            probe = band_walk(self.band, good)
            if isinstance(probe, list):
                steps = probe
                break
            good -= 8
        if steps:
            reach = sum(int(s["len"]) for s in steps)
            quirks.append(
                f"the walk refused past band offset {reach}: the tail is marked unread"
            )
        else:
            quirks.append("the walk refused: no object parses")
        return steps, quirks

    def _build_graph(self) -> dict:
        """Walk the band, decode every object, wire the tree."""
        buf = bytes(self.band)
        steps, quirks = self._walk()
        objects: list[dict] = []
        for step in steps:
            off = int(step["off"])
            try:
                lay = layout_read(buf, off)
            except (HeaderDecodeError, struct.error) as exc:
                quirks.append(f"object at band offset {off} does not decode: {exc}")
                continue
            if int(step["len"]) != lay["total_len"]:
                quirks.append(
                    f"object at band offset {off}: the walk says {step['len']} bytes, "
                    f"the layout derives {lay['total_len']}"
                )
            objects.append(self._object_of(buf, step, lay))
        by_id = {o["id"]: o for o in objects if o["id"] is not None}
        self._wire_tree(objects, by_id)
        self._wire_kinds(objects, by_id)
        self._wire_arch_faces(objects)
        self._wire_sections(objects)
        self._wire_rings(objects)
        self._wire_placeholders(objects, by_id)
        reach = sum(o["len"] for o in objects)
        if reach < len(self.band):
            quirks.append(
                f"{len(self.band) - reach} bytes behind the last object: free room"
            )
        graph = {
            "path": str(self.path),
            "band_off": self.band_off,
            "frontier": self.frontier,
            "band_len": len(self.band),
            "world": {
                "root_off": self.opened["root_off"],
                "world_offset": self.opened["world_offset"],
                "world_size": self.opened["world_size"],
                "world_mint": self.opened["world_mint"],
                "world_end": self.opened["world_end"],
                "border_weight": self.opened["border_weight"],
            },
            "objects": objects,
            "quirks": quirks,
        }
        graph["docs"] = self._docs_of(objects, by_id)
        return graph

    # ---- the docs browse (round V2) ----

    # THE DOCS LAWS the decoder reads (language.md — the lowering
    # table; lower.c — child_lay):
    #
    # - a DOCSTRING lowers to a "doc"-named child of the node it
    #   documents — the module's intro doc, the const's doc (the
    #   doc FOLLOWS the const in the parent's bag), the struct/def
    #   doc under the construct's Impl. One doc child per node,
    #   the payload the docstring's text.
    # - a '## line' note and a '### block ###' note lower to ONE
    #   UNNAMED payload child of the node whose block holds them,
    #   in bag order (the block note carries the trimmed block).
    # - an import lowers to a child whose type.face prefix field
    #   names the REAL door Face — the anchor it refers to
    #   (never a copy).
    # - a chapter (round D2) is the module these children hang
    #   under, bound to its API anchors through the import
    #   children's type.face targets.
    #
    # The decode is shape-only (the naming law the lowering
    # spells): a "doc" name binds a docstring, an unnamed payload
    # child is a note, an import child anchors. A same-shaped
    # object outside the lowering's law still reads — the pane
    # shows what the band says, never a guess.

    def _docs_of(self, objects: list[dict], by_id: dict[int, dict]) -> list[dict]:
        """The docs entries of the band: every documentation object
        with its anchors, in walk order.

        A documentation object is any child the lowering's shapes
        spell: a "doc"-named child (a docstring, one per node), an
        unnamed payload child (a note, line or block — the parent
        whose block holds it). Every entry carries the ANCHOR —
        the object the doc documents — and its chapter (the nearest
        module ancestor named under the docs tree, when one hangs
        above), so the pane groups docs by chapter and the object
        detail answers the reverse question: which docs bind to
        me. Both directions ride one list: doc → anchors, anchor
        → docs (the deep view's "docs" block filters by
        anchor_id).
        """
        entries: list[dict] = []
        for obj in objects:
            if obj["kind"] != "item":
                continue  # docs ride the item children the lowering lays
            if obj["name"] == "doc" and obj["payload_len"]:
                entries.append(self._doc_entry(obj, "docstring", by_id))
            elif obj["name"] is None and obj["payload_len"]:
                entries.append(self._doc_entry(obj, "note", by_id))
        return entries

    def _doc_entry(self, obj: dict, kind: str, by_id: dict[int, dict]) -> dict:
        """One docs entry: the doc object, its anchor, its chapter,
        its text (the payload decoded; a sealed payload unseals —
        the chip names the law)."""
        buf = bytes(self.band)
        p0, p1 = obj["regions"]["payload"]
        payload = bytes(buf[obj["off"] + p0 : obj["off"] + p1])
        sealed = None
        plain = unseal(payload)
        if plain is not None:
            law = "deflate" if payload[:8] == MAGIC_DEFLATE else "lz4"
            sealed = {
                "law": law,
                "sealed_len": obj["payload_len"],
                "original_len": sealed_len(payload),
            }
            payload = plain
        try:
            text = payload.decode("utf-8")
        except UnicodeDecodeError:
            text = None
        if text is not None:
            printable = sum(1 for c in text if c.isprintable() or c in "\n\r\t")
            if printable < len(text) * 0.9:
                text = None  # bytes, not prose: the pane shows the object's dump
        # the anchor: the node the doc hangs under (the parent the
        # lowering's law names); a docstring that FOLLOWS a named
        # value child in the parent's bag binds to that value (the
        # const's doc — lower.c's pending_const law)
        anchor_id = obj["parent"]
        if kind == "docstring":
            prev = self._prev_named_sibling(obj, by_id)
            if prev is not None:
                anchor_id = prev["id"]
        entry: dict = {
            "off": obj["off"],
            "id": obj["id"],
            "kind": kind,
            "name": obj["name"],
            "path": obj["path"],
            "payload_len": obj["payload_len"],
            "text": text,
            "sealed": sealed,
            "anchor_id": anchor_id,
            "anchor": self._target(by_id, anchor_id) if anchor_id is not None else None,
            "chapter_id": self._chapter_of(obj, by_id),
            "imports": self._imports_of(obj, by_id),
        }
        chapter_id = entry["chapter_id"]
        entry["chapter"] = (
            self._target(by_id, chapter_id) if isinstance(chapter_id, int) else None
        )
        return entry

    # the reserved frame names a def's Impl lays before the doc
    # child (lower.h — the convention objects): a docstring that
    # follows one of these under an IMPL is the DEF's doc, bound
    # to the Impl — never the frame's
    FRAME_NAMES: ClassVar[set[str]] = {"recursion", "status"}

    def _prev_named_sibling(self, obj: dict, by_id: dict[int, dict]) -> dict | None:
        """The named value sibling right before a doc child in the
        parent's bag — the const the docstring documents (the
        bag-order binding of lower.c's pending_const)."""
        parent = by_id.get(obj["parent"]) if obj["parent"] is not None else None
        if parent is None:
            return None
        # a doc under an Impl binds to the Impl itself (the def/
        # struct/enum docstring): the reserved frame children
        # (recursion, status) are the stream's plumbing, never the
        # doc's anchor
        if parent["kind"] == "impl":
            return None
        kids = parent.get("children") or []
        if obj["id"] not in kids:
            return None
        at = kids.index(obj["id"])
        if at == 0:
            return None
        prev = by_id.get(kids[at - 1])
        if prev is None or not prev.get("name") or prev["kind"] != "item":
            return None
        if prev["name"] in self.FRAME_NAMES:
            return None
        # a value child carries a payload word (the const's
        # number); an import child carries none — an import binds
        # the doc to the parent module as before, a value binds
        # the doc to itself (the pending-const law)
        if not prev.get("payload_len"):
            return None
        return prev

    def _chapter_of(self, obj: dict, by_id: dict[int, dict]) -> int | None:
        """The chapter a doc hangs in: the nearest module ancestor
        whose path starts a chapter story (the docs tree's own
        module — ``pymergetic.rxf.docs.api.<name>``), None when the
        doc hangs outside a chapter."""
        cur = by_id.get(obj["parent"]) if obj["parent"] is not None else None
        guard = 0
        while cur is not None and guard < 64:
            guard += 1
            path = cur.get("path") or ""
            if cur["kind"] == "module" and ".docs.api." in f".{path}":
                return cur["id"]
            cur = by_id.get(cur["parent"]) if cur["parent"] is not None else None
        return None

    def _imports_of(self, obj: dict, by_id: dict[int, dict]) -> list[dict]:
        """The import children of the doc's PARENT module (the
        chapter's door links): each names its REAL anchor Face
        through the type.face prefix field — never a copy."""
        parent = by_id.get(obj["parent"]) if obj["parent"] is not None else None
        if parent is None or parent["kind"] != "module":
            return []
        out: list[dict] = []
        for cid in parent.get("children") or []:
            kid = by_id.get(cid)
            if kid is None or kid.get("type_face") is None:
                continue  # an import names its anchor through type.face
            out.append(
                {
                    "name": kid["name"],
                    "id": kid["id"],
                    "face_id": kid["type_face"],
                    "target": self._target(by_id, kid["type_face"]),
                }
            )
        return out

    def _object_of(self, buf: bytes, step: dict, lay: dict) -> dict:
        """One object as the page sees it: id, name, words, regions."""
        off = int(step["off"])
        words = lay["words"]
        kind = kind_of(words)
        name: str | None = None
        if lay["name_len"]:
            raw = buf[off + lay["name_off"] : off + lay["name_off"] + lay["name_len"]]
            name = raw.decode("utf-8", "replace")
        type_face = (
            read_word(buf, off + lay["header_len"]) if lay["flags"][(1, CAPS1_TYPE_FACE)] else None
        )
        type_impl = (
            read_word(buf, off + lay["header_len"] + (8 if type_face is not None else 0))
            if lay["flags"][(1, CAPS1_TYPE_IMPL)]
            else None
        )
        words_end = lay["words_start"] + 8 * len(words)
        display = name or ("root" if kind == "root" else kind)
        return {
            "off": off,
            "len": lay["total_len"],
            "id": step.get("id"),
            "name": name,
            "display": display,
            "path": None,  # wired after every object stands
            "kind": kind,
            "family": family_of_kind(kind),
            "gate": lay["gate"],
            "locked": bool(lay["gate"] & GATE_LOCK),
            "caps": {str(k): v for k, v in sorted(lay["caps"].items())},
            "type_face": type_face,
            "type_impl": type_impl,
            "payload_len": lay["payload_len"],
            "name_len": lay["name_len"],
            "trash_len": lay["trash_len"],
            "prefix_len": lay["prefix_len"],
            "words_start": lay["words_start"],
            "regions": {
                "header": [0, lay["header_len"]],
                "prefix": [lay["header_len"], lay["prefix_len"]],
                "words": [lay["words_start"], words_end],
                "pairs": [words_end, words_end + lay["pairs_len"]],
                "payload": [lay["payload_off"], lay["payload_off"] + lay["payload_len"]],
                "name": [lay["name_off"], lay["name_off"] + lay["name_len"]],
                "trash": [lay["trash_off"], lay["trash_off"] + lay["trash_len"]],
            },
            "words": [
                {
                    "caps_k": k,
                    "bit": bit,
                    "family": fam,
                    "field": field,
                    "value": words[(k, bit)],
                    "place": word_place(lay, k, bit),
                }
                for (k, bit), (fam, field) in sorted(WORD_BITS.items())
                if (k, bit) in words
            ],
            "pair_counts": [
                {
                    "caps_k": k,
                    "bit": bit,
                    "family": fam,
                    "field": field,
                    "count": lay["pair_counts"][(k, bit)],
                    "width": PAIR_LISTS[(k, bit)][2],
                    "per_pair": PAIR_LISTS[(k, bit)][3],
                }
                for (k, bit), (fam, field, _w, _pp) in sorted(PAIR_LISTS.items())
                if (k, bit) in lay["pair_counts"]
            ],
            "section": None,
            "parent": None,
            "children": [],
            "members": [],  # the membership references (the deep view's chip row)
            "ring": {},
            "id_routed": False,  # round V3: the display path routes by id
            "route_label": None,  # the label the route replaced (the kind or the colliding name)
            "placeholder": False,  # round V3: the owner word flags the series member
            "placeholder_owner": None,  # the register's id (the bilateral law)
            "series": [],  # the register's placeholder series (the reverse read)
        }

    def _wire_tree(self, objects: list[dict], by_id: dict[int, dict]) -> None:
        """The tree: link.parent names the parent; the bag ring gives
        the display order; every linked child the ring missed follows.

        THE MEMBERSHIP LAW (credit.md — the actors): a bag entry
        whose link.parent names ANOTHER holder is a MEMBERSHIP
        REFERENCE, not a tree child — a team's bag holds member IDS
        the way a module holds its doors, and the member's own
        tree.parent says where it hangs. The tree adopts only its
        own: a child entry the law refuses lands in ``members``
        (the deep view's chip row) instead of ``children``.
        """
        for obj in objects:
            parent = None
            head = None
            for w in obj["words"]:
                if w["family"] == "link" and w["field"] == "parent":
                    parent = w["value"] if w["value"] in by_id else None
                if w["family"] == "bag" and w["field"] == "head":
                    head = w["value"]
            obj["parent"] = parent
            obj["children"] = []
            obj["members"] = []  # the membership references (never children)
            obj["_bag_head"] = head if head is not None and head in by_id else None
        # the bag ring order, cycle-safe
        for obj in objects:
            head = obj.pop("_bag_head", None)
            if head is None:
                continue
            # a bag.head of 0 with a ring that closes on the ROOT is the
            # seed's placeholder (bag.count 0): an empty bag names no
            # children — the root object is nobody's child
            order: list[int] = []
            refs: list[int] = []
            seen: set[int] = set()
            cur: dict | None = by_id[head]
            while cur is not None and cur["id"] is not None and cur["id"] not in seen:
                seen.add(cur["id"])
                # THE MEMBERSHIP LAW: the entry's link.parent decides —
                # it names the bag holder (a tree child) or someone else
                # (a membership reference: the member hangs elsewhere in
                # the tree, the bag only names it)
                entry_parent = next(
                    (w["value"] for w in cur["words"]
                     if w["family"] == "link" and w["field"] == "parent"),
                    None,
                )
                if entry_parent is not None and entry_parent != obj["id"]:
                    refs.append(cur["id"])
                else:
                    order.append(cur["id"])
                nxt = next(
                    (w["value"] for w in cur["words"] if w["family"] == "item" and w["field"] == "next"),
                    None,
                )
                cur = by_id.get(nxt) if nxt is not None else None
            count = next(
                (w["value"] for w in obj["words"] if w["family"] == "bag" and w["field"] == "count"),
                None,
            )
            if count == 0:
                order = []  # the honest empty bag, whatever the ring spells
                refs = []
            obj["children"] = order
            obj["members"] = refs
        # every linked child the ring never named (an Impl's leaves)
        for obj in objects:
            named = set(obj["children"])
            for other in objects:
                if (
                    other["parent"] == obj["id"]
                    and other["id"] is not None
                    and other["id"] not in named
                ):
                    obj["children"].append(other["id"])
                    named.add(other["id"])
        # THE IMPL ADOPTION (the addressing law, code.md — Run): an Impl's
        # home is its FACE (version.impl.bind), not its tree parent — the
        # seed hangs every Impl at the root as a build convenience; the
        # viewer's tree shows the logical tree: the Impl under its Face,
        # the code objects (source/header/binary) under the Impl.
        for obj in objects:
            if obj["kind"] != "impl":
                continue
            bind = next(
                (
                    w["value"]
                    for w in obj["words"]
                    if w["family"] == "version.impl" and w["field"] == "bind"
                ),
                None,
            )
            face = by_id.get(bind) if bind is not None else None
            if face is None or face["id"] == obj["parent"]:
                continue  # no bind, or already home
            # move: out of the old parent's children, into the Face's
            old = by_id.get(obj["parent"]) if obj["parent"] is not None else None
            if old is not None and obj["id"] in old["children"]:
                old["children"].remove(obj["id"])
            if obj["id"] not in face["children"]:
                face["children"].append(obj["id"])
            obj["parent"] = face["id"]
        # the dotted paths: the root names the stem, every child
        # its own label (the find face reads these paths back).
        # Two phases: everything but Impls first (their bound
        # Faces live anywhere in the tree), then the Impls —
        # impl_display_path reads the Face's wired path. Round V3
        # adds the LAST phase: the id route (a child whose name is
        # absent or collides within its parent routes by id).
        for obj in objects:
            if obj["kind"] == "root":
                obj["path"] = "root"
        for phase in ("tree", "impl"):
            for obj in objects:
                if obj["path"] is not None:
                    continue
                if phase == "tree" and obj["kind"] == "impl":
                    continue  # the impl waits for its Face's path
                chain: list[dict] = []
                cur: dict | None = obj
                guard = 0
                while cur is not None and cur["path"] is None and guard < 512:
                    chain.append(cur)
                    cur = by_id.get(cur["parent"]) if cur["parent"] is not None else None
                    guard += 1
                if phase == "tree" and any(n["kind"] == "impl" for n in chain):
                    continue  # under an Impl: waits for the face route
                if cur is None or cur["path"] is None:
                    # no root above: a loose object. The seed's P2A
                    # objects (the section tables, the register, the
                    # placeholders) hang outside the name tree —
                    # their display collides (eight "index" tables,
                    # eight "placeholder" members), so the loose
                    # path carries the id: unique, honest (the id
                    # is the mint's answer, the display names what
                    # it is).
                    obj["path"] = (
                        f"{obj['display']}@{obj['id']}" if obj["id"] is not None else obj["display"]
                    )
                    chain = []
                for node in reversed(chain):
                    if node["kind"] == "impl":
                        # the addressing law: through the bound Face
                        node["path"] = impl_display_path(node, by_id)
                        continue
                    above = by_id.get(node["parent"]) if node["parent"] is not None else None
                    base = (above["path"] or "") if above is not None else ""
                    label = node["name"] or node["kind"]
                    node["path"] = f"{base}.{label}" if base else label
                    if above is not None and above["kind"] == "root" and node["kind"] != "impl":
                        node["path"] = label  # the root's own children drop the stem
        self._wire_id_routes(objects, by_id)

    # THE ID ROUTE (round V3). The language law lays whole families
    # with no name (language.md: a temp is unnamed, a note is
    # unnamed) and the door's fold-frame names (rv1v/rv1l, lower.rx)
    # repeat across the fold blocks of ONE Impl — the name route
    # collides inside a parent, and a display path is a reader's
    # address: it must name exactly ONE object. The lawful fix is
    # the one the loose objects already ride: route by the id, the
    # mint's own answer:
    #
    #   the label a parent cannot name uniquely → '<parent-path>.#<id>'
    #
    # The hash marks the id-route (the '@' names the Impl's face
    # route, the '#' the id route); the route applies when the name
    # is absent or shared within the parent. The Impls keep their
    # face route (the edition label is unique) and the loose
    # objects keep their own '@id' law; the named tree outside
    # these children keeps the name route (the find face's paths —
    # one face, many readers, pinned in tests/test_rxf_viewer.py).

    @staticmethod
    def _wants_id_route(obj: dict, sibling_names: Counter[str]) -> bool:
        """The id-route law: the name is absent, or shared within
        the parent (two siblings answer one name — the fold frames).
        The Impls keep their '@' face route (version.impl.bind — an
        edition label under its Face is unique); the loose objects
        keep their own '@id' law."""
        if obj["kind"] == "impl" or obj["parent"] is None or obj["id"] is None:
            return False
        if not obj["name"]:
            return True  # the unnamed child: the language's own law
        return sibling_names[obj["name"]] > 1

    def _wire_id_routes(self, objects: list[dict], by_id: dict[int, dict]) -> None:
        """The display paths of the colliding children become
        id-routed — the last phase of the tree wiring, after the
        name routes stand (the decision needs the siblings' names,
        and the parent paths must already be final)."""
        # the names that repeat within one parent
        per_parent: dict[int, Counter[str]] = {}
        for obj in objects:
            if obj["parent"] is None or not obj["name"]:
                continue
            per_parent.setdefault(obj["parent"], Counter())[obj["name"]] += 1
        for obj in objects:
            if not self._wants_id_route(obj, per_parent.get(obj["parent"], Counter[str]())):
                continue
            parent = by_id.get(obj["parent"]) if obj["parent"] is not None else None
            if parent is None or not parent.get("path"):
                continue  # an orphan chain: the loose fallback keeps its own path
            obj["path"] = f"{parent['path']}.#{obj['id']}"
            obj["id_routed"] = True
            obj["route_label"] = obj["name"] or obj["display"]

    def find_path(self, path: str) -> dict | None:
        """The object a display path names — the find/lookup law of
        the viewer's display space.

        The C find door walks NAMES (bag.head/item.next, one level
        per name) — the law of the band, unchanged. The display
        space adds what the name walk cannot spell: the Impl's
        ``@`` face route (an Impl is reached through its Face,
        version.impl.bind — the segment ``<name>@<edition>``
        resolves the named child, then its Impl child by the
        edition label) and round V3's ``#id`` route (a child the
        parent cannot name uniquely). A ``#id`` segment resolves
        by id under its parent, an ``@`` segment lands on the
        Face's bound Impl, a plain name walks the children.
        """
        graph = self.graph()
        objects = graph["objects"]
        if not path:
            return None
        # the whole-path hit first: a graph-wired display path
        hit = next((o for o in objects if o["path"] == path), None)
        if hit is not None:
            return hit
        # the walk: segment by segment from the root (a leading
        # 'root' names the walk's start, the way the root's own
        # children drop the stem in their paths)
        root = next((o for o in objects if o["kind"] == "root"), None)
        if root is None:
            return None
        segs = path.split(".")
        if segs and segs[0] == "root":
            segs = segs[1:]
        cur: dict | None = root
        for seg in segs:
            if cur is None:
                return None
            cur = self._resolve_segment(cur, seg)
        return cur

    def _resolve_segment(self, parent: dict, seg: str) -> dict | None:
        """One path segment against a parent: a '#id' route by id
        (the routed child hangs under this parent), an '@' edition
        tail (the named child, then its bound Impl by label), a
        plain name by the parent's own children."""
        graph = self.graph()
        by_id = {o["id"]: o for o in graph["objects"] if o["id"] is not None}
        if seg.startswith("#") and seg[1:].isdigit():
            hit = by_id.get(int(seg[1:]))
            if hit is not None and hit["parent"] == parent["id"]:
                return hit
            return None
        if "@" in seg:
            name, label = seg.rsplit("@", 1)
            face = None
            for cid in parent.get("children") or []:
                kid = by_id.get(cid)
                if kid is not None and kid.get("name") == name:
                    face = kid
                    break
            if face is None:
                return None
            for cid in face.get("children") or []:
                kid = by_id.get(cid)
                if kid is not None and kid["kind"] == "impl" and impl_label(kid, by_id) == label:
                    return kid
            return None
        for cid in parent.get("children") or []:
            kid = by_id.get(cid)
            if kid is not None and kid.get("name") == seg:
                return kid
        return None

    def _wire_kinds(self, objects: list[dict], by_id: dict[int, dict]) -> None:
        """The code-member kinds: source.text and include.count ride the
        IMPL as words naming their item children; the item itself is
        plain (identity + ring + payload). The reverse index reads the
        words the right way round: an item an Impl names as its source
        is a source; an include id names a header."""
        for impl in objects:
            if impl["kind"] != "impl":
                continue
            for w in impl["words"]:
                target = by_id.get(w["value"])
                if target is None:
                    continue
                if w["family"] == "code" and w["field"] == "source.text":
                    target["kind"] = "source"
                    target["family"] = family_of_kind("source")
                if w["family"] == "code" and w["field"] == "include.count":
                    # the include ids ride the PAIR list, not the word
                    pass
            # the include pairs: the impl's pair list names the headers
            for pc in impl.get("pair_counts", []):
                if pc["family"] == "code" and pc["field"] == "includes":
                    pass  # the deep view carries the values; the graph
                    # pass wires kinds from the words only — the include
                    # ids are pair entries, resolved below
        # the pair-list path: impls carry pair_counts with include ids
        # (the word include.count names the count; the ids follow)
        for impl in objects:
            if impl["kind"] != "impl":
                continue
            includes = next(
                (pc for pc in impl.get("pair_counts", [])
                 if pc["family"] == "code" and pc["field"] == "includes"),
                None,
            )
            if includes is None:
                continue
            # the ids live in the impl's pairs region: read them
            off = impl["off"]
            i0, _i1 = impl["regions"]["pairs"]
            raw = bytes(self.band)
            at = off + i0
            for pc in impl.get("pair_counts", []):
                span = pc["width"] * pc.get("per_pair", 1) * pc["count"]
                if pc["family"] == "code" and pc["field"] == "includes":
                    for _ in range(pc["count"]):
                        hid = int.from_bytes(raw[at : at + 8], "little")
                        target = by_id.get(hid)
                        if target is not None and target["kind"] == "item":
                            target["kind"] = "header"
                            target["family"] = family_of_kind("header")
                        at += 8
                else:
                    at += span

    def _wire_arch_faces(self, objects: list[dict]) -> None:
        """Round S5 — the arch kind flattened: the FACE carries the
        type. An object is ARCHITECTURE when its caps-1 type.face
        prefix field resolves to the arch Face — the Face whose own
        path is ``pymergetic.rxf.types.arch`` (seed.md: id 7 in the
        seed, but the id is the mint's answer, never the law; the
        PATH is what the detection follows).

        The seed's own arch leaves predate the type words — their
        bytes do not move (round S5 changes the KIND spelling, never
        the band) — so the second route rides the tree the compiler
        itself resolves through (compile.h: the band carries the
        arch tree under ``pymergetic.rxf.arch``): a named leaf of
        that module is an arch object. Both routes are the band's
        own data; the kind string is gone."""
        arch_face = next(
            (o for o in objects if o.get("path") == "pymergetic.rxf.types.arch"), None
        )
        arch_module = next(
            (o for o in objects if o.get("path") == "pymergetic.rxf.arch"), None
        )
        for obj in objects:
            via_type = (
                arch_face is not None
                and obj.get("type_face") is not None
                and obj["type_face"] == arch_face["id"]
            )
            via_tree = (
                arch_module is not None
                and obj.get("parent") == arch_module["id"]
                and bool(obj.get("name"))
                # the module's own head-leaf ring: the bag holds the leaves
                and obj["id"] in (arch_module.get("children") or [])
            )
            obj["arch"] = bool(via_type or via_tree)

    def _wire_sections(self, objects: list[dict]) -> None:
        """The sections: a border object opens a section; the weight
        names it (seed.md's table; the closing border — round S4 —
        wires "closing" and opens nothing: it is the band's last
        object)."""
        section = "root"
        for obj in objects:
            weight = next(
                (w["value"] for w in obj["words"] if w["family"] == "border" and w["field"] == "weight"),
                None,
            )
            if weight is not None:
                section = SECTION_NAMES.get(weight, str(weight))
            obj["section"] = section

    def _wire_rings(self, objects: list[dict]) -> None:
        """The ring neighbors: identity, version.impl, ring.inst."""
        for obj in objects:
            by_fam: dict[str, dict[str, int | None]] = {}
            for w in obj["words"]:
                if w["family"] == "identity":
                    by_fam.setdefault("identity", {})[w["field"]] = w["value"]
                if w["family"] == "version.impl":
                    by_fam.setdefault("version.impl", {})[w["field"]] = w["value"]
                if w["family"] == "ring":
                    by_fam.setdefault("ring", {})[w["field"]] = w["value"]
            ident = by_fam.get("identity", {})
            impl = by_fam.get("version.impl", {})
            ring = by_fam.get("ring", {})
            obj["ring"] = {
                "prev": ident.get("prev"),
                "next": ident.get("next"),
                "impl_prev": impl.get("prev"),
                "impl_next": impl.get("next"),
                "inst_prev": ring.get("inst.prev"),
                "inst_next": ring.get("inst.next"),
            }

    def _wire_placeholders(self, objects: list[dict], by_id: dict[int, dict]) -> None:
        """Round V3 — THE PLACEHOLDER MINT READS WHOLE (id-index.md —
        *The placeholder mint*): the owner word
        (alloc.placeholder.owner, caps 8 bit 3) flags the series
        member — ``placeholder`` True, ``placeholder_owner`` the
        register's id — and the reverse read wires the owner's
        ``series``: the register's hold.inst.head/count name it
        (fill.c — the ids' order IS the series' order, the batch
        lays the members gate to gate), and the bilateral law
        cross-checks (every placeholder names its register back;
        a member whose owner word names another register stays
        out — the words are the truth, never the section)."""
        for obj in objects:
            owner = next(
                (
                    w["value"]
                    for w in obj["words"]
                    if w["family"] == "placeholder" and w["field"] == "owner"
                ),
                None,
            )
            if owner is None:
                continue
            obj["placeholder"] = True
            obj["placeholder_owner"] = owner
            register = by_id.get(owner)
            if register is None:
                continue  # a dangling owner: the chip shows the id, the truth
            head = next(
                (
                    w["value"]
                    for w in register["words"]
                    if w["family"] == "hold" and w["field"] == "inst.head"
                ),
                None,
            )
            count = next(
                (
                    w["value"]
                    for w in register["words"]
                    if w["family"] == "hold" and w["field"] == "inst.count"
                ),
                None,
            )
            if head is None or count is None:
                continue  # the holder does not spell a series: no wiring
            series_ids = [head + i for i in range(int(count))]
            register["series"] = [
                self._target(by_id, sid) if sid in by_id else
                {"id": sid, "off": None, "name": None, "path": None}
                for sid in series_ids
            ]

    # ---- the deep view of one object ----

    def deep(self, key: int) -> dict:
        """The deep JSON of one object: hex dumps and resolved refs.

        The key is the band offset or the id — offsets always exist,
        ids only when the object carries identity.me.
        """
        graph = self.graph()
        objects = graph["objects"]
        obj = next((o for o in objects if o["off"] == key), None)
        if obj is None:
            obj = next((o for o in objects if o["id"] == key), None)
        if obj is None:
            raise ValueError(f"no object at band offset or id {key}")
        buf = bytes(self.band)
        out = dict(obj)
        off = obj["off"]
        # the name bytes
        n0, n1 = obj["regions"]["name"]
        out["name_bytes"] = bytes(buf[off + n0 : off + n1]).hex() if obj["name_len"] else None
        # the payload hex dump — a sealed payload (the seal law: a
        # magic that names the compression law + the original
        # length) shows its UNSEALED text and a chip naming the
        # law; a plain payload reads as before
        p0, p1 = obj["regions"]["payload"]
        payload = bytes(buf[off + p0 : off + p1])
        out["payload_hex"] = payload.hex() if obj["payload_len"] <= 8192 else None
        out["payload_dump"] = hex_dump(payload, off + p0)
        out["sealed"] = None
        orig = unseal(payload)
        if orig is not None:
            law = "deflate" if payload[:8] == b"RXFDFLT_" else "lz4"
            out["sealed"] = {"original_len": sealed_len(payload),
                             "sealed_len": obj["payload_len"],
                             "law": law}
            payload = orig
        try:
            text = payload.decode("utf-8")
            printable = sum(1 for c in text if c.isprintable() or c in "\n\r\t")
            out["payload_text"] = text if text and printable >= len(text) * 0.9 else None
        except UnicodeDecodeError:
            out["payload_text"] = None
        # the raw object bytes
        raw = bytes(buf[off : off + obj["len"]])
        out["raw_dump"] = hex_dump(raw, off)
        # the pair entries the count words produce (bit order)
        pairs: list[dict] = []
        at = obj["regions"]["pairs"][0]
        for pc in obj["pair_counts"]:
            width = pc["width"]
            per_pair = pc.get("per_pair", 1)
            values: list[int] = []
            for _ in range(pc["count"]):
                span = width * per_pair
                if at + span > obj["len"]:
                    break  # truncated: render what parsed
                for j in range(per_pair):
                    values.append(
                        int.from_bytes(raw[at + j * width : at + (j + 1) * width], "little")
                    )
                at += span
            pairs.append({**pc, "values": values})
        out["pairs"] = pairs
        # resolved refs: every id word the band knows
        by_id = {o["id"]: o for o in objects if o["id"] is not None}
        refs = []
        for w in obj["words"]:
            label = None
            if (w["caps_k"], w["bit"]) == (7, CAPS7_BINARY_ARCH):
                label = ARCH_IDS.get(w["value"], f"arch {w['value']}")
            refs.append(
                {
                    **w,
                    "path": ID_WORDS.get((w["caps_k"], w["bit"])),
                    "label": label,
                    "target": self._target(by_id, w["value"]),
                }
            )
        for pair in pairs:
            for v in pair["values"]:
                refs.append(
                    {
                        "caps_k": pair["caps_k"],
                        "bit": pair["bit"],
                        "family": pair["family"],
                        "field": pair["field"],
                        "value": v,
                        "place": None,
                        "path": None,
                        "label": None,
                        "target": self._target(by_id, v),
                    }
                )
        out["refs"] = refs
        # THE CREDITS BLOCK (credit.md — the list seat of
        # access.control.list): a work that carries the word names a
        # credit object; the credit object's payload holds the pairs
        # — a count word, then (actor, role) pairs, 16 bytes each. The
        # deep view resolves every pair: the actor as a clickable
        # target (a Face — or an Impl, when the credit pins the
        # edition; the Impl's bind walks up to the Face for the chip's
        # name), the role as the image's role word. Attribution, never
        # authorization: the block shows exactly what the pairs say.
        out["credits"] = self._credits_of(buf, obj, by_id)
        # THE MEMBERS BLOCK (round C2 — credit.md's nesting law): a
        # team's bag holds member IDS — references, never adoptions.
        # The deep view resolves every member the same way the
        # credits resolve their actors: a clickable chip naming the
        # member Face (the tree shows it once, under its own parent;
        # the chip is where the team's detail answers "who is in").
        out["members"] = [
            {
                "id": mid,
                "target": self._target(by_id, mid),
            }
            for mid in obj.get("members") or []
        ]
        # THE PLACEHOLDER BLOCK (round V3 — the placeholder mint): the
        # owner word flags the series member — the chip answers
        # 'owned by register <id>' (clickable to the register); the
        # register's own deep view answers its series as a chip row
        # (hold.inst.head/count read whole, every member clickable).
        # Read-only: the words are the truth, the chips only name them.
        out["placeholder"] = obj.get("placeholder", False)
        out["placeholder_owner"] = obj.get("placeholder_owner")
        out["placeholder_owner_target"] = (
            self._target(by_id, obj["placeholder_owner"])
            if obj.get("placeholder_owner") is not None
            else None
        )
        out["series"] = obj.get("series") or []
        # THE DOCS BLOCK (round V2 — the reverse direction): every
        # docs entry whose anchor_id names THIS object — the
        # docstring bound to it, the notes of its block in bag
        # order, the chapters that import it. The browse lists the
        # doc; the object detail answers back.
        out["docs"] = [
            d
            for d in graph["docs"]
            if d["anchor_id"] == obj["id"]
            or any(
                i["face_id"] == obj["id"]
                for i in d["imports"]
            )
            or d["chapter_id"] == obj["id"]
        ]
        return out

    ROLE_WORDS: ClassVar[dict[int, str]] = {1: "author", 2: "maintainer"}

    def _credits_of(
        self, buf: bytes, obj: dict, by_id: dict[int, dict]
    ) -> list[dict] | None:
        """The resolved credit pairs of a work — None when it carries
        no list word. The reader path: the word names the credit
        object (a child under the work), the credit object's payload
        holds the count and the pairs."""
        acl = next(
            (w["value"] for w in obj["words"]
             if w["family"] == "access" and w["field"] == "acl"),
            None,
        )
        if acl is None:
            return None
        credit = by_id.get(acl)
        if credit is None:
            return [{"actor_id": acl, "role": None, "target": None,
                     "role_word": None}]  # a dangling credit: a quirk, the truth
        p0, p1 = credit["regions"]["payload"]
        raw = buf[credit["off"] + p0 : credit["off"] + p1]
        if len(raw) < 8:
            return []
        count = int.from_bytes(raw[:8], "little")
        out: list[dict] = []
        for i in range(count):
            at = 8 + 16 * i
            if at + 16 > len(raw):
                break  # truncated: render what parsed
            actor_id = int.from_bytes(raw[at : at + 8], "little")
            role = int.from_bytes(raw[at + 8 : at + 16], "little")
            target = by_id.get(actor_id)
            # the actor's display name: the Face's own, or — when the
            # pair pins the edition — the Impl's bound Face's name
            # with the edition label (rouven@Impl)
            name = None
            if target is not None:
                if target["kind"] == "impl":
                    bind = next(
                        (w["value"] for w in target["words"]
                         if w["family"] == "version.impl" and w["field"] == "bind"),
                        None,
                    )
                    face = by_id.get(bind) if bind is not None else None
                    label = (face["name"] if face else None) or target["display"]
                    name = f"{label} (edition pinned)"
                else:
                    name = target["name"] or target["display"]
            out.append(
                {
                    "actor_id": actor_id,
                    "role": role,
                    "role_word": self.ROLE_WORDS.get(role, f"role {role}"),
                    "target": self._target(by_id, actor_id),
                    "actor_name": name,
                }
            )
        return out

    @staticmethod
    def _target(by_id: dict[int, dict], value: int) -> dict | None:
        """The resolved target of an id word, when the band knows it."""
        hit = by_id.get(value)
        if hit is None:
            return None
        return {"id": hit["id"], "off": hit["off"], "name": hit["name"], "path": hit["path"]}

    # ---- raw bytes ----

    def raw(self, start: int, length: int) -> dict:
        """A raw byte window of the band, as hex (the raw scroll)."""
        end = min(len(self.band), start + length)
        start = max(0, start)
        data = bytes(self.band[start:end])
        return {"from": start, "len": len(data), "total": len(self.band), "hex": data.hex()}

    # ---- the watch ----

    def mtime(self) -> float:
        """The file's mtime — the watch checkbox polls it."""
        return os.stat(self.path).st_mtime
