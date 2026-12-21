"""The bootstrap through the python seat: the whole chain.

loader bytes → unpack → setup → init → the band lives
(docs/specs/architecture/intrinsics.md — Bootstrap & band build).
The C seats prove the same chain (tests/rxf_c/bootstrap.c,
bootstrap.cpp).
"""

from __future__ import annotations

from pymergetic.rxf.intrinsic.band import write as band_write
from pymergetic.rxf.intrinsic.bootstrap import pack, setup, unpack
from pymergetic.rxf.intrinsic.core import init, make

CAPS2_IDENTITY_ME = 0x01
CAPS2_INDEX_SIZE = 0x10
CAPS2_INDEX_COUNT = 0x20
CAPS3_BAG_HEAD = 0x01
CAPS3_BAG_COUNT = 0x02
CAPS3_ITEM_PREV = 0x04
CAPS3_ITEM_NEXT = 0x08
CAPS3_LINK_PARENT = 0x10
CAPS4_VERSION_FACE_CURRENT = 0x04
CAPS6_BORDER_WEIGHT = 0x01
CAPS6_WORLD_OFFSET = 0x04
CAPS6_WORLD_MINT = 0x10
CAPS6_WORLD_SIZE = 0x08
CAPS6_MAGIC_VALUE = 0x80
CAPS7_BINARY_COUNT = 0x04
CAPS7_BINARY_ARCH = 0x08
CAPS7_BINARY_ENTRY = 0x10
CAPS7_USE_COUNT = 0x40


def build_init_band() -> tuple[bytearray, int]:
    """The band that carries the floor's own entry: the module tree down
    to pymergetic.rxf.intrinsic.init, its Impl and its Binary."""
    band = bytearray(4096)
    frontier = 0

    root = make(
        {
            "face": 12,
            "words": [
                (2, CAPS2_IDENTITY_ME, 0),
                (2, CAPS2_INDEX_SIZE, 8),
                (2, CAPS2_INDEX_COUNT, 0),
                (3, CAPS3_BAG_HEAD, 1),
                (3, CAPS3_BAG_COUNT, 1),
                (6, CAPS6_BORDER_WEIGHT, 255),
                (6, CAPS6_WORLD_OFFSET, 0),
                (6, CAPS6_WORLD_MINT, 7),
                (6, CAPS6_WORLD_SIZE, 0),
                (6, CAPS6_MAGIC_VALUE, 0x216A6230667872),
            ],
            "payload": b"\x00" * (16 * 8),
            "payload_long": True,
        }
    )
    _, frontier = band_write(band, frontier, root)

    def node(
        me: int, parent: int, head: int, count: int, name: bytes, current: int = 0
    ) -> None:
        nonlocal frontier
        words = [
            (2, CAPS2_IDENTITY_ME, me),
            (3, CAPS3_ITEM_PREV, me),
            (3, CAPS3_ITEM_NEXT, me),
            (3, CAPS3_LINK_PARENT, parent),
        ]
        if head or count:
            words += [(3, CAPS3_BAG_HEAD, head), (3, CAPS3_BAG_COUNT, count)]
        if current:
            words += [(4, CAPS4_VERSION_FACE_CURRENT, current)]
        _, frontier = band_write(band, frontier, make({"name": name, "words": words}))

    node(1, 0, 2, 1, b"pymergetic")
    node(2, 1, 3, 1, b"rxf")
    node(3, 2, 4, 1, b"intrinsic")
    node(4, 3, 0, 0, b"init", current=5)

    impl = make(
        {
            "words": [
                (2, CAPS2_IDENTITY_ME, 5),
                (7, CAPS7_BINARY_COUNT, 1),
            ],
            "pairs": (40).to_bytes(8, "little") + (6).to_bytes(8, "little"),
        }
    )
    _, frontier = band_write(band, frontier, impl)

    binary = make(
        {
            "words": [
                (2, CAPS2_IDENTITY_ME, 6),
                (7, CAPS7_BINARY_ARCH, 40),
                (7, CAPS7_BINARY_ENTRY, 0x2000),
                (7, CAPS7_USE_COUNT, 0),
            ],
        }
    )
    _, frontier = band_write(band, frontier, binary)
    return band, frontier


def test_the_bootstrap_chain() -> None:
    band, frontier = build_init_band()

    # setup: the band becomes usable (world.offset, the pairs, freeze)
    assert setup(band, frontier, 0x40000000) is True

    # pack: the image ships as [seat][band]
    image = bytearray(4096)
    image[:64] = b"\xab" * 64  # the seat bytes the loader runs
    band_off = pack(image, 64, bytes(band[:frontier]))
    assert band_off == 64

    # unpack: the scan finds the band inside the loader bytes
    unpacked = unpack(image)
    assert isinstance(unpacked, dict)
    assert unpacked["band_off"] == 64
    assert unpacked["world_offset"] == 0x40000000
    assert unpacked["world_size"] == frontier

    # init: the hand-off on the unpacked band — bind the floor's
    # own entry and pin it once
    live = bytearray(image[unpacked["band_off"] : unpacked["band_off"] + frontier])
    handed = init(live, 40)
    assert isinstance(handed, dict)
    assert handed["impl_id"] == 5
    assert handed["binary_id"] == 6
    assert handed["entry"] == 0x2000
    assert handed["pin"] == 1

    # a second hand-off on the same band: the count is not
    # exclusive (use.md) — the pin of the first is still there
    again = init(live, 40)
    assert again["pin"] == 2


def test_unpack_refuses_noise() -> None:
    image = bytearray(b"\xab" * 256)
    assert unpack(image) is None


def test_unpack_refuses_a_wrong_stamp() -> None:
    band, frontier = build_init_band()
    assert setup(band, frontier, 0x40000000) is True
    # corrupt the magic word (words_start 24 + word 9 * 8 = 96)
    band[96:104] = (0xDEADBEEF).to_bytes(8, "little")
    image = bytearray(1024)
    image[:64] = b"\xab" * 64
    pack(image, 64, bytes(band[:frontier]))
    assert unpack(image) is None


def test_init_refuses_an_arch_without_a_binary() -> None:
    band, frontier = build_init_band()
    assert setup(band, frontier, 0x40000000) is True
    assert init(band, 41) is None  # the Impl holds no binary for 41
