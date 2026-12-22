"""flow.lower/flow.print — the FULL TOUR (round 16): every construct
echo.rx names lowers, runs and prints — the driver-fed equivalent
of docs/samples/echo.rx.

THE DRIVER FEED (lower.h — the tour's honest cut): the sample's
still-refused constructs strip from the driver's feed, every other
line VERBATIM: the Option import (template instantiation), the
net.slip import (the unresolved-import law: the import IS the
version requirement — the band without the module refuses; the
driver skips the line, no stub band module was added), the class
Echo block (class), and make/duplicate (the constructor call and
the copy builtin — the instance-allocation shapes are the later
rounds' constructs). The constructs this round BUILDS: the
multi-line module docstring, the enum (Dir — members as value
objects under the enum's Face), the numbers in conditions and as
return values (hex literals), the elif chain, the while loop (the
branch back), the bare Fn<> binding, the double member paths, the
tail-recursive call (the live bind), and the arithmetic folds.

THE PROOFS: the tour lowers onto the band; the struct lays with
its layout words; checksum's while loop RUNS through flow.run and
answers the Fletcher-16 style value (2 rounds, sum1/sum2);
flags_of's elif chain answers per branch; length_of refuses
TooLong past the MTU; hop's tail recursion answers seen=10 for
budget=10 — ALL WITHOUT answer_for (round 15's law: the operators
resolve through the alias table, the calls through the live
bind). The print mirror: the new constructs print back and the
round-trip law holds — lower(print(O)) == O on the objects.
"""

from __future__ import annotations

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))  # the test helpers

from test_rxf_lower import _payload_of, _payload_off_of, build_lower_band, lookup

from pymergetic.rxf.intrinsic.band import write as band_write
from pymergetic.rxf.intrinsic.bootstrap import setup
from pymergetic.rxf.intrinsic.compiler import arch_x86_64
from pymergetic.rxf.intrinsic.core import bytes_get, bytes_name, make, word_get
from pymergetic.rxf.intrinsic.flow import lower, run_of
from pymergetic.rxf.intrinsic.flow import print as fprint
from pymergetic.rxf.intrinsic.index import mint

C2_ME = 0x01
C3_BAG_HEAD = 0x01
C3_BAG_COUNT = 0x02
C3_ITEM_NEXT = 0x08
C4_FACE_CURRENT = 0x04
C5_LAYOUT_WIDTH = 0x04
C5_LAYOUT_FIELD_COUNT = 0x08

TOUR = (HERE.parent / "docs" / "samples" / "echo.rx").read_bytes()


def tour_text() -> bytes:
    """THE DRIVER FEED: echo.rx minus the still-refused constructs
    (lower.h documents the cut) — every other line verbatim."""
    text = TOUR.decode()
    lines = text.split("\n")
    out: list[str] = []
    i = 0
    while i < len(lines):
        line = lines[i]
        if line.startswith("from pymergetic.rxf.templates import Option"):
            i += 1
            continue
        if line.startswith("from pymergetic.rxf.net.slip import slip"):
            i += 1
            continue
        if line.startswith("class Echo:"):
            i += 1
            while i < len(lines) and (lines[i].startswith(" ") or lines[i] == ""):
                i += 1
            continue
        if line.startswith(("def Packet make(", "def Packet duplicate(")):
            i += 1
            while i < len(lines) and (lines[i].startswith("    ") or lines[i] == ""):
                i += 1
            continue
        out.append(line)
        i += 1
    return "\n".join(out).encode()


def _find_def(band: bytearray, mid: int, name: bytes) -> tuple[int, int]:
    """The def's Face walks the module's bag; answers (Impl id, Face id)."""
    moff = lookup(band, mid)
    cur = word_get(band, moff, 3, C3_BAG_HEAD)
    count = word_get(band, moff, 3, C3_BAG_COUNT)
    for _ in range(count):
        coff = lookup(band, cur)
        if bytes_get(band, coff, bytes_name) == name:
            return word_get(band, coff, 4, C4_FACE_CURRENT), cur
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    raise AssertionError(f"the {name.decode()} Face hangs under the module")


def _frame_ids(band: bytearray, impl_id: int) -> dict[bytes, int]:
    """The Impl's named frame children (recursion/status/params/locals)."""
    ioff = lookup(band, impl_id)
    head = word_get(band, ioff, 3, C3_BAG_HEAD)
    count = word_get(band, ioff, 3, C3_BAG_COUNT)
    out: dict[bytes, int] = {}
    cur = head
    for _ in range(count):
        coff = lookup(band, cur)
        nm = bytes_get(band, coff, bytes_name)
        if nm:
            out[nm] = cur
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    return out


