"""The chapter lowering: the narrative .rx sources to band objects (D2).

THE LAW (round D2 — docs/specs/api/index.md): a narrative chapter
is a MODULE OBJECT in the band's tree. The chapters live as .rx
sources in ``src/pymergetic/rxf/docs/api/``; this module lowers
them onto the seed band (the round-S1 pattern: the band carries
the intrinsic tree, the chapter imports resolve against it) and
answers them as data:

- the chapter's intro: the module's doc object (its payload the
  docstring's text)
- the sections: the note children, in bag order
- the door links: the import children — every import object
  refers to the REAL door Face through its type.face prefix field
  (never a copy — the round-1 lowering law)
- the consts: the named value children (a number that helps the
  prose), with their doc children between them

The lowering lays every chapter under
``pymergetic.rxf.docs.api.<name>``: one fresh ``docs`` module and
one ``api`` module spliced into the seed's tree, then one empty
chapter module per chapter (flow.lower fills the bags). The pages
under docs/specs/api/ render FROM THESE OBJECTS; the sync test
pins that the pages match what lowering produces.

One builder, one law: no second implementation — the lowering is
the flow.lower door, the layout walk is the viewer's reader
(``tools.viewer.graph.layout_read``, the same derivation the C
header spells), nothing here interprets .rx text itself.
"""

from __future__ import annotations

import sys
from dataclasses import dataclass, field
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tests"))

from pymergetic.rxf.intrinsic.band import save as band_save
from pymergetic.rxf.intrinsic.band import write as band_write
from pymergetic.rxf.intrinsic.core import (
    bytes_get,
    bytes_name,
    bytes_payload,
    find,
    make,
    word_get,
    word_set,
)
from pymergetic.rxf.intrinsic.flow import lower
from pymergetic.rxf.intrinsic.index import lookup, mint
from tools.viewer.graph import layout_read

# the caps bits (types/object.h)
C2_ME = 0x01
C3_BAG_HEAD = 0x01
C3_BAG_COUNT = 0x02
C3_ITEM_PREV = 0x04
C3_ITEM_NEXT = 0x08
C3_LINK_PARENT = 0x10

# the chapters in their fixed order (the book's order)
CHAPTERS = [
    "open_a_band",
    "walk_objects",
    "lay_objects",
    "boot_chain",
    "run_composed",
    "lower_print",
]

CHAPTERS_DIR = (
    Path(__file__).resolve().parents[2] / "src" / "pymergetic" / "rxf" / "docs" / "api"
)

# the room behind the seed's frontier: the docs tree (2 shared + 6
# chapter modules) + every chapter's objects (doc, notes, imports,
# consts) — the largest chapter proved under 64 KiB. The book band
# (round K1: every chapter in ONE band) needs the six chapters'
# objects together, so its room is wider.
ROOM = 65536
BOOK_ROOM = 262144
# ROUND CH — the circle words grow every laid object by two words
# (16 bytes): the family's ~5500 objects (~87 KiB) plus the save's
# growth-table room ride the band; the book's chapters add their
# own objects on top. One honest block, grown once.
CIRCLE_ROOM = 524288


@dataclass
class ImportRef:
    """One import object: a door link.

    ``name`` is the imported name (the door leaf, e.g. ``open``);
    ``type_face`` the REAL door Face's id (the import refers, never
    copies); ``path`` the dotted module path the print door spells
    (``pymergetic.rxf.intrinsic.band``).
    """

    name: str
    type_face: int
    path: str


@dataclass
class Chapter:
    """One lowered chapter as data: the module object and its bag.

    ``intro`` is the doc object's payload (the docstring text);
    ``sections`` the note payloads in bag order; ``imports`` the
    import children in bag order; ``consts`` the named value
    children (name, payload word, doc text); ``module_id`` the
    chapter module object's id — the address of the chapter in the
    band.
    """

    name: str
    module_id: int
    intro: str
    sections: list[str] = field(default_factory=list)
    imports: list[ImportRef] = field(default_factory=list)
    consts: list[tuple[str, int, str]] = field(default_factory=list)
    nobjects: int = 0


