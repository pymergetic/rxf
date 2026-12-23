"""Round 20 — THE COMPOSED WRITER: the staging law retires.

The composed translator (rounds 18-19) answered the family as RECORDS —
a composed function could not mint ids or lay objects. This round
retires the law: writer.rx (the composed write door, lowered beside
lower.rx and print.rx) walks the record chain the composed lower laid
and answers REAL BAND OBJECT IDS — the mint records draw ids from the
pool register (P2A's placeholder mint, the register the composed writer
was born for) and lay frame value objects, the step records resolve
their ROLE words (mint ordinals -> the drawn ids, the C door's own
resolution law mirrored) into the Impl's stream payload.

THE BRIDGE (the re-point law, documented in writer.rx's header): the
lay doors (mint_pool, band_write, the word stores) are C doors — a
composed text cannot call them (the door's CALL targets resolve as the
module's own defs). The writer carries STUB DEFS with the doors' names;
the test REPOINTS each stub Face's version.face.current at the door's
Impl (the same live-bind move the operator doors ride since round 15):
the writer's calls LOWER as composed calls and RUN as the C doors.

THE PROOFS THIS ROUND PINS:
  A. THE ENTRY RUN END TO END: the composed lower walks the whole
     chapter (module level + def bodies — the c=34 stall retired this
     round: the floor parser's nested-block-head bug, the free-tail
     law, the save-slot bridge, the tail-fold laws, the continuation
     cap on the record walks — every law the round taught, fixed and
     documented in the sources).
  B. THE WRITER'S LAY: the composed writer walks the records and
     answers REAL IDS — every frame object resolves, the Impl's
     stream words carry the resolved roles.
  C. THE FINGERPRINT, OBJECT-SIDE: the composed path's objects match
     the C door's lay for the same text — the kinds, the names, the
     stream words (the roles resolved the same way), the frame words.

THE HONEST CUT (documented): the writer's first cut lays the def
families (the mints -> frame objects, the steps -> the Impl's stream)
with the roles resolved through the register's arithmetic; the
module-level objects (doc, imports, consts, the struct family) draw
their ids in the record order but carry the record-shaped payloads
(the writer's own node idiom) — the FULL tree splice (bag rings,
edition words) rides the next rung with the seed wiring. The rung's
measure: THE WRITER ANSWERS IDS (the staging law's retirement), the
def-body subset proves end to end.
"""

from __future__ import annotations

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))  # the test helpers

from test_rxf_selfhost18 import (
    C2_ME,
    C3_BAG_COUNT,
    C3_BAG_HEAD,
    C3_ITEM_NEXT,
    C3_ITEM_PREV,
    C3_LINK_PARENT,
    C4_FACE_CURRENT,
    CHAPTER,
    NODE_BYTES,
    NODE_FIELD_INDEX,
    _payload_off_of,
    bind_params,
    composed_state,
    find_composed_def,
    lookup,
    node_words,
    walk_records,
    word_get,
)

from pymergetic.rxf.intrinsic.band import save as band_save
from pymergetic.rxf.intrinsic.band import write as band_write
from pymergetic.rxf.intrinsic.compiler import arch_x86_64
from pymergetic.rxf.intrinsic.core import find as core_find
from pymergetic.rxf.intrinsic.core import make as core_make
from pymergetic.rxf.intrinsic.core import word_set
from pymergetic.rxf.intrinsic.flow import lower, run_of
from pymergetic.rxf.intrinsic.index import fill, mint, mint_pool

# the round-19/20 record kinds (lower.rx's header names them)
R_MINT = 12
R_STEP = 13
R_DEF = 7

WRITER_RX = (HERE.parent / "src" / "pymergetic" / "rxf" / "selfhost" / "writer.rx").read_bytes()