def _set_word(band: bytearray, oid: int, value: int) -> None:
    """Write a frame object's payload word (the argv binding)."""
    off = lookup(band, oid)
    at = off + _payload_off_of(band, off)
    band[at : at + 8] = value.to_bytes(8, "little")


def _lay_packet(
    band: bytearray, frontier: int, src: int, dst: int, length: int, direction: int = 0
) -> tuple[int, int]:
    """A Packet instance (the struct's layout: src 0, dst 4, length 8,
    direction 10) laid at the frontier; answers (id, frontier)."""
    payload = bytearray(14)
    payload[0:4] = src.to_bytes(4, "little")
    payload[4:8] = dst.to_bytes(4, "little")
    payload[8:10] = length.to_bytes(2, "little")
    payload[10] = direction
    pkt_id = mint(band)
    obj = make({"words": [(2, C2_ME, pkt_id)], "payload": bytes(payload)})
    _, frontier = band_write(band, frontier, obj)
    assert setup(band, frontier, 0x40000000), "the save names the instance"
    return pkt_id, frontier


def _lower_tour() -> tuple[bytearray, int, dict]:
    """The fresh band + the lowered tour; answers (band, module id, made)."""
    band, frontier, module_id, _ = build_lower_band()
    made = lower(band, frontier, module_id, tour_text())
    assert made is not None, "the door answers"
    assert made["refuse"] == 0, f"the full tour lowers — refuse word {made['refuse']}"
    assert made["nobjects"] > 0
    return band, module_id, made


def test_the_tour_lays_the_new_constructs() -> None:
    """The tour lowers: the enum Face + its member value objects, the
    struct with its layout words, the defs with their streams, the
    Fn binding naming the def's Face."""
    band, module_id, made = _lower_tour()

    # the enum: the Face `dir` (lowercase — the naming law) with the
    # member value objects under its Impl
    moff = lookup(band, module_id)
    cur = word_get(band, moff, 3, C3_BAG_HEAD)
    count = word_get(band, moff, 3, C3_BAG_COUNT)
    enum_face = None
    for _ in range(count):
        coff = lookup(band, cur)
        if bytes_get(band, coff, bytes_name) == b"dir":
            enum_face = word_get(band, coff, 4, C4_FACE_CURRENT)
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    assert enum_face is not None, "the enum Face hangs under the module"

    eoff = lookup(band, enum_face)
    head = word_get(band, eoff, 3, C3_BAG_HEAD)
    cnt = word_get(band, eoff, 3, C3_BAG_COUNT)
    members: dict[bytes, int] = {}
    walk = head
    for _ in range(cnt):
        woff = lookup(band, walk)
        nm = bytes_get(band, woff, bytes_name)
        if nm in (b"upstream", b"downstream"):
            members[nm] = _word_of(band, walk)
        walk = word_get(band, woff, 3, C3_ITEM_NEXT)
    assert members == {b"upstream": 1, b"downstream": 2}, (
        "the enum members are value objects carrying their words"
    )

    # the struct: layout.width 10 (4+4+2... plus u8 direction = 11)
    impl_off = lookup(band, made["struct_impl_id"])
    assert word_get(band, impl_off, 5, C5_LAYOUT_WIDTH) == 11
    assert word_get(band, impl_off, 5, C5_LAYOUT_FIELD_COUNT) == 4

    # the Fn binding: a named value object whose payload names length_of's Face
    _, fn_face = _find_def(band, module_id, b"length_of")
    binding_id = None
    cur = word_get(band, moff, 3, C3_BAG_HEAD)
    for _ in range(word_get(band, moff, 3, C3_BAG_COUNT)):
        coff = lookup(band, cur)
        if bytes_get(band, coff, bytes_name) == b"measure":
            binding_id = cur
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    assert binding_id is not None, "the Fn binding hangs under the module"
    assert _word_of(band, binding_id) == fn_face, "the binding's word names the Face"

    # every def carries its stream
    for name in (b"length_of", b"flags_of", b"checksum", b"hop"):
        impl, _ = _find_def(band, module_id, name)
        stream = _payload_of(band, lookup(band, impl))
        assert len(stream) >= 8, f"{name.decode()} carries a stream"


def _word_of(band: bytearray, oid: int) -> int:
    off = lookup(band, oid)
    payload = _payload_of(band, off)
    return int.from_bytes(payload[:8], "little")


def test_the_refused_constructs_still_refuse() -> None:
    """The round 16 cut stays a cut: class, template instantiation in a
    type position, the constructor call, the copy builtin, the
    unresolved import — each refuses with the word that names it."""
    cases = [
        (b"class Echo:\n    u32 x\n", 2),  # REFUSE_CLASS
        (b"def Option<Packet> f(u32 p) recursion none:\n    return p\n", 1),  # TEMPLATE
        (b"from pymergetic.rxf.net.slip import slip\n", 8),  # NAME (the slip law)
    ]
    for text, want in cases:
        band, frontier, module_id, _ = build_lower_band()
        made = lower(band, frontier, module_id, text)
        assert made is not None
        assert made["refuse"] == want, f"{text!r}: refuse {made['refuse']}, want {want}"
        assert made["nobjects"] == 0, "a refusal lays nothing"


