"""Round 19 — THE SELFHOST RUNG 4: the def bodies compose.

The composed translator (round 18's lower.rx + print.rx, the .rx
sources lowered onto the band by the floor C door) grows its def-body
grammar: a def body lowers to STATEMENT RECORDS that match the C
door's def streams for the tour subset — the mints (the frames the C
door mints, in its own order: the reserved pair, the params, then the
locals/temps at first use) and the steps (the stream words, in pc
order, speaking ROLES: mint ordinals, table indexes — ids are
per-band, never baked in a text).

THE PROOFS THIS ROUND PINS:
  A. THE RECORD MATCH: the composed lower's def-head records (the
     frames + the mints) laid through the composed RUN match the C
     door's mint order for the same chapter — the reserved pair
     (ordinals 0/1), the params (2..) with their names, exactly the
     door's frame law.
  B. THE STATEMENT PIECEWORK: parse_stmt — the def-body grammar's
     core def — RUNS composed and lays the C door's field.set shape
     for `st.kind = 7` (CALL 0, target slot 14, argc 3) — the
     statement grammar's records are the door's own.
  C. THE COMPOSED PRINT: print.rx grew the MINT/STEP record kinds
     (R_MINT 12, R_STEP 13) — the def's locals spell back as decl
     lines; both .rx sources lower through the floor door (rung 2
     for the round-19 shapes).
  D. THE COMPOSED ENTRY RUN: the module-level records (the doc, the
     imports, the const, the struct + fields, the def head + frames +
     mints) lay through the composed run; the body statement records
     stall in the runner's dispatch (the c=34 stall, documented in
     language.md's selfhost section as the next rung's fix — the
     composed statement stream through the big module's dispatch
     tree).
  E. THE COMPOSED WRITER: CUT this round (the staging law stands);
     documented in language.md + here.
"""

from __future__ import annotations

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))  # the test helpers

from test_rxf_selfhost18 import (
    CHAPTER,
    LOWER_RX,
    PRINT_RX,
    bind_params,
    build_selfhost_band,
    composed_state,
    find_composed_def,
    node_words,
    record_name,
    walk_records,
)

from pymergetic.rxf.intrinsic.compiler import arch_x86_64
from pymergetic.rxf.intrinsic.core import word_get
from pymergetic.rxf.intrinsic.flow import run_of
from pymergetic.rxf.intrinsic.index import lookup

# the round-19 record kinds (lower.rx's header names them)
R_MINT = 12
R_STEP = 13

# the operator slots (lower.h — the door's own order)
SLOT_FSET = 14
SLOT_COPY = 15


def composed_state_with_scratch(band: bytearray, frontier: int, text: bytes) -> tuple[int, int, int, int]:
    """The composed state + the SCRATCH record bound into st.w12
    (round 19: the statement walk's saved words ride a scratch
    record — the grammar law's price: every while body is
    branch-free, so the walk's locals cannot ride the run's frame).
    ROUND 20: composed_state binds the scratch itself — this wrapper
    keeps the round-19 import surface for the older tests."""
    return composed_state(band, frontier, text)


def test_rung2_the_round19_sources_lower() -> None:
    """RUNG 2 for the round-19 shapes: both .rx sources — the grown
    lower.rx (the def-body grammar: the mints, the steps, the
    statement walkers, the tail-recursive finders) and the grown
    print.rx (the R_MINT/R_STEP kinds, the dispatch halves) — lower
    through the floor C door with refuse 0 (the lowering happens
    INSIDE build_selfhost_band: the round-18 builder lowers both
    sources onto the seed band — rung 2, the last external use).
    The door's own caps grew for its successor (the round-19 room:
    lines 1024->2048, nodes 1024->2048, fields 16->32, symbols
    192->1024, texts 16384->32768, etoks 2048->8192) and the ring
    growth's tail self-loops (the round-19 law: a zero next at a
    non-root table refused the third growth)."""
    band, lo_module, pr_module, _frontier = build_selfhost_band()
    # the builder lowered BOTH sources; prove the round-19 shapes on
    # the band: the translator's family is real (the module bags)
    from pymergetic.rxf.intrinsic.core import bytes_get, bytes_name

    for module_id, source in ((lo_module, b"lower"), (pr_module, b"print")):
        moff = lookup(band, module_id)
        nm = bytes_get(band, moff, bytes_name)
        assert nm == source, f"the {source.decode()} module rides the tree"
    # the translator family is big (the def-body grammar's own defs)
    from pymergetic.rxf.intrinsic.core import word_get

    lower_off = lookup(band, lo_module)
    assert word_get(band, lower_off, 3, 0x02) > 90, "the grown lower's def family"


