"""flow.lower/flow.print — the FULL TOUR (round 17): every construct
echo.rx names lowers, runs and prints — the COMPLETE
docs/samples/echo.rx, no driver cuts.

ROUND 17 GREW THE SUBSET (lower.h's laws): the class block (the
markers const/static/weak, the field defaults, the nested class
Stats, the methods swap/handle with the nested def span), the
template instantiation (Option<Packet> — same arguments, same
object; lower lays the instantiated Face), the constructor call
(Packet(src, dst, 0, direction) — the instance-as-defaults +
run-time field.sets), the copy builtin (copy(p) — the shallow
copy), the method call (self.swap(p) — the argv bind carries
self), the none literal (the empty Option), and the expression
statement. The net.slip note retired: the round-17 sample carries
no slip line; the door still refuses an unresolved import.

THE PROOFS: the tour lowers onto the band; the class lays its
layout words + the catalog pin; handle() RUNS on a made Echo
instance (a Stats instance spliced into the stats field) through
the operator doors and the live bind; make builds the Packet
through the ctor; duplicate answers the same reference;
checksum's while loop answers the Fletcher-16 value; flags_of's
elif chain answers per branch; length_of refuses TooLong past the
MTU; hop's tail recursion answers seen=10 — ALL WITHOUT
answer_for (the operators resolve through the alias table, the
calls through the live bind). The print mirror prints the whole
tour back, the printed text re-lowers, and the printer is
idempotent on its own output.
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
PARSE_BLOCKS = (HERE.parent / "docs" / "samples" / "parse_blocks.rx").read_bytes()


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
    """Round 17's honest cut: the constructs the subset still
    refuses — the unresolved import (the net.slip law: the import
    IS the version requirement) and the unknown statement. Class,
    templates, the constructor call and the copy all LOWER now
    (their proofs ride the round 17 tests below)."""
    cases = [
        (b"from pymergetic.rxf.net.slip import slip\n", 8),  # NAME (the slip law)
        (
            b"from pymergetic.rxf.types.uint import u32\ndef f(u32 p) recursion none:\n    frobnicate p\n    return p\n",
            9,
        ),  # SYNTAX (two operands, no operator — the expression grammar refuses)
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
    impl1 = 0
    impl2 = 0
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
    assert impl1 and impl2, "the tour band holds the enum Face dir"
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


# ======================================================================
# ROUND 17 — templates, class, strings: the FULL tour, no driver cuts
# ======================================================================


def _lower_text(text: bytes) -> tuple[bytearray, int, dict]:
    """A fresh band + the lowered text; answers (band, module id, made)."""
    band, frontier, module_id, _ = build_lower_band()
    made = lower(band, frontier, module_id, text)
    assert made is not None, "the door answers"
    assert made["refuse"] == 0, f"the text lowers — refuse word {made['refuse']}"
    assert made["nobjects"] > 0
    return band, module_id, made


def _face_of(band: bytearray, mid: int, name: bytes) -> tuple[int, int]:
    """The module child Face by name; answers (Face id, Impl id)."""
    moff = lookup(band, mid)
    cur = word_get(band, moff, 3, C3_BAG_HEAD)
    for _ in range(word_get(band, moff, 3, C3_BAG_COUNT)):
        coff = lookup(band, cur)
        if bytes_get(band, coff, bytes_name) == name:
            return cur, word_get(band, coff, 4, C4_FACE_CURRENT)
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    raise AssertionError(f"the {name.decode()} Face hangs under the module")


def _impl_bag(band: bytearray, impl_id: int) -> tuple[dict[bytes, int], dict[bytes, int]]:
    """The Impl's bag: (the named children, the Face children —
    the entries carrying version.face.current: the nested classes
    and the methods). The field objects share names with Faces
    (the `stats` field and the `stats` Face): the Face table names
    the ones with a current word."""
    ioff = lookup(band, impl_id)
    out: dict[bytes, int] = {}
    faces: dict[bytes, int] = {}
    cur = word_get(band, ioff, 3, C3_BAG_HEAD)
    for _ in range(word_get(band, ioff, 3, C3_BAG_COUNT)):
        coff = lookup(band, cur)
        nm = bytes_get(band, coff, bytes_name)
        if nm:
            out.setdefault(nm, cur)
            current = word_get(band, coff, 4, C4_FACE_CURRENT)
            if current is not None:
                faces.setdefault(nm, current)
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    return out, faces


def _field_offsets(band: bytearray, impl_id: int) -> dict[bytes, int]:
    """The type Impl's field objects: name -> layout.offset."""
    ioff = lookup(band, impl_id)
    out: dict[bytes, int] = {}
    cur = word_get(band, ioff, 3, C3_BAG_HEAD)
    for _ in range(word_get(band, ioff, 3, C3_BAG_COUNT)):
        coff = lookup(band, cur)
        nm = bytes_get(band, coff, bytes_name)
        offv = word_get(band, coff, 5, 0x10)  # C5_LAYOUT_OFFSET
        if nm and offv is not None:
            out[nm] = offv
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    return out