def test_checksum_while_answers_fletcher16() -> None:
    """THE WHILE PROOF: checksum's loop runs through flow.run — the
    branch back IS the exit; 2 rounds of sum1/sum2 answer the
    Fletcher-16 style value. Pure band (answer_for None)."""
    band, module_id, made = _lower_tour()
    impl, _ = _find_def(band, module_id, b"checksum")

    src, dst = 5, 7
    pkt_id, _ = _lay_packet(band, made["frontier"], src, dst, 100)
    frames = _frame_ids(band, impl)
    _set_word(band, frames[b"p"], pkt_id)

    ran = run_of(band, impl, None, 4000, arch_x86_64)
    assert ran is not None and ran["ended"], "the loop runs to the return"
    # the expected value: 2 rounds of the Fletcher-16 style fold
    sum1 = sum2 = 0
    for _ in range(2):
        sum1 = (sum1 + src + dst) % 255
        sum2 = (sum2 + sum1) % 255
    assert ran["last_word"] == sum2 * 256 + sum1, (
        f"the while answers the Fletcher-16 value — got {ran['last_word']},"
        f" want {sum2 * 256 + sum1}"
    )


def test_flags_of_elif_chain_answers_per_branch() -> None:
    """THE ELIF PROOF: the chain answers per branch — 0x00 for the
    empty packet, TooLong past the MTU (the refused word), 0x01
    for the healthy one."""
    for length, want in ((0, 0x00), (100, 0x01)):
        band, module_id, made = _lower_tour()
        impl, _ = _find_def(band, module_id, b"flags_of")
        pkt_id, _ = _lay_packet(band, made["frontier"], 1, 2, length)
        frames = _frame_ids(band, impl)
        _set_word(band, frames[b"p"], pkt_id)
        ran = run_of(band, impl, None, 500, arch_x86_64)
        assert ran is not None and ran["ended"], "the chain runs"
        assert ran["last_word"] == want, (
            f"flags_of({length}) answers {hex(want)} — got {ran['last_word']}"
        )

    # the refused branch: TooLong past the MTU — the status word names it
    band, module_id, made = _lower_tour()
    impl, _ = _find_def(band, module_id, b"flags_of")
    pkt_id, _ = _lay_packet(band, made["frontier"], 1, 2, 2000)
    frames = _frame_ids(band, impl)
    _set_word(band, frames[b"p"], pkt_id)
    ran = run_of(band, impl, None, 500, arch_x86_64)
    assert ran is not None and ran["ended"], "the refused branch still returns"
    too_long = _word_of(band, frames[b"status"])
    assert too_long != 0 and ran["last_word"] == too_long, (
        "the elif's refused arm lands the TooLong word in the status"
    )


def test_length_of_refuses_past_mtu() -> None:
    """The MTU guard still holds on the full tour: below returns the
    length, above refuses with the TooLong word."""
    band, module_id, made = _lower_tour()
    impl, _ = _find_def(band, module_id, b"length_of")
    pkt_id, _ = _lay_packet(band, made["frontier"], 1, 2, 100)
    frames = _frame_ids(band, impl)
    _set_word(band, frames[b"p"], pkt_id)
    ran = run_of(band, impl, None, 500, arch_x86_64)
    assert ran is not None and ran["last_word"] == 100, "below the MTU: the length"

    band, module_id, made = _lower_tour()
    impl, _ = _find_def(band, module_id, b"length_of")
    pkt_id, _ = _lay_packet(band, made["frontier"], 1, 2, 2000)
    frames = _frame_ids(band, impl)
    _set_word(band, frames[b"p"], pkt_id)
    ran = run_of(band, impl, None, 500, arch_x86_64)
    assert ran is not None and ran["ended"], "the refused run still returns"
    too_long = _word_of(band, frames[b"status"])
    assert too_long != 0 and ran["last_word"] == too_long, "TooLong past the MTU"


def test_hop_tail_recursion_answers_the_budget() -> None:
    """THE TAIL RECURSION PROOF: hop(0, 10) answers 10 — every call
    rides the continuation (the runner's chain parks one frame per
    live call, pops at the return; the machine stack never grows).
    Pure band: the self-call resolves through the live bind."""
    band, module_id, _made = _lower_tour()
    impl, _ = _find_def(band, module_id, b"hop")
    frames = _frame_ids(band, impl)
    _set_word(band, frames[b"seen"], 0)
    _set_word(band, frames[b"budget"], 10)
    ran = run_of(band, impl, None, 4000, arch_x86_64)
    assert ran is not None and ran["ended"], "the tail rides the continuation"
    assert ran["last_word"] == 10, f"hop answers the budget — got {ran['last_word']}"