def test_the_def_head_records_match_the_door() -> None:
    """A. THE RECORD MATCH: the composed run lays the def-head records
    for the chapter's swap — the FRAME records (the reserved pair +
    the params, the round-18 alphabet) and the MINT records (the C
    door's mint order: recursion ordinal 0, status ordinal 1, the
    param ordinal 2 with its name) — the same facts the C door mints
    for the same text (its frame law: recursion, status, the params
    in source order)."""
    band, lo_module, _pr_module, frontier = build_selfhost_band()
    state_id, _head_chunk, head_rec, frontier = composed_state_with_scratch(band, frontier, CHAPTER)
    impl = find_composed_def(band, lo_module, b"lower")
    bind_params(band, impl, {b"st": state_id})
    ran = run_of(band, impl, None, 400_000, arch_x86_64)
    assert ran is None or ran["steps_run"] > 0, "the composed lower runs"

    records = walk_records(band, head_rec)
    # the def record: the head laid
    def_rec = next(w for w in records if w["kind"] == 7)
    assert record_name(def_rec) == b"swap", "the def record names swap"
    # the frames: the reserved pair + the param, the round-18 shapes
    frames = [w for w in records if w["kind"] == 8]
    frame_packed = [w["c"].to_bytes(8, "little").rstrip(b"\x00") for w in frames]
    assert b"recursio" in frame_packed, "the recursion frame's packed name"
    assert b"status" in frame_packed, "the status frame's packed name"
    params = [w for w in frames if w["w2"] == 1]
    assert params and record_name(params[0]) == b"self", "the param frame carries the name + the mark"
    # THE MINT ORDER (the C door's): the reserved pair first (the
    # ordinals 0/1), the params behind (2..), then the body's locals and
    # temps — the door's frame law. ROUND 20: the entry run now walks the
    # def bodies end to end (the c=34 stall retired), so the family carries
    # the WHOLE def's mints — swap's tmp local and its fold temps follow
    # the param in the door's own order. ROUND 22: the chapter's SECOND def
    # lays now too (the post-close guard fixed the head-as-statement walk,
    # the return-type head splits) — the ordinals restart per def; the pin
    # walks the CHAIN ORDER (the record pool's own), the first def's family
    # first: recursion(0), status(1), self(2), tmp(3), the literal temp(4)
    # — the literal-decl fix split the temp the old buggy shape folded into
    # the local's own mint (the old [0..5] pin carried the fold).
    mints = [w for w in records if w["kind"] == R_MINT]
    assert [m["n"] for m in mints[:5]] == [0, 1, 2, 3, 4], "the first def's mints lay in the door's order"
    assert mints[0]["w0"] == 0 and mints[1]["w0"] == 0, "the reserved flavors"
    assert mints[2]["w0"] == 1, "the param flavor"
    assert mints[2]["c"].to_bytes(8, "little").rstrip(b"\x00") == b"self", "the param mint names self"
    assert mints[3]["w0"] == 2 and mints[3]["c"].to_bytes(8, "little").rstrip(b"\x00") == b"tmp", (
        "the local's mint follows the params (the door's frame law)"
    )
    assert mints[4]["w0"] == 3 and mints[4]["w2"] == 0, "the fold temp's mint follows the local"


def test_the_statement_piecework_lays_the_door_shape() -> None:
    """B. THE STATEMENT PIECEWORK: parse_stmt — the def-body grammar's
    core — RUNS composed on a state positioned at one field-write
    line (`st.kind = 7`) and lays the C door's own step shape: the
    CALL kind word 0, the field.set SLOT 14, the argc 3 — the stream
    words the C door emits for the same statement (the argv roles
    ride the records' role kinds: the mint ordinals, the table
    indexes)."""
    band, lo_module, _pr_module, frontier = build_selfhost_band()
    line = b"    st.kind = 7\n"
    state_id, _head_chunk, head_rec, frontier = composed_state_with_scratch(band, frontier, line)
    # pre-read the indent + the first content byte (5 st_bytes)
    impl = find_composed_def(band, lo_module, b"st_byte")
    bind_params(band, impl, {b"st": state_id})
    for _ in range(5):
        ran = run_of(band, impl, None, 5000, arch_x86_64)
        assert ran is not None and ran["ended"], "st_byte runs composed"
    st = node_words(band, state_id)
    assert st["c"] == ord("s"), "the walk starts at the statement's first byte"

    impl = find_composed_def(band, lo_module, b"parse_stmt")
    bind_params(band, impl, {b"st": state_id})
    ran = run_of(band, impl, None, 400_000, arch_x86_64)
    assert ran is not None and ran["ended"], "parse_stmt runs composed"
    assert ran["steps_run"] < 10_000, "the statement walk answers in step budget"

    records = walk_records(band, head_rec)
    steps = sorted([w for w in records if w["kind"] == R_STEP], key=lambda w: w["n"])
    assert len(steps) >= 7, "the field write lays its stream words"
    # the C door's shape for `st.kind = 7`: CALL 0, target 14 (field.set), argc 3
    assert steps[0]["c"] == 0 and steps[0]["w0"] == 0, "the CALL kind word"
    assert steps[1]["c"] == SLOT_FSET and steps[1]["w0"] == 0, "the field.set slot target"
    assert steps[2]["c"] == 3 and steps[2]["w0"] == 0, "the argc word"
    # the literal temp minted (the value 7 rides the mint's word)
    mints = [w for w in records if w["kind"] == R_MINT]
    assert any(m["w2"] == 7 for m in mints), "the literal temp carries the value word"