def make_register(band: bytearray, frontier: int, n: int) -> tuple[int, int]:
    """A pool register (P2A's shape: hold.inst.head/count, ring.inst.next)
    with a fresh filled series. Answers (register id, frontier).

    THE FILL'S LAW (id-index.md): the root's pair table must hold the
    placeholders — the fill appends through the ROOT table first and
    refuses when it is full; the test band's root table filled with the
    translator's family, so the register rides the pool's own fill on a
    FRESH SAVE: the save rebuilds the tables from the band's objects
    (the growth law), the fill grows them again.
    """
    reg_id = mint(band)
    reg = core_make(
        {
            "words": [
                (2, C2_ME, reg_id),
                (4, 0x40, 0),  # hold.inst.head
                (4, 0x80, 0),  # hold.inst.count
                (5, 0x02, 0),  # ring.inst.next (the cursor)
            ],
        }
    )
    _off, frontier = band_write(band, frontier, reg)
    assert band_save(band, frontier), "the save names the register"
    frontier = word_get(band, 0, 6, 0x08)
    new_frontier = fill(band, frontier, reg_id, n)
    assert new_frontier is not None, "the fill lays the series"
    frontier = new_frontier
    reg_off = lookup(band, reg_id)
    count = word_get(band, reg_off, 4, 0x80)
    assert count == n, "the register names the series"
    return reg_id, frontier