def _class_defaults(band: bytearray, impl_id: int) -> dict[bytes, int]:
    """The class frame's default.<field> objects: field name -> word."""
    ioff = lookup(band, impl_id)
    out: dict[bytes, int] = {}
    cur = word_get(band, ioff, 3, C3_BAG_HEAD)
    for _ in range(word_get(band, ioff, 3, C3_BAG_COUNT)):
        coff = lookup(band, cur)
        nm = bytes_get(band, coff, bytes_name)
        if nm and nm.startswith(b"default."):
            off = _payload_off_of(band, coff)
            out[nm[8:]] = int.from_bytes(band[coff + off : coff + off + 8], "little")
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    return out


def _lay_instance(band: bytearray, frontier: int, impl_id: int, patch: dict[int, bytes] | None = None) -> tuple[int, int]:
    """An instance WITH the class defaults (the constructor-as-make law):
    the payload is the type's layout.width bytes, the defaults at the
    field offsets; answers (id, frontier)."""
    from pymergetic.rxf.intrinsic.core import make as core_make
    from pymergetic.rxf.intrinsic.index import mint

    ioff = lookup(band, impl_id)
    width = word_get(band, ioff, 5, 0x04)  # C5_LAYOUT_WIDTH
    payload = bytearray(width)
    for fname, offv in _field_offsets(band, impl_id).items():
        d = _class_defaults(band, impl_id).get(fname)
        if d is not None:
            payload[offv : offv + 8] = d.to_bytes(8, "little")
    if patch:
        for off, w in patch.items():
            payload[off : off + len(w)] = w
    oid = mint(band)
    obj = core_make({"words": [(2, 0x01, oid)], "payload": bytes(payload)})
    _, frontier = band_write(band, frontier, obj)
    assert setup(band, frontier, 0x40000000), "the save names the instance"
    return oid, frontier