def _module_node(
    bb: bytearray, frontier: int, oid: int, name: bytes, parent: int
) -> tuple[int, int]:
    """Lay one empty module object; answers (offset, new frontier)."""
    obj = make(
        {
            "words": [
                (2, C2_ME, oid),
                (3, C3_ITEM_PREV, oid),
                (3, C3_ITEM_NEXT, oid),
                (3, C3_LINK_PARENT, parent),
                (3, C3_BAG_HEAD, 0),
                (3, C3_BAG_COUNT, 0),
            ],
            "name": name,
        }
    )
    ans = band_write(bb, frontier, obj)
    assert ans is not None, "the docs tree does not lay: no room"
    off, frontier = ans
    return off, frontier


def build_chapter_band(name: str) -> tuple[bytearray, int]:
    """The demo band of ONE chapter: the seed plus its docs tree.

    The tree the chapter needs: ``pymergetic.rxf.docs.api.<name>``
    — the docs module, the api module, the chapter's own empty
    module (flow.lower fills its bag). The rxf module's item ring
    gains ``docs`` behind ``intrinsic``; the seed's own objects
    never move. Answers the band and the chapter module's id.
    """
    from tests.test_rxf_seed_band import build_seed

    band, _offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(band)) is True
    frontier = len(band)
    bb.extend(b"\x00" * ROOM)

    # the docs module (the tree root of the documentation)
    docs_id = mint(bb)
    docs_off, frontier = _module_node(bb, frontier, docs_id, b"docs", 2)

    # splice docs into rxf's item ring: behind intrinsic, before types
    rxf_off = find(bb, b"pymergetic.rxf")
    rxf_count = word_get(bb, rxf_off, 3, C3_BAG_COUNT)
    intrinsic_off = find(bb, b"pymergetic.rxf.intrinsic")
    intrinsic_id = word_get(bb, intrinsic_off, 2, C2_ME)
    intrinsic_next = word_get(bb, intrinsic_off, 3, C3_ITEM_NEXT)
    assert word_set(bb, rxf_off, 3, C3_BAG_COUNT, rxf_count + 1) is True
    assert word_set(bb, docs_off, 3, C3_ITEM_PREV, intrinsic_id) is True
    assert word_set(bb, docs_off, 3, C3_ITEM_NEXT, intrinsic_next) is True
    assert word_set(bb, intrinsic_off, 3, C3_ITEM_NEXT, docs_id) is True
    types_off = lookup(bb, intrinsic_next)
    assert word_set(bb, types_off, 3, C3_ITEM_PREV, docs_id) is True

    # the api module under docs, the chapter module under api
    api_id = mint(bb)
    api_off, frontier = _module_node(bb, frontier, api_id, b"api", docs_id)
    assert word_set(bb, docs_off, 3, C3_BAG_HEAD, api_id) is True
    assert word_set(bb, docs_off, 3, C3_BAG_COUNT, 1) is True
    chapter_id = mint(bb)
    _chapter_off, frontier = _module_node(
        bb, frontier, chapter_id, name.encode(), api_id
    )
    assert word_set(bb, api_off, 3, C3_BAG_HEAD, chapter_id) is True
    assert word_set(bb, api_off, 3, C3_BAG_COUNT, 1) is True

    # rebuild the pairs: the tree's new members must resolve
    assert band_save(bb, frontier) is True
    return bb, chapter_id