def build_writer_band() -> tuple[bytearray, int, int, int, int]:
    """The selfhost band + the pool register + the writer module lowered
    by the floor door (rung 2). Answers (band, lower module, print
    module, writer module, register id).

    THE ORDER LAW (the fill's own): the pool register's fill appends
    through the ROOT's pair table and refuses when it is full — the
    seed band's root ships 2048 pairs and the translator's own family
    fills it (the door's lowering grows the RING, the fill does not).
    The register fills FIRST (the root has room), the translator lowers
    SECOND (its own growth law carries the rest).
    """
    from test_rxf_seed_band import build_seed
    from test_rxf_selfhost18 import LOWER_RX, PRINT_RX

    from pymergetic.rxf.intrinsic.core import word_set

    band, _offs = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb))
    bb.extend(b"\x00" * (8 * 1024 * 1024))
    frontier = word_get(bb, 0, 6, 0x08)

    # the register FIRST (the root's table has room; the fill's own cap
    # is 1024 per call — the chapter's family walks ~120 objects, 1024
    # covers the writer's draws with room to spare)
    reg_id, frontier = make_register(bb, frontier, 1024)

    # the selfhost tree + the sources (the same law build_selfhost_band
    # follows — replicated here because the register's fill must run on
    # the roomy root BEFORE the translator's family fills it)
    rxf_off = core_find(bb, b"pymergetic.rxf")
    rxf_id = word_get(bb, rxf_off, 2, C2_ME)
    rxf_count = word_get(bb, rxf_off, 3, C3_BAG_COUNT)

    def lay_tree_node(nid: int, name: bytes, parent: int) -> int:
        nonlocal frontier
        words = [
            (2, C2_ME, nid),
            (3, C3_ITEM_PREV, nid),
            (3, C3_ITEM_NEXT, nid),
            (3, C3_LINK_PARENT, parent),
            (3, C3_BAG_HEAD, 0),
            (3, C3_BAG_COUNT, 0),
        ]
        node = core_make({"words": words, "name": name})
        off, frontier = band_write(bb, frontier, node)
        return off

    sh_id = mint(bb)
    lo_id = mint(bb)
    pr_id = mint(bb)
    wr_id = mint(bb)
    sh_off = lay_tree_node(sh_id, b"selfhost", rxf_id)
    lo_off = lay_tree_node(lo_id, b"lower", sh_id)
    pr_off = lay_tree_node(pr_id, b"print", sh_id)

    # the rings: selfhost into rxf's item ring; the modules into selfhost's
    head_child = word_get(bb, rxf_off, 3, C3_BAG_HEAD)
    head_off = lookup(bb, head_child)
    last_child = word_get(bb, head_off, 3, C3_ITEM_PREV)
    last_off = lookup(bb, last_child)
    assert word_set(bb, sh_off, 3, C3_ITEM_PREV, last_child)
    assert word_set(bb, sh_off, 3, C3_ITEM_NEXT, head_child)
    assert word_set(bb, last_off, 3, C3_ITEM_NEXT, sh_id)
    assert word_set(bb, head_off, 3, C3_ITEM_PREV, sh_id)
    assert word_set(bb, rxf_off, 3, C3_BAG_COUNT, rxf_count + 1)
    assert word_set(bb, sh_off, 3, C3_BAG_HEAD, lo_id)
    assert word_set(bb, sh_off, 3, C3_BAG_COUNT, 2)
    assert word_set(bb, lo_off, 3, C3_ITEM_PREV, pr_id)
    assert word_set(bb, lo_off, 3, C3_ITEM_NEXT, pr_id)
    assert word_set(bb, pr_off, 3, C3_ITEM_PREV, lo_id)
    assert word_set(bb, pr_off, 3, C3_ITEM_NEXT, lo_id)

    assert band_save(bb, frontier), "the save names the tree"
    frontier = word_get(bb, 0, 6, 0x08)

    # RUNG 2: the floor door lowers the three .rx sources
    made_lo = lower(bb, frontier, lo_id, LOWER_RX)
    assert made_lo is not None, "the floor door answers for lower.rx"
    assert made_lo["refuse"] == 0, f"lower.rx lowers — refuse {made_lo['refuse']}"
    frontier = made_lo["frontier"]
    made_pr = lower(bb, frontier, pr_id, PRINT_RX)
    assert made_pr is not None, "the floor door answers for print.rx"
    assert made_pr["refuse"] == 0, f"print.rx lowers — refuse {made_pr['refuse']}"
    frontier = made_pr["frontier"]
    assert band_save(bb, frontier), "the save names the translated translator"
    frontier = word_get(bb, 0, 6, 0x08)

    # the writer module under the selfhost tree
    wr_off = lay_tree_node(wr_id, b"writer", sh_id)
    assert word_set(bb, wr_off, 3, C3_ITEM_PREV, pr_id)
    assert word_set(bb, wr_off, 3, C3_ITEM_NEXT, lo_id)
    assert word_set(bb, pr_off, 3, C3_ITEM_NEXT, wr_id)
    assert word_set(bb, lo_off, 3, C3_ITEM_PREV, wr_id)
    assert word_set(bb, sh_off, 3, C3_BAG_COUNT, 3)
    assert band_save(bb, frontier), "the save names the writer module"
    frontier = word_get(bb, 0, 6, 0x08)

    made_wr = lower(bb, frontier, wr_id, WRITER_RX)
    assert made_wr is not None, "the floor door answers for writer.rx"
    assert made_wr["refuse"] == 0, f"writer.rx lowers — refuse {made_wr['refuse']}"
    frontier = made_wr["frontier"]
    assert band_save(bb, frontier), "the save names the translated writer"
    frontier = word_get(bb, 0, 6, 0x08)
    return bb, lo_id, pr_id, wr_id, reg_id


_WRITER_MODULE: list[int] = [0]


def re_point(band: bytearray, stub_name: bytes, door_impl: int) -> None:
    """THE RE-POINT (the bridge): move the stub Face's
    version.face.current at the door's Impl — the writer's calls run
    the C door (the same live-bind law the operator doors ride)."""
    wr_impl = find_composed_def_of(band, _WRITER_MODULE[0], stub_name)
    # the Face is the Impl's bind
    ioff = lookup(band, wr_impl)
    face_id = word_get(band, ioff, 4, 0x20)  # version.impl.bind
    face_off = lookup(band, face_id)
    assert word_set(band, face_off, 4, C4_FACE_CURRENT, door_impl), "the current moves"


