"""flow.print — the print door: band objects back to text (round 14).

THE ROUND-TRIP LAW (language.md — the corrected proof, the owner's
settlement): byte-identical text is NOT the requirement and NOT
the law. Whitespace, blank lines, indentation width are
presentation — like `#` comments and layout. The exactness lives
on the OBJECT side:

1. THE STRONG PROOF — lower(print(O)) == O: the printed text,
   lowered again, lays the SAME objects (same count, kinds, names,
   values, words, step streams — and here the same IDS: the
   lowering is deterministic into the same band state).
2. The text side — print(lower(T)) is the CANONICAL spelling of
   T: equivalent, never byte-identical. Asserted through the
   object mirror: lower(print(lower(T))) == lower(T), plus a
   construct-level check of the printed text.
3. THE PRINTER'S IDEMPOTENCE — print(lower(print(O))) == print(O)
   AS TEXT, byte for byte: the printer versus itself.

The canonical form (print.h): 4-space indents, one blank line
between top-level constructs, the module's bag order. This test
documents the normalization honestly: it compares OBJECTS, and the
printer's own output byte for byte — never the hand-written
sample's bytes.
"""

from __future__ import annotations

import struct
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))  # the test helpers

from test_rxf_lower import SUBSET, _payload_of, _word_of, build_lower_band

from pymergetic.rxf.intrinsic.core import word_get
from pymergetic.rxf.intrinsic.flow import lower
from pymergetic.rxf.intrinsic.flow import print as fprint
from pymergetic.rxf.intrinsic.index import lookup

C2_ME = 0x01
C4_FACE_CURRENT = 0x04
C5_LAYOUT_WIDTH = 0x04
C5_LAYOUT_FIELD_COUNT = 0x08


def _object_fingerprint(band: bytearray, made: dict) -> list:
    """The laid objects' content fingerprint: the construct ids the
    lowering answers plus the struct's layout words and the def's
    stream words — the identity the round trip must hold."""
    fp = [
        made["nobjects"],
        made["doc_id"],
        made["struct_face_id"],
        made["struct_impl_id"],
        made["first_fn_face_id"],
        made["first_fn_impl_id"],
    ]
    # the struct's layout words
    impl_off = lookup(band, made["struct_impl_id"])
    fp.append(word_get(band, impl_off, 5, C5_LAYOUT_WIDTH))
    fp.append(word_get(band, impl_off, 5, C5_LAYOUT_FIELD_COUNT))
    # the first def's stream
    fn_off = lookup(band, made["first_fn_impl_id"])
    stream = _payload_of(band, fn_off)
    fp.extend(struct.unpack(f"<{len(stream) // 8}Q", stream))
    return fp


def test_objects_survive_the_round_trip() -> None:
    """THE STRONG PROOF: O = lower(subset); lower(print(O)) lays
    the same objects — the fingerprint matches (ids included: the
    lowering is deterministic into the same band state)."""
    band, frontier, module_id, _ = build_lower_band()
    o = lower(band, frontier, module_id, SUBSET)
    assert o is not None and o["refuse"] == 0, "the subset lowers"

    printed = fprint(band, module_id)
    assert printed is not None and printed["refuse"] == 0, "the print answers"
    text = printed["text"]

    band2, frontier2, module_id2, _ = build_lower_band()
    o2 = lower(band2, frontier2, module_id2, text)
    assert o2 is not None, "the printed text lowers"
    assert o2["refuse"] == 0, f"the printed text lowers cleanly — {o2['refuse']}"

    fp1 = _object_fingerprint(band, o)
    fp2 = _object_fingerprint(band2, o2)
    assert fp1 == fp2, "lower(print(O)) == O — the objects survive the round trip"


def test_the_object_mirror() -> None:
    """lower(print(lower(T))) == lower(T): the printed text lowers
    back to the SAME objects the original text lowered to (the
    text side's equivalence — through the object mirror)."""
    band, frontier, module_id, _ = build_lower_band()
    t1 = lower(band, frontier, module_id, SUBSET)
    assert t1 is not None and t1["refuse"] == 0

    printed = fprint(band, module_id)
    assert printed["refuse"] == 0

    band2, frontier2, module_id2, _ = build_lower_band()
    t2 = lower(band2, frontier2, module_id2, printed["text"])
    assert t2 is not None and t2["refuse"] == 0

    assert _object_fingerprint(band, t1) == _object_fingerprint(band2, t2), (
        "lower(print(lower(T))) == lower(T)"
    )


def test_the_printer_is_idempotent() -> None:
    """print(lower(print(O))) == print(O) AS TEXT, byte for byte —
    the printer versus itself (the one byte-exact text law)."""
    band, frontier, module_id, _ = build_lower_band()
    o = lower(band, frontier, module_id, SUBSET)
    assert o is not None and o["refuse"] == 0

    printed1 = fprint(band, module_id)
    assert printed1["refuse"] == 0
    text1 = printed1["text"]

    band2, frontier2, module_id2, _ = build_lower_band()
    o2 = lower(band2, frontier2, module_id2, text1)
    assert o2 is not None and o2["refuse"] == 0
    printed2 = fprint(band2, module_id2)
    assert printed2["refuse"] == 0

    assert printed2["text"] == text1, "the printer is idempotent on its own output"