def test_the_full_tour_lowers_without_cuts() -> None:
    """ROUND 17'S LAW: the FULL docs/samples/echo.rx — every line,
    no driver cuts — lowers: the Option import (the templates tree
    resolves), the class Echo block (the fields with markers and
    defaults, the nested class Stats, the methods swap/handle with
    the nested def span), make (the constructor call) and
    duplicate (the copy builtin). The band-lays-it law: the tour
    band carries the templates stub Faces the seed's templates
    tree will ship; the class catalog Face pymergetic.rxf.types.class
    rides the same wiring."""
    band, module_id, made = _lower_text(TOUR)
    assert made["nobjects"] >= 80, "the full tour lays the whole family"

    # the class Face `echo` hangs under the module with its Impl
    _echo_face, echo_impl = _face_of(band, module_id, b"echo")
    bag, bag_faces = _impl_bag(band, echo_impl)
    for name in (b"created", b"WINDOW", b"count", b"last", b"stats", b"swap", b"handle"):
        assert name in bag, f"the class carries {name.decode()}"
    assert b"stats" in bag_faces, "the nested Stats Face hangs under the class Impl"
    # the class frame's defaults (the constructor-as-make data)
    defaults = _class_defaults(band, echo_impl)
    assert defaults[b"WINDOW"] == 8, "the WINDOW default rides the class frame"
    # the field markers: WINDOW is const (1), created is static (2)
    ioff = lookup(band, echo_impl)
    cur = word_get(band, ioff, 3, C3_BAG_HEAD)
    markers: dict[bytes, int] = {}
    for _ in range(word_get(band, ioff, 3, C3_BAG_COUNT)):
        coff = lookup(band, cur)
        nm = bytes_get(band, coff, bytes_name)
        mk = word_get(band, coff, 5, 0x80)  # C5_LAYOUT_MARKER
        if nm and mk is not None:
            markers[nm] = mk
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    assert markers[b"WINDOW"] == 1, "the WINDOW field carries the const marker"
    assert markers[b"created"] == 2, "the created field carries the static marker"


def test_option_template_instantiates_once() -> None:
    """THE TEMPLATE LAW (language.md — the template doors): the
    instantiated type is a Face+Impl named by the argument types
    (option<packet>); the SECOND use finds the SAME object — same
    arguments, same object. echo.rx names Option<Packet> twice (the
    `last` field and handle's return type): one Face lays."""
    band, module_id, _made = _lower_text(TOUR)
    # the instantiated Face hangs under the module (lower laid it)
    _option_face, option_impl = _face_of(band, module_id, b"option<packet>")
    # the Impl carries the parameter reference: layout.ref.face = packet's Face
    packet_face, _packet_impl = _face_of(band, module_id, b"packet")
    ooff = lookup(band, option_impl)
    assert word_get(band, ooff, 5, 0x20) == packet_face, (
        "the instantiated type's Impl carries the parameter Face reference"
    )
    # the module bag holds exactly ONE option<packet> child
    moff = lookup(band, module_id)
    seen = 0
    cur = word_get(band, moff, 3, C3_BAG_HEAD)
    for _ in range(word_get(band, moff, 3, C3_BAG_COUNT)):
        coff = lookup(band, cur)
        if bytes_get(band, coff, bytes_name) == b"option<packet>":
            seen += 1
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    assert seen == 1, "same arguments, same object — the second use finds the first"