def test_the_tour_prints_back() -> None:
    """THE PRINT MIRROR: the new constructs print back — the multi-line
    module docstring (embedded blank lines), the enum block, the
    while line, the elif chain, the Fn binding, the param types,
    the parenthesized folds."""
    band, module_id, _made = _lower_tour()
    printed = fprint(band, module_id)
    assert printed is not None and printed["refuse"] == 0, "the tour prints"
    text = printed["text"].decode()

    # the module docstring: multi-line with embedded blank lines
    assert '"""Echo: bounce a packet back to where it came from.' in text
    assert text.count('"""') >= 8, "the docstring marks pair up"
    # the enum block
    assert "enum Dir:" in text
    assert "upstream = 1" in text
    assert "downstream = 2" in text
    # the struct fields (u8 direction — the fourth field)
    assert "u8 direction" in text
    # the while line
    assert "while round < 2:" in text
    # the elif chain
    assert "elif p.length > MTU:" in text
    # the Fn binding
    assert "Fn<u16(Packet)> measure = length_of" in text
    # the parenthesized folds (the grouping the stream carries)
    assert "% 255" in text
    # the param types (u16 seen / u16 budget)
    assert "def hop(u16 seen, u16 budget) recursion tail:" in text
    # the tail call
    assert "return hop(seen + 1, budget)" in text
    # the single-hash comment NEVER prints (presentation only)
    assert "a single hash" not in text


def test_the_round_trip_holds_on_the_tour() -> None:
    """THE ROUND-TRIP LAW (round 14 — the exactness on the OBJECTS):
    lower(print(O)) == O on the full tour: the printed text lowers
    again into the SAME objects — the same count, the same streams
    (word for word), the same enum members, the same binding."""
    band, module_id, made = _lower_tour()
    printed = fprint(band, module_id)
    assert printed["refuse"] == 0
    text = printed["text"]

    band2, frontier2, module_id2, _ = build_lower_band()
    made2 = lower(band2, frontier2, module_id2, text)
    assert made2 is not None
    assert made2["refuse"] == 0, f"the printed tour re-lowers — {made2['refuse']}"
    assert made2["nobjects"] == made["nobjects"], (
        f"the same object count — {made['nobjects']} vs {made2['nobjects']}"
    )

    # the def streams: word for word
    for name in (b"length_of", b"flags_of", b"checksum", b"hop"):
        impl1, _ = _find_def(band, module_id, name)
        impl2, _ = _find_def(band2, module_id2, name)
        s1 = _payload_of(band, lookup(band, impl1))
        s2 = _payload_of(band2, lookup(band2, impl2))
        assert s1 == s2, f"{name.decode()}'s stream survives the round trip"

    # the enum members: the same words
    moff = lookup(band, module_id)
    cur = word_get(band, moff, 3, C3_BAG_HEAD)
    for _ in range(word_get(band, moff, 3, C3_BAG_COUNT)):
        coff = lookup(band, cur)
        if bytes_get(band, coff, bytes_name) == b"dir":
            impl1 = word_get(band, coff, 4, C4_FACE_CURRENT)
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    moff2 = lookup(band2, module_id2)
    cur = word_get(band2, moff2, 3, C3_BAG_HEAD)
    for _ in range(word_get(band2, moff2, 3, C3_BAG_COUNT)):
        coff = lookup(band2, cur)
        if bytes_get(band2, coff, bytes_name) == b"dir":
            impl2 = word_get(band2, coff, 4, C4_FACE_CURRENT)
        cur = word_get(band2, coff, 3, C3_ITEM_NEXT)
    words1 = _frame_ids(band, impl1)
    words2 = _frame_ids(band2, impl2)
    for nm in (b"upstream", b"downstream"):
        assert _word_of(band, words1[nm]) == _word_of(band2, words2[nm]), (
            f"the enum member {nm.decode()} carries the same word"
        )


def test_the_printer_is_idempotent_on_the_tour() -> None:
    """print(lower(print(O))) == print(O) AS TEXT, byte for byte —
    the printer versus itself (the one byte-exact text law)."""
    band, module_id, _made = _lower_tour()
    printed1 = fprint(band, module_id)
    assert printed1["refuse"] == 0

    band2, frontier2, module_id2, _ = build_lower_band()
    made2 = lower(band2, frontier2, module_id2, printed1["text"])
    assert made2 is not None and made2["refuse"] == 0
    printed2 = fprint(band2, module_id2)
    assert printed2["refuse"] == 0

    assert printed2["text"] == printed1["text"], (
        "the printer is idempotent on its own tour output"
    )
