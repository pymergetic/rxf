"""Round 10 — the struct shape of the real door bodies.

The grammar the door units actually speak (core/word_set.c,
core/measure.c, run/park.c): a local of a header typedef name
(`pymergetic_rxf_intrinsic_core_layout_t lay;`), member reads
(`lay.total_len`), the address of a struct local as a call
argument (`layout_read(obj, &lay)`), door-type casts
(`(uint64_t)x`) and the bare call statement (`word_write(...);`).

The member-offset decision (parse.c's docstring is the law): the
unit text cannot say where a field sits — that is header
knowledge the compiler never reads (code.md) — so the tree keeps
`slot.field` SYMBOLIC (the MEMBER node names the field, the
member-name table holds the spellings) and the emitter REFUSES
the kind: a unit that reads a member parses but does not compile.
A unit that only passes `&struct_local` to the header helpers
(word_get.c, word_set.c) reads no member and compiles.

The proofs:
- the parse count: more than the 3 of rounds 7-9 parse (the
  metric names which — the tree grows between rounds)
- a member-using unit parses, the MEMBER nodes are countable
- emit refuses a member-using unit (the documented refusal)
- a unit without member reads emits AND RUNS (regression: the
  run/release.c path through the mmap seat)
"""

from __future__ import annotations

import ctypes
import glob
import mmap
from pathlib import Path

from pymergetic.rxf.intrinsic.compiler import arch_x86_64, emit, parse

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
SRC = ROOT / "src" / "pymergetic" / "rxf"

WORD_SET_C = SRC / "intrinsic" / "core" / "word_set.c"
WORD_GET_C = SRC / "intrinsic" / "core" / "word_get.c"
MEASURE_C = SRC / "intrinsic" / "core" / "measure.c"
PARK_C = SRC / "intrinsic" / "run" / "park.c"
RELEASE_C = SRC / "intrinsic" / "run" / "release.c"

# the node kinds the proof reads (the package face names them)
NODE_MEMBER = 22
NODE_CALL = 13
NODE_ADDR = 20

# the door units of the floor: one .c per leaf beside __init__.c
UNITS = sorted(glob.glob(str(SRC / "intrinsic" / "*" / "[a-z]*.c")))


def test_the_parse_count_grew() -> None:
    """Round 10's metric: more than the 3 of rounds 7-9 parse."""
    ok = [u for u in UNITS if parse(Path(u).read_bytes()) is not None]
    names = sorted(Path(u).name for u in ok)
    assert len(ok) > 3, f"the parse count must grow past 3: {names}"
    # the round's door shapes: the word doors and the struct readers
    for want in ("word_set.c", "word_get.c", "measure.c", "park.c", "resume.c"):
        assert want in names, f"{want}: the struct shape must parse"


def test_the_member_reads_parse_symbolically() -> None:
    """A member-using unit parses; the MEMBER nodes name their
    fields through the member-name table (the offset stays
    unknown — the decision)."""
    fn = parse(MEASURE_C.read_bytes())
    assert fn is not None, "core/measure.c: the struct shape must parse"
    kinds = [n["kind"] for n in fn["nodes"]]
    assert kinds.count(NODE_MEMBER) == 1, "measure.c reads lay.total_len once"
    assert fn["members"] == ["total_len"], "the member-name table holds the spelling"

    fn = parse(PARK_C.read_bytes())
    assert fn is not None, "run/park.c: the struct shape must parse"
    kinds = [n["kind"] for n in fn["nodes"]]
    assert kinds.count(NODE_MEMBER) == 2, "park.c reads run.payload_bytes and run.payload_off"
    assert sorted(fn["members"]) == ["payload_bytes", "payload_off"]


def test_the_typedef_local_and_the_bare_call_parse() -> None:
    """The round's grammar pieces on the word doors: a typedef
    local, &struct_local as a call argument, and the bare call
    statement (the answer dropped)."""
    fn = parse(WORD_SET_C.read_bytes())
    assert fn is not None, "core/word_set.c: the word door must parse"
    assert "lay" in fn["locals"], "the typedef declaration allots a local slot"
    assert "place" in fn["locals"]
    kinds = [n["kind"] for n in fn["nodes"]]
    assert kinds.count(NODE_ADDR) >= 3, "the calls take &lay and &place"
    assert kinds.count(NODE_CALL) == 4, "layout_read, word_place, word_write, ptr_add_mut"
    # the bare call statement: STMT_EXPR carries the word_write call
    assert fn["members"] == [], "word_set.c reads no member: it passes &lay to the helpers"


def test_emit_refuses_the_member_reads() -> None:
    """The documented refusal: no offset registered, no bytes —
    a member-using unit parses but does not compile (any arch)."""
    assert parse(MEASURE_C.read_bytes()) is not None
    assert emit(MEASURE_C.read_bytes(), arch_x86_64, lambda *args: 0) is None
    assert emit(PARK_C.read_bytes(), arch_x86_64, lambda *args: 0) is None


def test_the_word_doors_emit() -> None:
    """word_get.c and word_set.c read no member (the helpers do):
    both emit — the typedef local, the &slot arguments and the
    bare call statement lower to real x86_64 bytes."""
    # the typedef local (lay) needs its registered room (round 12c):
    # the layout_t table — the same truth the member tests carry
    types = {"pymergetic_rxf_intrinsic_core_layout_t": 208}
    for unit in (WORD_GET_C, WORD_SET_C):
        code = emit(unit.read_bytes(), arch_x86_64, lambda *args: 0, None, types)
        assert code is not None, f"{unit.name}: the word door must emit"
        assert len(code) > 0


def test_the_release_path_still_emits_and_runs() -> None:
    """The regression: run/release.c — no members, no typedef —
    emits and RUNS on the mmap seat, the bridge answering the
    slot call (round 7's law, unchanged by round 10)."""
    code = emit(RELEASE_C.read_bytes(), arch_x86_64, lambda *args: 0)
    assert code is not None
    assert len(code) > 0

    exec_page = mmap.mmap(-1, 4096, prot=mmap.PROT_READ | mmap.PROT_WRITE | mmap.PROT_EXEC)
    exec_page.write(code)
    addr = ctypes.addressof(ctypes.c_char.from_buffer(exec_page))
    fn = ctypes.cast(addr, ctypes.CFUNCTYPE(ctypes.c_uint64, *(ctypes.c_uint64,) * 4))
    # (band, band_len, run_id, out_off): the bridge answers the
    # lookup slot with 0 — success — so run_off stays 0, the
    # out-parameter write lands, the door answers 0
    out = ctypes.c_uint64(99)
    got = fn(0, 0, 0, ctypes.addressof(out))
    assert got == 0
    assert out.value == 0

    # a failing lookup: the bridge answers nonzero — the door refuses
    failing = emit(RELEASE_C.read_bytes(), arch_x86_64, lambda *args: 1)
    assert failing is not None
    exec_page2 = mmap.mmap(-1, 4096, prot=mmap.PROT_READ | mmap.PROT_WRITE | mmap.PROT_EXEC)
    exec_page2.write(failing)
    addr2 = ctypes.addressof(ctypes.c_char.from_buffer(exec_page2))
    fn2 = ctypes.cast(addr2, ctypes.CFUNCTYPE(ctypes.c_uint64, *(ctypes.c_uint64,) * 4))
    out2 = ctypes.c_uint64(99)
    got2 = fn2(0, 0, 0, ctypes.addressof(out2))
    assert got2 == (2**64 - 1), "the failing lookup answers -1"