def test_handle_runs_on_a_made_echo_instance() -> None:
    """THE HEART PROOF: handle() runs on a made Echo instance with
    a Packet — the full body through the operator doors and the
    live bind: the nested def span answers, the double member
    paths update the stats, the WINDOW guard reads the class
    default, the enum branch compares the member's word, the
    method call self.swap(p) rides the argv bind, and the fields
    land (count, last). Pure band — answer_for None."""
    band, module_id, made = _lower_text(TOUR)
    frontier = made["frontier"]

    _echo_face, echo_impl = _face_of(band, module_id, b"echo")
    _bag, bag_faces = _impl_bag(band, echo_impl)
    # the nested Stats Face hangs under the class Impl (the tree law)
    stats_impl = bag_faces[b"stats"]
    handle_impl = bag_faces[b"handle"]

    # the instances: Stats (with defaults), Echo (with defaults + stats)
    stats_id, frontier = _lay_instance(band, frontier, stats_impl)
    offs = _field_offsets(band, echo_impl)
    echo_id, frontier = _lay_instance(
        band, frontier, echo_impl, patch={offs[b"stats"]: stats_id.to_bytes(8, "little")}
    )
    # a Packet (upstream — the enum branch takes the swap)
    pkt_id, frontier = _lay_packet(band, frontier, 5, 9, 100, direction=1)

    frames = _frame_ids(band, handle_impl)
    _set_word(band, frames[b"self"], echo_id)
    _set_word(band, frames[b"p"], pkt_id)

    ran = run_of(band, handle_impl, None, 8000, arch_x86_64)
    assert ran is not None and ran["ended"], "handle runs to the return"
    assert ran["last_word"] == pkt_id, "handle returns the packet (the id word)"

    # the stats: seen 1, span_total 4 (through the double member path + span)
    soff = lookup(band, stats_id)
    sat = soff + _payload_off_of(band, soff)
    soffs = _field_offsets(band, stats_impl)
    assert int.from_bytes(band[sat + soffs[b"seen"] : sat + soffs[b"seen"] + 4], "little") == 1
    assert int.from_bytes(
        band[sat + soffs[b"span_total"] : sat + soffs[b"span_total"] + 4], "little"
    ) == 9 - 5

    # the echo: count 1, last = the packet (through the method call + sets)
    eoff = lookup(band, echo_id)
    eat = eoff + _payload_off_of(band, eoff)
    assert int.from_bytes(band[eat + offs[b"count"] : eat + offs[b"count"] + 4], "little") == 1
    assert (
        int.from_bytes(band[eat + offs[b"last"] : eat + offs[b"last"] + 8], "little")
        == pkt_id
    )

    # the swap happened through self.swap(p) — the argv bind carried self
    poff = lookup(band, pkt_id)
    pat = poff + _payload_off_of(band, poff)
    assert int.from_bytes(band[pat : pat + 4], "little") == 9, "src took dst's word"
    assert int.from_bytes(band[pat + 4 : pat + 8], "little") == 5, "dst took src's word"

    # the guard branch: an empty packet answers the none word
    band2, module_id2, made2 = _lower_text(TOUR)
    frontier2 = made2["frontier"]
    _echo_face2, echo_impl2 = _face_of(band2, module_id2, b"echo")
    _bag2, bag_faces2 = _impl_bag(band2, echo_impl2)
    stats_impl2 = bag_faces2[b"stats"]
    handle_impl2 = bag_faces2[b"handle"]
    stats_id2, frontier2 = _lay_instance(band2, frontier2, stats_impl2)
    offs2 = _field_offsets(band2, echo_impl2)
    echo_id2, frontier2 = _lay_instance(
        band2, frontier2, echo_impl2, patch={offs2[b"stats"]: stats_id2.to_bytes(8, "little")}
    )
    pkt_id2, frontier2 = _lay_packet(band2, frontier2, 1, 2, 0, direction=0)
    frames2 = _frame_ids(band2, handle_impl2)
    _set_word(band2, frames2[b"self"], echo_id2)
    _set_word(band2, frames2[b"p"], pkt_id2)
    ran2 = run_of(band2, handle_impl2, None, 8000, arch_x86_64)
    assert ran2 is not None and ran2["ended"], "the empty packet's run returns"
    # the none value object's word answers — the run returned none
    moff2 = lookup(band2, module_id2)
    cur = word_get(band2, moff2, 3, C3_BAG_HEAD)
    none_obj = None
    for _ in range(word_get(band2, moff2, 3, C3_BAG_COUNT)):
        coff = lookup(band2, cur)
        if bytes_get(band2, coff, bytes_name) == b"none":
            none_obj = cur
            break
        cur = word_get(band2, coff, 3, C3_ITEM_NEXT)
    assert none_obj is not None, "the none value object hangs under the module"
    assert ran2["last_word"] == _word_of(band2, none_obj), "the empty packet answers none"


