"""The writer through the python seat: the whole cycle.

make writes an object, band.write lays it onto fresh space,
band.save freezes the index — and the Stage-2 reader proves it
back: open finds the stamp, walk steps the objects, find resolves
the path, lookup answers the id, call binds through current to
the binary. The C seats prove the same cycle
(tests/rxf_c/band_writer.c, band_writer.cpp).
"""

from __future__ import annotations

from pymergetic.rxf.intrinsic.band import open as band_open
from pymergetic.rxf.intrinsic.band import save as band_save
from pymergetic.rxf.intrinsic.band import walk as band_walk
from pymergetic.rxf.intrinsic.band import write as band_write
from pymergetic.rxf.intrinsic.core import (
    call_live,
    call_pin,
    call_unpin,
    find,
    make,
    word_get,
    word_set,
)
from pymergetic.rxf.intrinsic.index import build, lookup, mint, next

# the caps bits of types/object.h (the C++ face names them; the
# python seat writes them as numbers)
CAPS2_IDENTITY_ME = 0x01
CAPS2_IDENTITY_PREV = 0x02
CAPS2_IDENTITY_NEXT = 0x04
CAPS2_INDEX_SIZE = 0x10
CAPS2_INDEX_COUNT = 0x20
CAPS3_BAG_HEAD = 0x01
CAPS3_BAG_COUNT = 0x02
CAPS3_ITEM_PREV = 0x04
CAPS3_ITEM_NEXT = 0x08
CAPS3_LINK_PARENT = 0x10
CAPS4_VERSION_FACE_CURRENT = 0x04
CAPS6_BORDER_WEIGHT = 0x01
CAPS6_WORLD_MINT = 0x10
CAPS6_WORLD_SIZE = 0x08
CAPS6_MAGIC_VALUE = 0x80
CAPS7_SOURCE_TEXT = 0x01
CAPS7_BINARY_COUNT = 0x04
CAPS7_BINARY_ARCH = 0x08
CAPS7_BINARY_ENTRY = 0x10
CAPS7_USE_COUNT = 0x40


def make_root(mint_next: int) -> bytes:
    """The root: identity, index (room 8), bag, border, world, magic; the pairs land via save."""
    return make(
        {
            "face": 12,
            "words": [
                (2, CAPS2_IDENTITY_ME, 0),
                (2, CAPS2_INDEX_SIZE, 8),
                (2, CAPS2_INDEX_COUNT, 0),
                (3, CAPS3_BAG_HEAD, 1),
                (3, CAPS3_BAG_COUNT, 1),
                (6, CAPS6_BORDER_WEIGHT, 255),
                (6, CAPS6_WORLD_MINT, mint_next),
                (6, CAPS6_WORLD_SIZE, 0),
                (6, CAPS6_MAGIC_VALUE, 0x216A6230667872),
            ],
            "payload": b"\x00" * (16 * 8),
            "payload_long": True,
        }
    )


def make_node(
    me: int,
    parent: int,
    item_prev: int,
    item_next: int,
    name: bytes,
    head: int = 0,
    count: int = 0,
) -> bytes:
    """A named node; head/count make it a bag (tree.md: one ring per bag)."""
    words = [
        (2, CAPS2_IDENTITY_ME, me),
        (3, CAPS3_ITEM_PREV, item_prev),
        (3, CAPS3_ITEM_NEXT, item_next),
        (3, CAPS3_LINK_PARENT, parent),
    ]
    if head or count:
        words += [
            (3, CAPS3_BAG_HEAD, head),
            (3, CAPS3_BAG_COUNT, count),
        ]
    return make({"name": name, "words": words})


def test_the_whole_cycle() -> None:
    band = bytearray(4096)
    frontier = 0

    # the root, then the child `rxf` (id 1, the head of the ring)
    off_root, frontier = band_write(band, frontier, make_root(2))
    assert off_root == 0
    off_rxf, frontier = band_write(band, frontier, make_node(1, 0, 1, 1, b"rxf"))

    # save: the pairs from a walk, world.size, freeze
    assert band_save(band, frontier) is True

    # open proves the writer
    opened = band_open(band)
    assert isinstance(opened, dict)
    assert opened["world_mint"] == 2
    assert opened["world_size"] == frontier
    assert opened["border_weight"] == 255

    # walk: every object
    steps = band_walk(band, frontier)
    assert [s["off"] for s in steps] == [0, off_rxf]

    # lookup and find answer the same object
    assert lookup(band, 1) == off_rxf
    assert find(band, b"rxf") == off_rxf

    # build: the pairs as they stand
    pairs = build(band, frontier)
    assert pairs == [(0, 0), (1, off_rxf)]  # the root's own pair comes first


def test_mint_moves_the_frontier() -> None:
    band = bytearray(512)
    off, _ = band_write(band, 0, make_root(5))
    assert off == 0
    assert next(band) == 5
    assert mint(band) == 5
    assert next(band) == 6  # the frontier moved