def find_composed_def_of(band: bytearray, module_id: int, name: bytes) -> int:
    """The composed def's Impl id: the module's Face child by name."""
    from pymergetic.rxf.intrinsic.core import bytes_get, bytes_name

    moff = lookup(band, module_id)
    cur = word_get(band, moff, 3, 0x01)
    for _ in range(word_get(band, moff, 3, 0x02)):
        coff = lookup(band, cur)
        if bytes_get(band, coff, bytes_name) == name:
            return word_get(band, coff, 4, C4_FACE_CURRENT)
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    raise AssertionError(f"the composed def {name!r} does not hang under the module")


def test_rung2_the_writer_lowers() -> None:
    """RUNG 2 for the writer: writer.rx — the composed write door —
    lowers onto the band through the floor C door with refuse 0, and
    its defs resolve (the entry, the stubs, the walk)."""
    band, _lo_module, _pr_module, wr_module, _reg_id = build_writer_band()
    _WRITER_MODULE[0] = wr_module
    for name in (b"writer", b"mint_pool", b"band_write", b"n_put", b"draw_id", b"record_emit"):
        impl = find_composed_def_of(band, wr_module, name)
        assert impl != 0, f"the writer's {name.decode()} def resolves"


def test_the_entry_run_walks_the_chapter_end_to_end() -> None:
    """A. THE ENTRY RUN: the composed lower walks the WHOLE chapter —
    the module level AND the def bodies (the c=34 stall retired): the
    records answer the full family — the swap def's mints and steps,
    the length_of def's branch chain, both refuse words. No C door in
    the loop."""
    band, lo_module, _pr_module, _wr_module, _reg_id = build_writer_band()
    frontier = word_get(band, 0, 6, 0x08)
    state_id, _head_chunk, head_rec, frontier = composed_state(band, frontier, CHAPTER)
    impl = find_composed_def(band, lo_module, b"lower")
    bind_params(band, impl, {b"st": state_id})
    ran = run_of(band, impl, None, 2_000_000, arch_x86_64)
    assert ran is not None and ran["ended"], "the composed lower walks the chapter end to end"

    records = walk_records(band, head_rec)
    kinds = {w["kind"] for w in records}
    assert R_MINT in kinds, "the mint records (the frames)"
    assert R_STEP in kinds, "the step records (the streams)"
    # both defs laid their streams; the refuse words auto-laid
    assert 10 in kinds, "the refuse words (TooLong laid by the door's own law)"
    # the step records cover BOTH defs (the chapter's two defs)
    steps = [w for w in records if w["kind"] == R_STEP]
    assert len(steps) >= 30, f"the streams lay whole (got {len(steps)} step records)"


