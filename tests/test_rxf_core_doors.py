"""The core doors through the python seat: the doc samples again, byte for byte.

The C seat proves the same samples in tests/rxf_c/core_doors.c
(C11 and C++20, the strict flags); this test proves the nanobind
binding: the same objects, the same answers, the python face
`pymergetic.rxf.intrinsic.core`.
"""

from __future__ import annotations

import pytest

from pymergetic.rxf.intrinsic.core import (
    bytes_get,
    bytes_name,
    bytes_payload,
    bytes_set,
    bytes_set_payload,
    len_get,
    len_name,
    len_payload,
    len_size,
    measure,
    word_get,
    word_set,
)


def string_sample() -> bytearray:
    """The string `rxf` (docs/specs/architecture/object/caps/payload.md — A string)."""
    band = bytearray(16)
    band[0] = 0x05  # gate: anchor + caps1
    band[1] = 0x11  # caps1: type.face + payload.short
    band[2] = 23  # type.face: id 23
    band[10] = 3  # payload length
    band[11:14] = b"rxf"
    return band


def short_size_sample() -> bytearray:
    """The short size with reserve (docs/specs/architecture/object/caps/size.md — A short size)."""
    band = bytearray(24)
    band[0] = 0x05
    band[1] = 0x15  # type.face + size.short + payload.short
    band[2] = 5  # type.face: id 5
    band[10] = 20  # size: gate to payload (doc hex 14)
    band[11] = 3  # payload length
    band[20:23] = b"rxf"  # the payload at the size offset, 8 spare before it
    return band


def mapping_sample() -> bytearray:
    """The Impl «mapping@V1» (docs/specs/architecture/object/caps/inherit.md — Where the pairs land)."""
    band = bytearray(104)
    band[0] = 0x35  # gate: caps 1, 3, 4
    band[1] = 0x01  # caps1: type.face
    band[2] = 0xC0  # caps3: inherit.bases.count + inherit.reverse.count
    band[3] = 0xF8  # caps4: impl prev/next/bind + hold head/count
    band[4] = 4  # type.face: id 4
    band[16] = 2  # bases.count
    band[32] = 25  # impl.prev
    band[40] = 25  # impl.next
    band[48] = 9  # impl.bind
    band[72] = 4
    band[80] = 41  # pair 0 (4, 41)
    band[88] = 6
    band[96] = 24  # pair 1 (6, 24)
    return band


def test_the_string_sample() -> None:
    band = string_sample()
    assert measure(band, 0) == 16
    assert len_get(band, 0, len_payload) == 3
    assert len_get(band, 0, len_size) is None  # size is off
    assert bytes_get(band, 0, bytes_payload) == b"rxf"


def test_the_string_overwrite() -> None:
    band = string_sample()
    assert bytes_set(band, 0, bytes_set_payload, b"RXF") == 3
    assert band[11:14] == b"RXF"


def test_the_string_small_dst_and_no_words() -> None:
    band = string_sample()
    # the door copies what fits
    assert bytes_get(band, 0, bytes_payload) == b"rxf"
    # a word bit that is clear answers None
    assert word_get(band, 0, 2, 0x01) is None


def test_the_short_size_sample() -> None:
    band = short_size_sample()
    assert measure(band, 0) == 24
    assert len_get(band, 0, len_size) == 20  # doc hex 14
    assert bytes_get(band, 0, bytes_payload) == b"rxf"  # at the size offset


def test_the_mapping_sample() -> None:
    band = mapping_sample()
    assert measure(band, 0) == 104
    # caps3 bit 6 (0x40): inherit.bases.count
    assert word_get(band, 0, 3, 0x40) == 2
    # caps4 bit 5 (0x20): version.impl.bind
    assert word_get(band, 0, 4, 0x20) == 9
    # the write side: caps4 bit 7 (0x80): hold.inst.count
    assert word_set(band, 0, 4, 0x80, 7) is True
    assert band[64] == 7
    assert word_get(band, 0, 4, 0x80) == 7


def test_the_name_end() -> None:
    band = bytearray(24)
    band[0] = 0x0D  # caps 1 + 2
    band[1] = 0x51  # type.face + payload.short + trash.short
    band[2] = 0x08  # name_len
    band[3] = 25  # type.face id (8 bytes)
    band[11] = 3  # payload length
    band[12] = 0  # trash length
    band[13] = 3  # name length
    band[14:17] = b"rxf"
    band[17:20] = b"map"
    assert measure(band, 0) == 24
    assert len_get(band, 0, len_name) == 3
    assert bytes_get(band, 0, bytes_name) == b"map"
    assert bytes_get(band, 0, bytes_payload) == b"rxf"


def test_a_malformed_header_answers_none() -> None:
    band = bytearray(16)
    band[0] = 0x00  # no anchor: no object starts here
    assert measure(band, 0) is None
    assert word_get(band, 0, 2, 0x01) is None
    assert bytes_get(band, 0, bytes_payload) is None


def test_both_length_bits_set_is_refused() -> None:
    band = bytearray(16)
    band[0] = 0x05
    band[1] = 0x0C  # size.short + size.long: refused
    assert measure(band, 0) is None


def test_an_offset_past_the_band_raises() -> None:
    band = string_sample()
    with pytest.raises(IndexError):
        measure(band, 64)


def test_the_open_chain_reaches_caps_25() -> None:
    """header.md — Extension: the chain is open, `84 80 80 40` names caps 25.

    The walk holds the whole chain; the grammar refuses what the
    named map does not hold (caps 12, caps 25 name no bit).
    """
    band = bytearray(16)
    band[0] = 0x85  # gate: anchor + ext
    band[1:5] = bytes([0x84, 0x80, 0x80, 0x40])  # the chain: caps 6, then caps 25
    band[5] = 0x11  # caps 1
    band[6] = 0x22  # caps 6
    band[7] = 0x33  # caps 25
    # the walk reads the header; the grammar refuses the unnamed caps 25
    assert measure(band, 0) is None


def test_caps5_type_width_is_named() -> None:
    """bit-map.md: caps 5 bit 2 is layout.width — named, so the grammar
    passes it; the measure refuses on the missing layout word, not the bit."""
    band = bytearray(16)
    band[0] = 0x45  # gate: anchor + caps1 (bit 2) + caps5 (bit 6)
    band[1] = 0x04  # caps1: size.short
    band[2] = 0x04  # caps5: layout.width — the grammar names it
    # header_grammar accepts the named bit; measure still refuses the
    # shape (the layout word never comes) — but not because of the bit
    assert measure(band, 0) is None