def test_mint_walks_past_taken_ids_after_a_wrap() -> None:
    """M1 — the mint overflow law (id-index.md: ids are used again
    only after the counter has overflowed). A doctored band:
    world.mint is moved BACK onto the id of a living object — the
    next mint must answer an id NO living object holds (it skips
    the taken one), and the mint after answers the next free one.
    The normal path stays the old law: an unwrapped counter answers
    itself at once (test_mint_moves_the_frontier above)."""
    band = bytearray(4096)
    frontier = 0
    # the honest shape first: root, rxf (id 1), core (id 2), the
    # mint above them (3)
    off_root, frontier = band_write(band, frontier, make_root(3))
    assert off_root == 0
    off_rxf, frontier = band_write(band, frontier, make_node(1, 0, 1, 1, b"rxf"))
    off_core, frontier = band_write(band, frontier, make_node(2, 0, 2, 2, b"core"))
    assert band_save(band, frontier) is True

    # the doctor: the counter moves back onto the LIVING id 1
    # (mid-band — the shape of a world that wrapped). The word is
    # rewritten through the writer's own door.
    assert word_set(band, 0, 6, CAPS6_WORLD_MINT, 1) is True
    assert word_get(band, 0, 6, CAPS6_WORLD_MINT) == 1

    # the index is honest, only the word lied: both ids resolve
    assert lookup(band, 1) == off_rxf
    assert lookup(band, 2) == off_core

    # the mint probes: id 1 resolves (taken), id 2 resolves
    # (taken), id 3 is free — it answers 3 and the word moves to 4
    assert mint(band) == 3
    assert word_get(band, 0, 6, CAPS6_WORLD_MINT) == 4
    # the mint after answers the next free one
    assert mint(band) == 4
    assert next(band) == 5


def test_make_refuses_a_bad_spec() -> None:
    # both bits of a length pair: the words list cannot say it —
    # an unknown caps byte (9) is refused
    assert make({"words": [(9, 0x01, 1)]}) is None


def test_call_binds_through_current() -> None:
    band = bytearray(4096)
    frontier = 0
    # the tree of the bind: root holds tools (head 1, count 1),
    # tools holds core (head 2, count 1); core is the Face, its
    # current names the Impl, the Impl's binary pair names the
    # Binary for the arch
    _, frontier = band_write(band, frontier, make_root(7))
    _, frontier = band_write(
        band, frontier, make_node(1, 0, 1, 1, b"tools", head=2, count=1)
    )
    face = make(
        {
            "name": b"core",
            "words": [
                (2, CAPS2_IDENTITY_ME, 2),
                (3, CAPS3_ITEM_PREV, 2),
                (3, CAPS3_ITEM_NEXT, 2),
                (3, CAPS3_LINK_PARENT, 1),
                (4, CAPS4_VERSION_FACE_CURRENT, 5),
            ],
        }
    )
    _, frontier = band_write(band, frontier, face)

    # the Impl: id 5, binary pair (arch 40 → 6)
    impl = make(
        {
            "words": [
                (2, CAPS2_IDENTITY_ME, 5),
                (7, CAPS7_SOURCE_TEXT, 99),
                (7, CAPS7_BINARY_COUNT, 1),
            ],
            "pairs": (40).to_bytes(8, "little") + (6).to_bytes(8, "little"),
        }
    )
    _, frontier = band_write(band, frontier, impl)

    # the Binary: id 6, arch 40, entry 0x1000, use.count 0
    binary = make(
        {
            "words": [
                (2, CAPS2_IDENTITY_ME, 6),
                (7, CAPS7_BINARY_ARCH, 40),
                (7, CAPS7_BINARY_ENTRY, 0x1000),
                (7, CAPS7_USE_COUNT, 0),
            ],
        }
    )
    _, frontier = band_write(band, frontier, binary)

    assert band_save(band, frontier) is True

    # the bind: tools.core → Face → current(5) → Impl → binary 6
    bind = call_live(band, b"tools.core", 40)
    assert isinstance(bind, dict)
    assert bind["impl_id"] == 5
    assert bind["binary_id"] == 6
    assert bind["arch_id"] == 40
    assert bind["entry"] == 0x1000

    # pin/unpin on the binary
    assert call_pin(band, 6) == 1
    assert call_pin(band, 6) == 2
    assert call_unpin(band, 6) == 1
    assert call_unpin(band, 6) == 0
    assert call_unpin(band, 6) is None  # a pin that is not there

    # a path that is not there: refused
    assert call_live(band, b"tools.nope", 40) is None
    # an arch the Impl holds no binary for: refused
    assert call_live(band, b"tools.core", 41) is None


def test_write_refuses_missing_room() -> None:
    band = bytearray(16)
    obj = make_root(2)
    assert band_write(band, 0, obj) is None  # the root does not fit