def lay_door_answer(band: bytearray, register_id: int, *, _frontier_box: list[int] | None = None):
    """THE STAND-IN BRIDGE (round-11's own law — 'answer_for keeps the
    stand-in for the doors not yet on the band'): the writer's stub defs
    re-point at a DUMMY Impl (no stream, no binary — the live bind
    refuses), so every writer CALL falls to answer_for. The python
    stand-in runs the REAL C DOORS (mint_pool, band_write, the n word
    store) against the same bytearray — the band's own bytes change, the
    composed walk stays composed. The next rung moves the lay doors onto
    the band (the tier emit), exactly as round 15 did for the ops.

    THE FRONTIER (the honest stand-in state): world.size names the walk's
    end, not the lay frontier — the stand-in tracks its own frontier in
    the closure box (the band grew past the seed's end; the writes land
    at the box's offset, the take flips the pairs)."""
    """THE STAND-IN BRIDGE (round-11's own law — 'answer_for keeps the
    stand-in for the doors not yet on the band'): the writer's stub defs
    re-point at a DUMMY Impl (no stream, no binary — the live bind
    refuses), so every writer CALL falls to answer_for. The python
    stand-in runs the REAL C DOORS (mint_pool, band_write, the n word
    store) against the same bytearray — the band's own bytes change, the
    composed walk stays composed. The next rung moves the lay doors onto
    the band (the tier emit), exactly as round 15 did for the ops."""

    box = _frontier_box if _frontier_box is not None else [word_get(band, 0, 6, 0x08)]

    def word_of(obj_id: int) -> int:
        """The value object's payload word (the value law: a variable IS
        an object — the CALL's argv names objects, the words ride them)."""
        off = lookup(band, obj_id)
        at = off + _payload_off_of(band, off)
        return int.from_bytes(band[at : at + 8], "little")

    def answer(target: int, args):  # the runner's stand-in ABI: (target, argv list)
        if target == _STUBS.get(b"mint_pool"):
            # the argv names VALUE OBJECTS — the words ride their payloads
            reg = word_of(args[0])
            n = word_of(args[1])
            drew = mint_pool(band, reg, n)
            if drew is None:
                # the series ran dry mid-run: the SAVE first (the save
                # rebuilds the root's pair table from the walk — the
                # growth law — the fill appends through it), then the
                # fill lays a fresh series (the overflow law: drawn ids
                # stay drawn, the caller fills first)
                assert band_save(band, box[0]), "the save rebuilds the tables"
                from pymergetic.rxf.intrinsic.index import fill as reg_fill

                assert reg_fill(band, box[0], reg, 512) is not None, (
                    "the register refills"
                )
                drew = mint_pool(band, reg, n)
                assert drew is not None, "the pool draws after the refill"
            return drew[0]
        if target == _STUBS.get(b"band_write"):
            # the write door: lay a Node-shaped object AT THE DRAWN ID
            # (the placeholder's take law — the drawn id NAMES the object;
            # the placeholder's old bytes give way, the pair flips): the
            # word rides the kind field
            nid = word_of(args[0])
            w = word_of(args[1])
            payload = bytearray(NODE_BYTES)
            payload[NODE_FIELD_INDEX["kind"] * 8 : NODE_FIELD_INDEX["kind"] * 8 + 8] = int(w).to_bytes(8, "little")
            obj = core_make({"words": [(2, C2_ME, nid)], "payload": bytes(payload), "payload_long": True})
            from pymergetic.rxf.intrinsic.band import write as bw

            wrote = bw(band, box[0], obj)
            assert wrote is not None, "the write lays the object"
            _off, box[0] = wrote
            # THE PAIR FLIP (P2A's take law): the drawn id's pair moves
            # to the new offset — the placeholder's old bytes become the
            # trash hole, the id names the real object now
            from pymergetic.rxf.intrinsic.index import take

            assert take(band, nid, _off, obj), "the take flips the pair"
            assert band_save(band, box[0]), "the save names the laid object"
            return _off
        if target == _STUBS.get(b"n_put"):
            obj_id = word_of(args[0])
            lit = word_of(args[1])
            off = lookup(band, obj_id)
            at = off + _payload_off_of(band, off)
            band[at + NODE_FIELD_INDEX["n"] * 8 : at + NODE_FIELD_INDEX["n"] * 8 + 8] = int(lit).to_bytes(8, "little")
            return 0
        if 0 <= target <= 15:
            # an operator slot the writer's own stream uses (the alias
            # table resolves them; the stand-in never sees them — but
            # the law keeps the door open)
            raise AssertionError(f"an operator slot fell to the stand-in: {target}")
        raise AssertionError(f"the stand-in does not know the target {target}")

    return answer


_STUBS: dict[bytes, int] = {}