def build_book_band() -> tuple[bytearray, dict[str, int]]:
    """THE BOOK BAND (round K1): every chapter in ONE band.

    The D2 workaround (one chapter per band — the root's pair
    table overflowed) relaxes: the multi-table save (band.save's
    ring growth, id-index.md — How the tables grow) carries the
    whole book, seed and six chapters together, on one band —
    the seed's 4258 objects (round 21: the selfhost family
    joins) plus the docs tree plus every
    chapter's objects (~730 pairs) ride the root's table and the
    tables the save lays behind it. Answers the band and the
    chapter module ids by name.
    """
    from tests.test_rxf_seed_band import build_seed

    band, _offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(band)) is True
    frontier = len(band)
    bb.extend(b"\x00" * (BOOK_ROOM + CIRCLE_ROOM))

    # the docs module (the tree root of the documentation)
    docs_id = mint(bb)
    docs_off, frontier = _module_node(bb, frontier, docs_id, b"docs", 2)

    # splice docs into rxf's item ring: behind intrinsic, before types
    rxf_off = find(bb, b"pymergetic.rxf")
    rxf_count = word_get(bb, rxf_off, 3, C3_BAG_COUNT)
    intrinsic_off = find(bb, b"pymergetic.rxf.intrinsic")
    intrinsic_id = word_get(bb, intrinsic_off, 2, C2_ME)
    intrinsic_next = word_get(bb, intrinsic_off, 3, C3_ITEM_NEXT)
    assert word_set(bb, rxf_off, 3, C3_BAG_COUNT, rxf_count + 1) is True
    assert word_set(bb, docs_off, 3, C3_ITEM_PREV, intrinsic_id) is True
    assert word_set(bb, docs_off, 3, C3_ITEM_NEXT, intrinsic_next) is True
    assert word_set(bb, intrinsic_off, 3, C3_ITEM_NEXT, docs_id) is True
    types_off = lookup(bb, intrinsic_next)
    assert word_set(bb, types_off, 3, C3_ITEM_PREV, docs_id) is True

    # the api module under docs, one empty chapter module per chapter
    api_id = mint(bb)
    api_off, frontier = _module_node(bb, frontier, api_id, b"api", docs_id)
    assert word_set(bb, docs_off, 3, C3_BAG_HEAD, api_id) is True
    assert word_set(bb, docs_off, 3, C3_BAG_COUNT, 1) is True
    chapter_ids: dict[str, int] = {}
    prev_chapter = 0
    for name in CHAPTERS:
        chapter_id = mint(bb)
        _chapter_off, frontier = _module_node(
            bb, frontier, chapter_id, name.encode(), api_id
        )
        prev_chapter = chapter_id
        chapter_ids[name] = chapter_id
    assert word_set(bb, api_off, 3, C3_BAG_COUNT, len(CHAPTERS)) is True

    # rebuild the pairs: the tree's new members must resolve (the
    # chapter ring's wiring below walks by id)
    assert band_save(bb, frontier) is True

    # the chapter item ring, in book order, closed on the first
    prev_chapter = 0
    first_id = 0
    for name in CHAPTERS:
        chapter_id = chapter_ids[name]
        chapter_off = lookup(bb, chapter_id)
        if prev_chapter == 0:
            assert word_set(bb, api_off, 3, C3_BAG_HEAD, chapter_id) is True
            first_id = chapter_id
        else:
            prev_off = lookup(bb, prev_chapter)
            assert word_set(bb, prev_off, 3, C3_ITEM_NEXT, chapter_id) is True
            assert word_set(bb, chapter_off, 3, C3_ITEM_PREV, prev_chapter) is True
        prev_chapter = chapter_id
    last_off = lookup(bb, prev_chapter)
    assert word_set(bb, last_off, 3, C3_ITEM_NEXT, first_id) is True
    first_off = lookup(bb, first_id)
    assert word_set(bb, first_off, 3, C3_ITEM_PREV, prev_chapter) is True

    # lower every chapter onto its own module, in book order
    for name in CHAPTERS:
        text = (CHAPTERS_DIR / f"{name}.rx").read_bytes()
        chapter_id = chapter_ids[name]
        frontier = word_get(bb, 0, 6, 0x08)  # world.size: where the save froze
        made = lower(bb, frontier, chapter_id, text)
        assert made is not None, f"{name}: the lowering door answers"
        assert made["refuse"] == 0, (
            f"{name}: the chapter stays in the subset — refuse word {made['refuse']}"
        )
        # rebuild the pairs so the freshly minted ids resolve
        assert band_save(bb, made["frontier"]) is True
    return bb, chapter_ids