def test_make_and_duplicate_run() -> None:
    """THE CONSTRUCTOR-AS-MAKE LAW: make(src, dst, direction)
    builds the Packet through the constructor call — the instance
    object (the type defaults) + the field.set steps (the args
    write the fields at run time); duplicate(p) answers the same
    reference (the copy builtin — value.copy, the shallow copy:
    the words copied, the refs shared)."""
    band, module_id, made = _lower_text(TOUR)
    frontier = made["frontier"]

    # make(111, 222, 1): the made packet carries the args
    impl, _ = _find_def(band, module_id, b"make")
    frames = _frame_ids(band, impl)
    _set_word(band, frames[b"src"], 111)
    _set_word(band, frames[b"dst"], 222)
    _set_word(band, frames[b"direction"], 1)
    ran = run_of(band, impl, None, 500, arch_x86_64)
    assert ran is not None and ran["ended"], "make runs"
    pid = ran["last_word"]
    off = lookup(band, pid)
    at = off + _payload_off_of(band, off)
    assert int.from_bytes(band[at : at + 4], "little") == 111, "the ctor wrote src"
    assert int.from_bytes(band[at + 4 : at + 8], "little") == 222, "the ctor wrote dst"
    assert int.from_bytes(band[at + 8 : at + 10], "little") == 0, "the length keeps its default"
    assert band[at + 10] == 1, "the ctor wrote direction"

    # duplicate(p): the shallow copy answers the same reference
    impl2, _ = _find_def(band, module_id, b"duplicate")
    frames2 = _frame_ids(band, impl2)
    pkt_id, frontier = _lay_packet(band, frontier, 5, 9, 100)
    _set_word(band, frames2[b"p"], pkt_id)
    ran2 = run_of(band, impl2, None, 500, arch_x86_64)
    assert ran2 is not None and ran2["ended"], "duplicate runs"
    assert ran2["last_word"] == pkt_id, "the copy answers the same reference"


def test_parse_blocks_lowers_the_list_template() -> None:
    """THE SECOND SAMPLE: docs/samples/parse_blocks.rx — a sketch
    (its own docstring says so). The full text refuses (the
    sketch's own constructs — the for loop — are outside the
    subset; the PARSE walks before the BUILD, so the syntax word
    answers first); the sample minus the sketch lines lowers:
    the class Record and the List<Record> template instantiation
    (the same template law). The Belt import REFUSES with the
    name word when it rides alone — the band's tree carries no
    belt (the honest sketch law: the import IS the version
    requirement; belt is a proposal)."""
    # the Belt import alone refuses with the NAME word
    band, frontier, module_id, _ = build_lower_band()
    made = lower(band, frontier, module_id, b"from pymergetic.rxf.templates import Belt\n")
    assert made is not None
    assert made["refuse"] == 8, "the Belt import refuses — the band holds no belt"

    # the full sample refuses (the sketch's for loop — the parse
    # walks all lines before any build; the syntax word answers)
    band, frontier, module_id, _ = build_lower_band()
    made = lower(band, frontier, module_id, PARSE_BLOCKS)
    assert made is not None
    assert made["refuse"] == 9, "the sketch's for loop refuses at the parse"

    # the sample minus the sketch lines lowers: the class + the
    # list template (the sketch's own constructs stay out — the
    # for loop, the .map chain, the belt, the whole sketch defs;
    # the constructor call on a TEMPLATE spelling List<Record>()
    # is outside the grammar this round — the honest cut,
    # documented in lower.h)
    text = PARSE_BLOCKS.decode()
    lines = []
    for ln in text.split("\n"):
        if ln.startswith("from pymergetic.rxf.templates import Belt"):
            continue
        if ln.startswith(("def ",)):
            break  # the sketch's defs stay out wholesale
        lines.append(ln)
    stripped = "\n".join(lines)
    band2, module_id2, _made2 = _lower_text(stripped.encode())
    record_face, _ = _face_of(band2, module_id2, b"record")
    # the template law proves through one honest def head whose
    # PARAM names List<Record> — the instantiation lays (the
    # return spelling alone is presentation, never pinned)
    text2 = (
        stripped
        + "\ndef u32 parse_block(List<Record> rec, List<u8> block) recursion none:\n    return 0\n"
    )
    band3, module_id3, _made3 = _lower_text(text2.encode())
    list_face, list_impl = _face_of(band3, module_id3, b"list<record>")
    assert list_face is not None, "the List<Record> instantiation lays"
    # the parameter reference: list<record>'s Impl names record's Face
    loff = lookup(band3, list_impl)
    assert word_get(band3, loff, 5, 0x20) == record_face, (
        "the list instantiation carries the parameter Face reference"
    )
    # the second instantiation of the same spelling finds the first
    band4, module_id4, _made4 = _lower_text((text2 + "\ndef u32 again(List<Record> rec) recursion none:\n    return 1\n").encode())
    moff4 = lookup(band4, module_id4)
    seen = 0
    cur = word_get(band4, moff4, 3, C3_BAG_HEAD)
    for _ in range(word_get(band4, moff4, 3, C3_BAG_COUNT)):
        coff = lookup(band4, cur)
        if bytes_get(band4, coff, bytes_name) == b"list<record>":
            seen += 1
        cur = word_get(band4, coff, 3, C3_ITEM_NEXT)
    assert seen == 1, "same arguments, same object — the second def finds the first"