def test_the_composed_print_carries_the_new_kinds() -> None:
    """C. THE COMPOSED PRINT: print.rx carries the round-19 record
    kinds — R_MINT (12) spells the local decls, R_STEP (13) the step
    words — and the dispatch halves answer: the composed print's
    entry def resolves (the live Faces), the record dispatcher
    (record_print -> the halves) resolves. The round trip on the
    module-level records stays round 18's proof; the def-body
    statement spell rides the next rung with the composed entry run
    (language.md's cut law)."""
    band, _lo_module, pr_module, _frontier = build_selfhost_band()
    for name in (b"print", b"record_print", b"record_print_a", b"record_print_b", b"print_mint", b"print_step", b"print_def", b"print_frame"):
        impl = find_composed_def(band, pr_module, name)
        assert impl != 0, f"the composed {name.decode()} def resolves"
    # the record kinds: the print door's alphabet carries 12/13
    text = PRINT_RX.decode()
    assert "u64 R_MINT = 12" in text and "u64 R_STEP = 13" in text, (
        "the print door knows the round-19 record kinds"
    )


def test_the_composed_entry_lays_the_module_level() -> None:
    """D. THE COMPOSED ENTRY RUN: the entry def's step stream lays the
    chapter's MODULE-LEVEL records (the doc byte for byte, the imports
    with the band's face ids, the const, the struct + fields, the def
    head + the frames + the mints) — no C door in the loop. The body
    statement records stall in the runner's dispatch tree (the c=34
    stall: the docstring dispatch of the first def's body) — the
    documented next rung (language.md's selfhost section)."""
    band, lo_module, _pr_module, frontier = build_selfhost_band()
    state_id, _head_chunk, head_rec, frontier = composed_state_with_scratch(band, frontier, CHAPTER)
    impl = find_composed_def(band, lo_module, b"lower")
    bind_params(band, impl, {b"st": state_id})
    ran = run_of(band, impl, None, 400_000, arch_x86_64)
    assert ran is None or ran["steps_run"] > 0, "the composed lower runs its stream"

    records = walk_records(band, head_rec)
    kinds = {w["kind"] for w in records}
    # the module-level facts: doc, imports, const, struct, fields, def,
    # frames, mints — all laid by the composed stream
    assert 1 in kinds, "the doc record"
    assert 3 in kinds, "the import records"
    assert 4 in kinds, "the const record"
    assert 5 in kinds, "the struct record"
    assert 6 in kinds, "the field records"
    assert 7 in kinds, "the def record"
    assert 8 in kinds, "the frame records"
    assert R_MINT in kinds, "the mint records (round 19)"
    # the def head's mint family: the reserved pair + the param. ROUND
    # 22: both defs lay (the post-close guard) — the ordinals restart
    # per def; the pin walks the chain order (the first family first).
    mints = [w for w in records if w["kind"] == R_MINT]
    assert [m["n"] for m in mints[:3]] == [0, 1, 2], "the door's mint order"


def test_the_writer_cut_is_documented() -> None:
    """E. THE COMPOSED WRITER — CUT this round: the staging law stands
    (a composed function cannot mint ids or lay objects; the family
    answers as records). The writer (mint/write/splice as composed
    calls — the staged records become real band objects) is the next
    rung, documented in language.md's selfhost section. This test
    pins the cut honestly: the round-19 sources carry the record
    protocol (the staging answer), no composed writer def exists."""
    text = LOWER_RX.decode()
    assert "R_MINT = 12" in text and "R_STEP = 13" in text, (
        "the record protocol rides the composed lower"
    )
    band, lo_module, _pr_module, _frontier = build_selfhost_band()
    from pymergetic.rxf.intrinsic.core import bytes_get, bytes_name

    moff = lookup(band, lo_module)
    cur = word_get(band, moff, 3, 0x01)  # bag head
    names = []
    for _ in range(word_get(band, moff, 3, 0x02)):
        coff = lookup(band, cur)
        names.append(bytes_get(band, coff, bytes_name))
        cur = word_get(band, coff, 3, 0x08)
    for name in (b"writer", b"lay_object", b"splice"):
        assert name not in names, (
            f"the writer ({name.decode()}) did not ship this round — the staging law stands"
        )