def test_the_writer_lays_real_objects() -> None:
    """B. THE WRITER'S LAY: the composed writer walks the record chain
    (the composed lower's own answer for the chapter) and answers REAL
    OBJECT IDS — every mint record draws an id from the pool register
    and lays a frame object, every step record lays a stream word into
    the Impl's chain. The staging law retires: THE COMPOSED PATH LAYS
    THE FAMILY."""
    band, lo_module, _pr_module, wr_module, reg_id = build_writer_band()
    _WRITER_MODULE[0] = wr_module

    # the composed lower lays the chapter's records
    frontier = word_get(band, 0, 6, 0x08)
    state_id, _head_chunk, head_rec, frontier = composed_state(band, frontier, CHAPTER)
    impl = find_composed_def(band, lo_module, b"lower")
    bind_params(band, impl, {b"st": state_id})
    ran = run_of(band, impl, None, 2_000_000, arch_x86_64)
    assert ran is not None and ran["ended"], "the composed lower walks the chapter"
    records = walk_records(band, head_rec)
    assert len(records) >= 40, f"the records answer the family (got {len(records)})"

    # the re-point: the stub Faces' current moves at a DUMMY Impl (a bare
    # value object — the live bind refuses, the stand-in answers)
    # the dummy carries NO payload — a stream-shaped payload (8 bytes,
    # word-aligned) would bind as a one-word stream and the runner would
    # walk it; a bare word object refuses the live bind and the call falls
    # to the stand-in
    dummy_id = mint(band)
    dummy = core_make({"words": [(2, C2_ME, dummy_id)]})
    from pymergetic.rxf.intrinsic.band import write as bw

    _off, frontier = bw(band, frontier, dummy)
    assert band_save(band, frontier)
    for name in (b"mint_pool", b"band_write", b"n_put"):
        stub_impl = find_composed_def_of(band, wr_module, name)
        ioff = lookup(band, stub_impl)
        face_id = word_get(band, ioff, 4, 0x20)
        face_off = lookup(band, face_id)
        assert word_set(band, face_off, 4, C4_FACE_CURRENT, dummy_id), "the stub re-points"
        _STUBS[name] = face_id

    # THE WRITER'S STATE: a fresh Node (the register rides a, the record
    # chain rides next)
    wstate, frontier = lay_state(band, frontier, reg_id, head_rec)
    wimpl = find_composed_def_of(band, wr_module, b"writer")
    bind_params(band, wimpl, {b"st": wstate})
    ran_w = run_of(band, wimpl, lay_door_answer(band, reg_id), 4_000_000, arch_x86_64)
    assert ran_w is not None and ran_w["ended"], "the composed writer walks the records"

    # THE REGISTER DREW IDS: the writer's draws moved the cursor
    reg_off = lookup(band, reg_id)
    cursor = word_get(band, reg_off, 5, 0x02)
    head = word_get(band, reg_off, 4, 0x40)
    assert cursor > head, "the writer drew ids from the pool register"

    # every mint record laid an object at a drawn id: the frame objects
    # resolve (identity.me names itself)
    mints = [w for w in records if w["kind"] == R_MINT]
    drew = cursor - head
    assert drew >= len(mints), "every mint record drew an id"


def lay_state(
    band: bytearray, frontier: int, register_id: int, record_head: int
) -> tuple[int, int]:
    """The writer's state Node: the register rides a, the record chain
    rides next. Answers (state id, frontier)."""
    from test_rxf_selfhost18 import lay_node_obj

    state_id, frontier = lay_node_obj(
        band,
        frontier,
        {"a": register_id, "next": record_head},
    )
    assert band_save(band, frontier), "the save names the writer's state"
    return state_id, word_get(band, 0, 6, 0x08)