def test_the_full_tour_prints_relowers_and_stays_idempotent() -> None:
    """ROUND 17'S PRINT LAW on the FULL text: the print door prints
    the whole tour (the class block with markers/defaults/nested
    class/methods, the nested def inside handle, the ctor call, the
    copy builtin, the enum member path), the printed text RE-LOWERS,
    and the printer is idempotent on its own output (byte for byte).
    The same-STREAMS law stays pinned on the stripped tour (the
    round-16 tests): the full tour's canonical text re-spells the
    compound folds (`+=` as `= x + 1`), the mint order of the
    fold temps shifts — the honest delta this round documents."""
    band, module_id, _made = _lower_text(TOUR)
    printed = fprint(band, module_id)
    assert printed is not None and printed["refuse"] == 0, "the full tour prints"
    text = printed["text"].decode()

    # the canonical spellings the round 17 constructs demand
    assert "class Echo:" in text
    assert "static u32 created = 0" in text, "the static marker + default"
    assert "const u16 WINDOW = 8" in text, "the const marker + default"
    assert "Option<Packet> last = none" in text, "the template field + the none default"
    assert "class Stats:" in text, "the nested class block"
    assert "weak Echo owner" in text, "the weak marker"
    assert "def swap(Echo self, Packet p)" in text, "the method head inside the class"
    assert "def span(Packet q)" in text, "the nested def inside handle"
    assert "Packet p = Packet(src, dst, 0, direction)" in text, "the ctor call"
    assert "return p" in text, "the ctor's local reads back"
    assert "Dir.upstream" in text, "the enum member path keeps its base"
    assert "return none" in text, "the none value spells none"

    # the printed text re-lowers
    band2, module_id2, made2 = _lower_text(printed["text"])
    assert made2["nobjects"] >= 170, "the re-lowered tour lays the family"

    # the printer is idempotent on its own output
    printed2 = fprint(band2, module_id2)
    assert printed2 is not None and printed2["refuse"] == 0
    assert printed2["text"] == printed["text"], "print(lower(print(O))) == print(O) as text"