def test_the_printed_text_names_the_constructs() -> None:
    """The construct-level equivalence: the printed text names the
    same module doc, imports, const, struct fields, def signature,
    refuse — the significant lines, never the hand-written bytes
    (the canonical form: 4-space indents, blank lines between the
    top-level constructs)."""
    band, frontier, module_id, _ = build_lower_band()
    o = lower(band, frontier, module_id, SUBSET)
    assert o is not None and o["refuse"] == 0

    printed = fprint(band, module_id)
    assert printed["refuse"] == 0
    text = printed["text"].decode()

    # the module docstring
    assert '"""Echo: bounce a packet back to where it came from."""' in text
    # the imports (the canonical form: one line per name)
    assert "from pymergetic.rxf.types.uint import u16" in text
    assert "from pymergetic.rxf.types.uint import u32" in text
    # the const
    assert "u16 MTU = 1500" in text
    # the const's docstring
    assert '"""Largest payload in bytes."""' in text
    # the note (## — an object)
    assert "## The window check below is the MTU guard" in text
    # the struct + its fields
    assert "struct Packet:" in text
    assert "    u32 src" in text
    assert "    u32 dst" in text
    assert "    u16 length" in text
    # the def heads (the canonical recursion clause prints for both)
    assert "def swap(Packet self) recursion none:" in text
    assert "def length_of(Packet p) recursion none:" in text
    # the statements
    assert "u32 tmp = self.src" in text
    assert "self.src = self.dst" in text
    assert "self.dst = tmp" in text
    assert "if p.length > MTU:" in text
    assert "refuse TooLong" in text
    assert "return p.length" in text
    # the single-hash comments NEVER print (presentation only)
    assert "#" not in text.replace("##", "")


def test_the_stream_still_runs_after_the_round_trip() -> None:
    """The printed text's re-lowered stream RUNS: the swap executes
    through the live bind — the round trip preserves the program,
    not just the shapes."""
    from test_rxf_lower import (
        C5_LAYOUT_OFFSET,
        C5_LAYOUT_REF_FACE,
        SLOT_FIELD_GET,
        SLOT_FIELD_SET,
        SLOT_VALUE_COPY,
        SLOT_WORD_GT,
        _payload_off_of,
    )

    from pymergetic.rxf.intrinsic.band import write as band_write
    from pymergetic.rxf.intrinsic.bootstrap import setup
    from pymergetic.rxf.intrinsic.core import make
    from pymergetic.rxf.intrinsic.flow import run as flow_run
    from pymergetic.rxf.intrinsic.index import mint

    # lower the ORIGINAL, print, lower the print into a fresh band
    band, frontier, module_id, _ = build_lower_band()
    assert lower(band, frontier, module_id, SUBSET) is not None
    printed = fprint(band, module_id)
    assert printed["refuse"] == 0

    band2, frontier2, module_id2, _ = build_lower_band()
    o2 = lower(band2, frontier2, module_id2, printed["text"])
    assert o2 is not None and o2["refuse"] == 0

    # a Packet instance on the second band
    payload = bytearray(16)
    payload[0:4] = (0x11111111).to_bytes(4, "little")
    payload[4:8] = (0x22222222).to_bytes(4, "little")
    payload[8:10] = (100).to_bytes(2, "little")
    pkt_id = mint(band2)
    pkt_obj = make({"words": [(2, C2_ME, pkt_id)], "payload": bytes(payload)})
    _, frontier2 = band_write(band2, o2["frontier"], pkt_obj)
    assert setup(band2, frontier2, 0x40000000), "the save names the instance"

    fn_impl_off = lookup(band2, o2["first_fn_impl_id"])
    stream = _payload_of(band2, fn_impl_off)
    words = list(struct.unpack(f"<{len(stream) // 8}Q", stream))

    # the param binding (a0 of the first call)
    param_id = words[3]
    param_off = lookup(band2, param_id)
    p_at = param_off + _payload_off_of(band2, param_off)
    band2[p_at : p_at + 8] = int(pkt_id).to_bytes(8, "little")

    def answer_for(target, args):
        if target in (SLOT_FIELD_GET, SLOT_FIELD_SET):
            base_id = _word_of(band2, args[0])
            base_off = lookup(band2, base_id)
            fld_off = lookup(band2, args[1])
            f_off = word_get(band2, fld_off, 5, C5_LAYOUT_OFFSET)
            width = 2 if word_get(band2, fld_off, 5, C5_LAYOUT_REF_FACE) == 21 else 4
            at = base_off + _payload_off_of(band2, base_off) + f_off
            if target == SLOT_FIELD_GET:
                return int.from_bytes(band2[at : at + width], "little")
            value = _word_of(band2, args[2])
            band2[at : at + width] = (value & ((1 << (width * 8)) - 1)).to_bytes(width, "little")
            return value
        if target == SLOT_VALUE_COPY:
            return _word_of(band2, args[0])
        if target == SLOT_WORD_GT:
            return 1 if _word_of(band2, args[0]) > _word_of(band2, args[1]) else 0
        raise AssertionError(f"unknown slot {target}")

    ran = flow_run(band2, words, answer_for, 200)
    assert ran is not None and ran["ended"], "the re-lowered stream runs"

    pkt_off = lookup(band2, pkt_id)
    p_base = pkt_off + _payload_off_of(band2, pkt_off)
    src = int.from_bytes(band2[p_base : p_base + 4], "little")
    dst = int.from_bytes(band2[p_base + 4 : p_base + 8], "little")
    assert src == 0x22222222 and dst == 0x11111111, "the round-tripped swap swaps"
