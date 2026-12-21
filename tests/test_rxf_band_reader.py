"""The band reader through the python seat: the doc samples again, byte for byte.

The C seats prove the same samples in tests/rxf_c/band_reader.c
(C11) and band_reader.cpp (C++20, the strict flags); this test
proves the nanobind binding: the same band, the same answers, the
python faces ``pymergetic.rxf.intrinsic.band`` and
``pymergetic.rxf.intrinsic.core``.
"""

from __future__ import annotations

from pymergetic.rxf.intrinsic.band import open as band_open
from pymergetic.rxf.intrinsic.band import walk as band_walk
from pymergetic.rxf.intrinsic.core import find, measure

MAGIC = 0x216A6230667872  # `rxf0bj!\0`, little endian (magic.md)


def put_word(band: bytearray, off: int, value: int) -> None:
    band[off : off + 8] = int(value).to_bytes(8, "little")


def pad8(band: bytearray) -> None:
    while len(band) % 8:
        band.append(0)


def build_root(band: bytearray, mint: int, pairs: list[tuple[int, int]]) -> None:
    """The root of id-index.md: identity, index, bag, border, world, magic, the pairs as payload."""
    band.append(0x9D)  # gate: anchor + caps1 + caps2 + caps3 + ext
    band.append(0x04)  # ext: caps 6 exists
    band.append(0x21)  # caps1: type.face + payload.long (the pairs are the payload)
    band.append(0xF7)  # caps2: identity me/prev/next + index size/count/prev/next
    band.append(0x03)  # caps3: bag.head + bag.count
    band.append(0xFF)  # caps6: border + world + magic
    put_word(band, len(band), 12)  # type.face: the border Face
    put_word(band, len(band), 16 * len(pairs))  # payload.long: the id→offset pairs
    pad8(band)
    put_word(band, len(band), 0)  # identity.me: the root is 0
    put_word(band, len(band), 0)  # identity.prev
    put_word(band, len(band), 0)  # identity.next
    put_word(band, len(band), len(pairs))  # index.size
    put_word(band, len(band), len(pairs))  # index.count
    put_word(band, len(band), 0)  # index.prev
    put_word(band, len(band), 0)  # index.next
    put_word(band, len(band), 0)  # bag.head (filled below)
    put_word(band, len(band), 0)  # bag.count (filled below)
    put_word(band, len(band), 255)  # border.weight
    put_word(band, len(band), 0)  # border.reserve
    put_word(band, len(band), 0x40000000)  # world.offset
    put_word(band, len(band), 0)  # world.size (filled below)
    put_word(band, len(band), mint)  # world.mint
    put_word(band, len(band), 0)  # world.density
    put_word(band, len(band), 0)  # world.end
    put_word(band, len(band), MAGIC)  # magic.value
    for pid, off in pairs:
        put_word(band, len(band), pid)
        put_word(band, len(band), off)


def build_node(
    band: bytearray,
    me: int,
    prev: int,
    next_: int,
    parent: int,
    head: int,
    count: int,
    item_prev: int,
    item_next: int,
    name: bytes,
) -> None:
    """A named module node: identity me/prev/next/name_len, tree bag+item+link."""
    band.append(0x01 | 0x08 | 0x10)  # gate: anchor + caps2 + caps3
    band.append(0x0F)  # caps2: me + prev + next + name_len
    band.append(0x1F)  # caps3: bag head/count + item prev/next + link parent
    band.append(len(name))  # name_len in the prefix
    pad8(band)
    put_word(band, len(band), me)
    put_word(band, len(band), prev)
    put_word(band, len(band), next_)
    put_word(band, len(band), head)
    put_word(band, len(band), count)
    put_word(band, len(band), item_prev)
    put_word(band, len(band), item_next)
    put_word(band, len(band), parent)
    band.extend(name)
    pad8(band)


def sample_band() -> tuple[bytearray, int, int]:
    """The band of index.md: root, pymergetic, rxf — two passes, the writer's way."""
    probe = bytearray()
    build_node(probe, 1, 0, 2, 0, 2, 1, 1, 1, b"pymergetic")
    node1_size = len(probe)

    band = bytearray()
    build_root(band, 3, [(1, 0), (2, 0)])
    off_pymergetic = len(band)
    off_rxf = off_pymergetic + node1_size

    build_node(band, 1, 0, 2, 0, 2, 1, 1, 1, b"pymergetic")
    build_node(band, 2, 1, 0, 1, 0, 0, 2, 2, b"rxf")

    # fix the root's words now that everything stands
    root_size = off_pymergetic
    # the word places: words_start is 24 (prefix: gate 1 + ext 1 +
    # c1 1 + c2 1 + c3 1 + c6 1 + face 8 + payload.long 8 = 22, padded)
    words_start = 24
    put_word(band, words_start + 8 * 7, 1)  # bag.head = 1 (pymergetic)
    put_word(band, words_start + 8 * 8, 2)  # bag.count = 2
    put_word(band, words_start + 8 * 12, len(band))  # world.size
    # the pairs
    put_word(band, root_size - 32, 1)  # pair 0 id
    put_word(band, root_size - 24, off_pymergetic)  # pair 0 offset
    put_word(band, root_size - 16, 2)  # pair 1 id
    put_word(band, root_size - 8, off_rxf)  # pair 1 offset
    return band, off_pymergetic, off_rxf


def test_open_answers_the_world_words() -> None:
    band = sample_band()[0]
    opened = band_open(band)
    assert isinstance(opened, dict)
    assert opened["root_off"] == 0
    assert opened["world_offset"] == 0x40000000
    assert opened["world_mint"] == 3
    assert opened["border_weight"] == 255
    assert opened["world_size"] == len(band)


def test_open_refuses_a_band_without_the_stamp() -> None:
    band = bytearray(64)
    band[0] = 0x05  # gate: caps 1 only — no magic word
    band[1] = 0x11
    band[2] = 23
    assert band_open(band) is None


def test_open_refuses_the_wrong_stamp() -> None:
    band, _, _ = sample_band()
    # the magic word sits at words_start + 8*15
    put_word(band, 24 + 8 * 16, 0xDEADBEEF)
    assert band_open(band) is None


def test_walk_visits_every_object() -> None:
    band, off_pymergetic, off_rxf = sample_band()
    steps = band_walk(band, len(band))
    assert isinstance(steps, list)
    assert [s["off"] for s in steps] == [0, off_pymergetic, off_rxf]
    assert all(s["len"] % 8 == 0 for s in steps)  # every object pads to 8
    root_len = steps[0]["len"]
    assert steps[1]["off"] == root_len


def test_walk_refuses_a_malformed_object() -> None:
    band = bytearray(16)
    band[0] = 0x00  # no anchor: not an object
    assert band_walk(band, len(band)) is None


def test_find_resolves_the_paths_of_the_docs() -> None:
    band, off_pymergetic, off_rxf = sample_band()
    assert find(band, b"pymergetic") == off_pymergetic
    assert find(band, b"pymergetic.rxf") == off_rxf
    assert find(band, b"rxf") is None  # rxf hangs under pymergetic, not the root
    assert find(band, b"pymergetic.nope") is None


def test_measure_still_holds_on_the_sample() -> None:
    band, _, _ = sample_band()
    assert measure(band, 0) == next(
        iter({24 + 8 * 17 + 16 * 2})
    )  # the root: prefix + words + pairs


def test_open_refuses_a_world_size_past_the_band() -> None:
    band, _, _ = sample_band()
    put_word(band, 24 + 8 * 12, len(band) * 2)  # world.size lies
    assert band_open(band) is None