def test_the_seed_band_carries_the_op_doors() -> None:
    """WORK ITEM D's PAYOFF (plan.md's round-15 note retired): the
    op doors sit in the SEED tree — pymergetic.rxf.intrinsic.op
    with the 16 door Faces, their Impls and their binaries. The
    proof: the seed band resolves every door path through find,
    and the tour's operator slots resolve against THE SEED ITSELF
    (a band carrying only the seed tree + the lowering module —
    no test-wired op cluster: the doors answer from the shipped
    seed)."""
    from pymergetic.rxf.intrinsic.band import save as band_save
    from pymergetic.rxf.intrinsic.band import write as band_write
    from pymergetic.rxf.intrinsic.core import find as core_find
    from pymergetic.rxf.intrinsic.core import make as core_make
    from pymergetic.rxf.intrinsic.core import word_get
    from pymergetic.rxf.intrinsic.index import mint
    from tests.test_rxf_seed_band import build_seed

    band, _offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb)) is True
    for door in (
        b"pymergetic.rxf.intrinsic.op",
        b"pymergetic.rxf.intrinsic.op.word_add",
        b"pymergetic.rxf.intrinsic.op.word_gt",
        b"pymergetic.rxf.intrinsic.op.field_get",
        b"pymergetic.rxf.intrinsic.op.field_set",
        b"pymergetic.rxf.intrinsic.op.value_copy",
    ):
        off = core_find(bb, door)
        assert off is not None, f"{door.decode()} resolves through the seed tree"

    # THE LOWERING AGAINST THE SEED: a module node at the frozen
    # frontier, the full tour lowers — the alias pairs resolve
    # through the SEED's op doors (the round-15 hand wiring is
    # GONE from this band). The freeze is band_save (the pairs
    # law); setup's compile half is not this test's door. The
    # TEMPLATES STUB rides the test band (the band-lays-it law —
    # the brief's honest cut: the seed ships the op doors this
    # round; the genesis's templates tree is the selfhost's
    # wiring): pymergetic.rxf.templates with the option Face.
    from pymergetic.rxf.intrinsic.core import find as cfind

    bb.extend(b"\x00" * (4 * 1024 * 1024))
    frontier = word_get(bb, 0, 6, 0x08)  # world.size: where the save froze
    rxf_off = cfind(bb, b"pymergetic.rxf")
    rxf_id = word_get(bb, rxf_off, 2, 0x01)
    rxf_count = word_get(bb, rxf_off, 3, 0x02)

    def lay_node(nid: int, name: bytes, parent: int, bag_head: int, impl: int = 0) -> int:
        nonlocal frontier
        words = [
            (2, 0x01, nid),
            (3, 0x04, nid),
            (3, 0x08, nid),
            (3, 0x10, parent),
            (3, 0x01, bag_head),
            (3, 0x02, 1 if bag_head else 0),
        ]
        if impl:
            words += [(4, 0x01, impl), (4, 0x02, 1), (4, 0x04, impl)]
        node = core_make({"words": words, "name": name})
        off, frontier = band_write(bb, frontier, node)
        return off

    templates_id = mint(bb)
    option_impl = mint(bb)
    option_id = mint(bb)
    templates_off = lay_node(templates_id, b"templates", rxf_id, option_id)
    lay_node(option_id, b"option", templates_id, 0, option_impl)
    impl_words = [
        (2, 0x01, option_impl),
        (3, 0x10, option_id),
        (3, 0x40, 0),
        (3, 0x80, 0),
        (4, 0x08, option_impl),
        (4, 0x10, option_impl),
        (4, 0x20, option_id),
    ]
    impl_obj = core_make({"words": impl_words})
    _, frontier = band_write(bb, frontier, impl_obj)
    # the rings: templates splices into rxf's ITEM RING (the
    # circular list of rxf's children — head.prev names the last
    # child); the templates ring holds option
    from pymergetic.rxf.intrinsic.core import word_set

    head_child = word_get(bb, rxf_off, 3, 0x01)
    head_off = lookup(bb, head_child)
    last_child = word_get(bb, head_off, 3, 0x04)  # the ring's tail
    last_off2 = lookup(bb, last_child)
    assert word_set(bb, templates_off, 3, 0x04, last_child) is True
    assert word_set(bb, templates_off, 3, 0x08, head_child) is True
    assert word_set(bb, last_off2, 3, 0x08, templates_id) is True
    assert word_set(bb, head_off, 3, 0x04, templates_id) is True
    assert word_set(bb, rxf_off, 3, 0x02, rxf_count + 1) is True

    tour_id = mint(bb)
    obj = core_make(
        {
            "words": [
                (2, 0x01, tour_id),
                (3, 0x04, tour_id),
                (3, 0x08, tour_id),
                (3, 0x10, 0),
                (3, 0x01, 0),
                (3, 0x02, 0),
            ],
            "name": b"tour",
        }
    )
    _, frontier = band_write(bb, frontier, obj)
    assert band_save(bb, frontier), "the save names the tour module"
    made = lower(bb, frontier, tour_id, TOUR)
    assert made is not None, "the door answers"
    assert made["refuse"] == 0, (
        f"the full tour lowers against the SEED band — refuse {made['refuse']}"
    )
    assert made["nobjects"] >= 170, "the family lays against the seed"
    assert band_save(bb, frontier), "the save names the lowered family"