def _ring_of(bb: bytearray, module_off: int) -> list[int]:
    """The ids of a module's bag, head to tail (the item.next walk)."""
    out: list[int] = []
    cur = word_get(bb, module_off, 3, C3_BAG_HEAD)
    count = word_get(bb, module_off, 3, C3_BAG_COUNT)
    for _ in range(count):
        out.append(cur)
        off = lookup(bb, cur)
        cur = word_get(bb, off, 3, C3_ITEM_NEXT)
    return out


def _payload_of(bb: bytearray, off: int) -> bytes:
    """The payload bytes of the object at off."""
    return bytes_get(bb, off, bytes_payload)


def _type_face_of(bb: bytearray, off: int) -> int:
    """The type.face prefix field of the object at off (0 when off)."""
    lay = layout_read(bytes(bb), off)
    if not lay["flags"][(1, 0x01)]:  # CAPS1_TYPE_FACE
        return 0
    import struct

    return struct.unpack_from("<Q", bb, off + lay["header_len"])[0]


def _path_of_face(bb: bytearray, face: int) -> str:
    """The dotted path of a Face (the print door's derivation: the
    link.parent chain, the reverse of find)."""
    parts: list[str] = []
    cur = face
    guard = 0
    while guard < 64:
        guard += 1
        off = lookup(bb, cur)
        nm = bytes_get(bb, off, bytes_name)
        if not nm:
            break  # the root: unnamed
        parts.append(nm.decode())
        cur = word_get(bb, off, 3, C3_LINK_PARENT)
        if cur == 0:
            break
    return ".".join(reversed(parts))


def lower_chapters() -> list[Chapter]:
    """Lower every chapter onto its demo band; answer them as data.

    One demo band per chapter (build_chapter_band's law), every
    chapter under ``pymergetic.rxf.docs.api.<name>``. The lowering
    is the flow door; the walk reads the objects back.
    """
    chapters: list[Chapter] = []
    for name in CHAPTERS:
        text = (CHAPTERS_DIR / f"{name}.rx").read_bytes()
        bb, chapter_id = build_chapter_band(name)
        chapter_off = lookup(bb, chapter_id)
        frontier = word_get(bb, 0, 6, 0x08)  # world.size: where the save froze
        made = lower(bb, frontier, chapter_id, text)
        assert made is not None, f"{name}: the lowering door answers"
        assert made["refuse"] == 0, (
            f"{name}: the chapter stays in the subset — refuse word {made['refuse']}"
        )
        frontier = made["frontier"]  # the lowering's answer: where it froze
        # rebuild the pairs so the freshly minted ids resolve
        assert band_save(bb, frontier) is True

        # the walk: the chapter's bag, in order
        ring = _ring_of(bb, chapter_off)
        intro = ""
        sections: list[str] = []
        imports: list[ImportRef] = []
        consts: list[tuple[str, int, str]] = []
        pending_const: tuple[str, int] | None = None
        for oid in ring:
            off = lookup(bb, oid)
            nm = bytes_get(bb, off, bytes_name)
            if nm == b"doc":
                doc_text = _payload_of(bb, off).decode()
                if pending_const is not None:
                    # the const's doc child: the value's own text
                    cname, cvalue = pending_const
                    consts.append((cname, cvalue, doc_text))
                    pending_const = None
                elif not intro:
                    intro = doc_text
                continue
            if nm:
                # a named child: an import or a const
                payload = _payload_of(bb, off)
                if payload:
                    pending_const = (nm.decode(), int.from_bytes(payload[:8], "little"))
                else:
                    face = _type_face_of(bb, off)
                    path = _path_of_face(bb, face)
                    imports.append(
                        ImportRef(name=nm.decode(), type_face=face, path=path)
                    )
            else:
                sections.append(_payload_of(bb, off).decode())
        chapters.append(
            Chapter(
                name=name,
                module_id=chapter_id,
                intro=intro,
                sections=sections,
                imports=imports,
                consts=consts,
                nobjects=len(ring),
            )
        )
    return chapters