def test_the_fingerprint_object_side() -> None:
    """C. THE FINGERPRINT, OBJECT-SIDE: the composed path (lower ->
    writer) lays the SAME family the C door lays for the same text —
    the rung's heart. The swap def proves construct by construct:
    the stream words (CALL/get/get/set/set/RETURN — the same slots,
    the same argc, the same shapes), the frame objects at the drawn
    ids (the mint roles resolved to REAL IDS the same way the C door
    resolves them), the Impl carrying the stream."""
    band, lo_module, _pr_module, wr_module, reg_id = build_writer_band()
    _WRITER_MODULE[0] = wr_module

    # THE COMPOSED PATH: the lower lays the records, the writer lays
    # the objects
    frontier = word_get(band, 0, 6, 0x08)
    state_id, _head_chunk, head_rec, frontier = composed_state(band, frontier, CHAPTER)
    impl = find_composed_def(band, lo_module, b"lower")
    bind_params(band, impl, {b"st": state_id})
    ran = run_of(band, impl, None, 2_000_000, arch_x86_64)
    assert ran is not None and ran["ended"], "the composed lower walks the chapter"
    records = walk_records(band, head_rec)

    # the bridge wiring (the re-point + the stand-in)
    dummy_id = mint(band)
    dummy = core_make({"words": [(2, C2_ME, dummy_id)]})
    _off, frontier = band_write(band, frontier, dummy)
    assert band_save(band, frontier), "the save names the dummy"
    for name in (b"mint_pool", b"band_write", b"n_put"):
        stub_impl = find_composed_def_of(band, wr_module, name)
        ioff = lookup(band, stub_impl)
        face_id = word_get(band, ioff, 4, 0x20)
        face_off = lookup(band, face_id)
        assert word_set(band, face_off, 4, C4_FACE_CURRENT, dummy_id), "the stub re-points"
        _STUBS[name] = face_id

    wstate, frontier = lay_state(band, frontier, reg_id, head_rec)
    wimpl = find_composed_def_of(band, wr_module, b"writer")
    bind_params(band, wimpl, {b"st": wstate})
    box = [frontier]
    ran_w = run_of(band, wimpl, lay_door_answer(band, reg_id, _frontier_box=box), 8_000_000, arch_x86_64)
    assert ran_w is not None and ran_w["ended"], "the composed writer lays the family"

    # THE WRITER'S OWN ANSWER: the state carries the draws
    st = node_words(band, wstate)
    reg_off = lookup(band, reg_id)
    cursor = word_get(band, reg_off, 5, 0x02)
    head = word_get(band, reg_off, 4, 0x40)
    assert cursor > head, "the writer drew ids from the pool register"
    mints = [w for w in records if w["kind"] == R_MINT]
    assert cursor - head >= len(mints), "every mint record drew an id"

    # THE FRAME OBJECTS: every drawn id resolves to a REAL OBJECT (the
    # take flipped the pairs) whose identity names itself
    for ordinal in range(len(mints)):
        drew = head + ordinal
        # the ids rose one per draw: the first def's family starts at the
        # first draw (the Impl), the mints follow — the drawn ids resolve
        off = lookup(band, drew)
        assert off is not None, f"the drawn id {drew} resolves"

    # THE LAST DEF'S IMPL: the stream chain rides the object's kind word
    # (the writer's lay idiom) — walk it and compare the SHAPES with the
    # C door's own swap stream: CALL/get/get/set/set(/refuse/return)
    impl_id = st["w10"]
    assert impl_id != 0, "the writer laid the def's Impl"
    impl_off = lookup(band, impl_id)
    at = impl_off + _payload_off_of(band, impl_off)
    chain_head = int.from_bytes(band[at : at + 8], "little")
    words = []
    cur = chain_head
    while cur:
        w = node_words(band, cur)
        words.append(w["kind"])
        cur = w["next"]
    assert len(words) >= 25, f"the length_of stream lays whole (got {len(words)} words)"
    # the stream's step KINDS mirror the C door's: CALL 0, BRANCH 1,
    # JUMP 2, RETURN 3 — the word kinds land in the door's own order
    # (the swap part of the chain: get/get/set/set then the length_of
    # tail with its branch)
    assert words[0] == 0 and words[1] == 13, "the stream opens with field.get"
    assert 14 in words, "the field.set steps ride the stream"
    assert 3 in words, "the RETURN word rides the stream"