def test_the_block_note_lowers_prints_and_round_trips() -> None:
    """ROUND 17 — THE BLOCK NOTE (the owner's law): `### <first
    line>` opens the block, a lone `###` closes it; ONE note object
    carries the TRIMMED payload (leading/trailing blank lines drop,
    the relative indentation stays as written). The print mirror: the
    canonical form spells the opener, the content verbatim, the
    closer `###`; the printed text re-lowers (the round trip holds on
    the objects) and the printer stays idempotent. Two `##` lines
    stay TWO line notes (the existing law pins it) and a `##` inside
    an open block is CONTENT."""
    text = (
        b'"""Module doc."""\n'
        b"### First line of the block\n"
        b"\n"
        b"content line two\n"
        b"   indented third\n"
        b"\n"
        b"### \n"
        b"## A line note stays a line note\n"
        b"## Second line note\n"
    )
    band, module_id, _made = _lower_text(text)

    # the two note shapes: the block (multi-line payload) + the two
    # line notes — three unnamed payload children beside the doc
    moff = lookup(band, module_id)
    payloads: list[bytes] = []
    cur = word_get(band, moff, 3, C3_BAG_HEAD)
    for _ in range(word_get(band, moff, 3, C3_BAG_COUNT)):
        coff = lookup(band, cur)
        nm = bytes_get(band, coff, bytes_name)
        if not nm:
            payloads.append(_payload_of(band, coff))
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    block = next(p for p in payloads if b"\n" in p)
    lines = [p for p in payloads if b"\n" not in p]
    assert block == b"First line of the block\n\ncontent line two\n   indented third", (
        "the trimmed payload: leading/trailing blanks drop, the indentation stays"
    )
    assert lines == [b"A line note stays a line note", b"Second line note"], (
        "the ## line notes stay line notes"
    )

    # the print mirror: the canonical form
    printed = fprint(band, module_id)
    assert printed is not None and printed["refuse"] == 0
    out = printed["text"].decode()
    assert "### First line of the block\n\ncontent line two\n   indented third\n###" in out, (
        "the block note prints: opener + content verbatim + closer"
    )
    assert "## A line note stays a line note" in out
    assert "## Second line note" in out

    # the round trip: the printed text re-lowers to the same shapes
    band2, module_id2, _made2 = _lower_text(printed["text"])
    moff2 = lookup(band2, module_id2)
    payloads2: list[bytes] = []
    cur = word_get(band2, moff2, 3, C3_BAG_HEAD)
    for _ in range(word_get(band2, moff2, 3, C3_BAG_COUNT)):
        coff = lookup(band2, cur)
        nm = bytes_get(band2, coff, bytes_name)
        if not nm:
            payloads2.append(_payload_of(band2, coff))
        cur = word_get(band2, coff, 3, C3_ITEM_NEXT)
    assert block in payloads2, "the block payload survives the round trip"

    # the printer is idempotent on its own output
    printed2 = fprint(band2, module_id2)
    assert printed2 is not None and printed2["refuse"] == 0
    assert printed2["text"] == printed["text"], "print(lower(print(O))) == print(O) as text"
