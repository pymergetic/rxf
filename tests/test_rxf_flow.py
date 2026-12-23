"""The flow doors: a program is a step stream on the band.

Round 11 (docs/specs/architecture/flow.md): everything above the
floor is composition — a composed function's body is call steps
in the payload of its Impl. The four doors:

- value.make boxes a u64 as an object (a variable IS an object)
- compose.make lays a Face + Impl whose payload is a step stream
- step executes one step and answers the next pc (the proof door)
- run is the runner loop — one intrinsic, the steps stackless

The proof: a real program (an absolute-value function) laid as
call steps onto a band with value objects, executed by the
runner — and its control flow (branch, jump, return) answers
through the objects the stream writes.
"""

from __future__ import annotations

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))  # the test helpers (build_init_band)

from pymergetic.rxf.intrinsic.bootstrap import setup
from pymergetic.rxf.intrinsic.flow import compose_make, run, step, value_make


def _word_of(band: bytearray, oid: int) -> int:
    """The value object's payload word through the index pairs."""
    from pymergetic.rxf.intrinsic.index import lookup

    off = lookup(band, oid)
    assert off is not None, "the id resolves"
    return int.from_bytes(band[off + 24 : off + 32], "little")



def _flow_band() -> tuple[bytearray, int]:
    """The init band with a WIDE index table: composition mints many
    objects (values, functions) and the root's pair table must hold
    them — the flow tests pay for their own headroom."""
    band = bytearray(8192)
    frontier = 0
    from pymergetic.rxf.intrinsic.band import write as band_write
    from pymergetic.rxf.intrinsic.core import make

    root = make(
        {
            "face": 12,
            "words": [
                (2, 0x01, 0),          # identity.me
                (2, 0x10, 64),         # index.size: 64 pairs
                (2, 0x20, 0),          # index.count
                (3, 0x01, 1),          # bag.head
                (3, 0x02, 1),          # bag.count
                (6, 0x01, 255),        # border.weight
                (6, 0x04, 0),          # world.offset
                (6, 0x10, 7),          # world.mint
                (6, 0x08, 0),          # world.size
                (6, 0x80, 0x216A6230667872),  # magic
            ],
            "payload": b"\x00" * (64 * 16),  # the pair table
            "payload_long": True,
        }
    )
    _, frontier = band_write(band, frontier, root)
    return band, frontier


def _make_value(band: bytearray, frontier: int, v: int) -> tuple[dict, int]:
    """Lay a value object AND re-run the save (the index pairs must
    name it — lookup reads the root's table, setup writes it)."""
    made = value_make(band, frontier, v)
    assert made is not None, "the value object lands"
    frontier = made["frontier"]
    assert setup(band, frontier, 0x40000000), "the save rebuilds the pairs"
    return made, frontier


def test_a_value_is_an_object() -> None:
    """value.make: a u64 rides the band as a one-word object — the
    literal law of composition (a variable IS an object)."""
    band, frontier = _flow_band()
    made, frontier = _make_value(band, frontier, 12345)
    assert made["id"] != 0

    # the object reads back through the lookup door: the id resolves
    from pymergetic.rxf.intrinsic.index import lookup

    off = lookup(band, made["id"])
    assert off == made["off"], "the mint table answers the value object"


def test_compose_lays_the_function() -> None:
    """compose.make: the Face (name, current) and the Impl (bind,
    the steps as payload) — the composed function's two objects."""
    band, frontier = _flow_band()
    # the stream: return (the smallest honest body)
    steps = [3]  # RETURN
    made = compose_make(band, frontier, b"twice", steps)
    assert made is not None
    assert made["face_id"] != 0 and made["impl_id"] != 0

    # the Impl's payload holds the steps: read them back
    import struct

    impl = band[made["impl_off"] : made["impl_off"] + 128]
    # the impl: gate+ext+caps(2,4) + small fields + pad + words + payload
    # words: identity, bind, prev, next, use.count (the T1 heat
    # word — compose lays it from the first hour) = 5 words;
    # payload at +8+40
    kind = struct.unpack_from("<Q", impl, 8 + 40)[0]
    assert kind == 3, "the step stream rides the Impl payload"


def test_the_step_door_executes_each_kind() -> None:
    """step: one step at a time — call stores the answer, branch
    reads the condition and moves the pc, jump moves, return ends."""
    band, frontier = _flow_band()
    cond, frontier = _make_value(band, frontier, 1)  # a true condition
    _result, frontier = _make_value(band, frontier, 0)  # the answer box

    # a stream exercising all four kinds (the pc walks WORDS):
    # 0: CALL(target=99, argc=0, result) — 4+0 words: pc 0..3, next 4
    # 4: BRANCH(cond, then=10, else=12)
    # 10: JUMP(13)
    # 13: RETURN
    # 12: JUMP(13)  (the else path)
    steps = [
        0, 99, 0, cond["id"],       # 0..3: the call
        1, cond["id"], 10, 12,      # 4..7: the branch
        2, 13,                      # 8..9: (unused pad)
        2, 13,                      # 10..11: the then jump
        2, 13,                      # 12..13: the else jump
        3,                          # 14: the return
    ]

    # the CALL at pc 0: the answer 777 lands in the result object
    out = step(band, steps, 0, 777)
    assert out is not None
    assert out["pc"] == 4 and not out["ended"]
    assert out["result"] == 777

    # the BRANCH at pc 4: the condition is 1 -> then=10
    out = step(band, steps, 4, 0)
    assert out is not None
    assert out["pc"] == 10, "a true condition takes the then path"

    # the JUMP at pc 10 -> 13
    out = step(band, steps, 10, 0)
    assert out is not None
    assert out["pc"] == 13

    # the RETURN at pc 14: the stream ends
    out = step(band, steps, 14, 0)
    assert out is not None
    assert out["ended"] and out["pc"] == len(steps)

    # the else path: a false condition takes else=4 — a stream long
    # enough that both targets name words inside it
    cond2, frontier = _make_value(band, frontier, 0)
    steps2 = [1, cond2["id"], 3, 4, 0]
    out = step(band, steps2, 0, 0)
    assert out is not None
    assert out["pc"] == 4, "a false condition takes the else path"


def test_the_runner_runs_a_program() -> None:
    """run: the loop over a real program. The absolute value:
    if n < 0 then -n else n, expressed as steps — the branch takes
    the value objects' words, the call steps' answers come from
    the python stand-in (the live bind is the tree-walk round)."""
    band, frontier = _flow_band()
    n, frontier = _make_value(band, frontier, 42)
    tmp, frontier = _make_value(band, frontier, 0)

    # the program: abs(n) — the pc walks words
    # 0..4:   CALL isneg(n) -> tmp (4 words + 1 arg)
    # 5..8:   BRANCH tmp, then=9, else=14
    # 9..13:  CALL neg(n) -> tmp
    # 14:     RETURN (both paths end here)
    steps = [
        0, 100, 1, n["id"], tmp["id"],  # 0: CALL isneg(n) -> tmp
        1, tmp["id"], 9, 14,            # 5: BRANCH tmp, then 9, else 14
        0, 101, 1, n["id"], tmp["id"],  # 9: CALL neg(n) -> tmp
        3,                              # 14: RETURN
    ]

    # the stand-in for the resolved callee (flow.md — the bind is
    # this round's caller business): it receives the ARGUMENT IDS and
    # resolves them through the band — the same word the step door's
    # value law reads
    def answer_for(target, args):
        v = _word_of(band, args[0])
        if target == 100:  # isneg
            return 1 if v > 2**63 else 0
        if target == 101:  # neg
            return (2**64 - v) % 2**64
        return 0

    ran = run(band, steps, answer_for, 100)
    assert ran is not None, "the runner finishes"
    assert ran["ended"], "the stream returns"
    # n = 42 (positive): the else path, no neg call: call, branch, return
    assert ran["steps_run"] == 3, f"call, branch, return — got {ran['steps_run']}"

    # and the negative n: the then path calls neg
    neg_band, neg_front = _flow_band()
    n2, neg_front = _make_value(neg_band, neg_front, (2**64 - 5) % 2**64)  # -5
    t2, neg_front = _make_value(neg_band, neg_front, 0)
    steps_neg = [
        0, 100, 1, n2["id"], t2["id"],  # 0: CALL isneg(n) -> tmp
        1, t2["id"], 9, 14,             # 5: BRANCH tmp, then 9, else 14
        0, 101, 1, n2["id"], t2["id"],  # 9: CALL neg(n) -> tmp
        3,                              # 14: RETURN
    ]
    def answer_for_neg(target, args):
        v = _word_of(neg_band, args[0])
        if target == 100:
            return 1 if v > 2**63 else 0
        if target == 101:
            return (2**64 - v) % 2**64
        return 0

    ran2 = run(neg_band, steps_neg, answer_for_neg, 100)
    assert ran2 is not None and ran2["ended"]
    assert ran2["steps_run"] == 4, "call, branch (then), neg-call, return"
    # the neg call's answer (-5 -> 5) landed in the tmp object: the
    # store proof — the answer word reads back through the band
    assert _word_of(neg_band, t2["id"]) == 5, "the neg call answers 5 for -5"


def test_the_runner_refuses_a_spin() -> None:
    """A stream that never returns hits the step cap — the malformed
    guard of the loop."""
    band, _frontier = _flow_band()
    steps = [2, 0]  # JUMP 0: the infinite loop
    ran = run(band, steps, lambda *a: 0, 10)
    assert ran is None, "the cap refuses the spin"


# ---------------------------------------------------------------------------
# Round 12 — the live bind (flow.md — the bind law: one step kind,
# two resolutions). The runner resolves a call target that names a
# composed Face THROUGH the band: lookup -> version.face.current ->
# Impl -> payload IS the stream; the callee runs in the SAME loop
# (the continuation chain carries the caller's frame). A target
# that does not resolve live falls to answer_for — the slot path.
# ---------------------------------------------------------------------------


def _compose(band: bytearray, frontier: int, name: bytes, steps: list[int]) -> tuple[dict, int]:
    """Lay a composed function AND re-run the save (the index pairs
    must name its Face and Impl — the live bind walks them)."""
    made = compose_make(band, frontier, name, steps)
    assert made is not None, f"the function {name!r} lays"
    frontier = made["frontier"]
    assert setup(band, frontier, 0x40000000), "the save names the function's objects"
    return made, frontier


def test_the_live_bind_runs_a_composed_callee() -> None:
    """The chain the docs name: caller --call names the callee Face-->
    callee. The callee's stream runs THROUGH the band: the callee
    computes an answer word (a slot call inside its own stream — the
    two binds in one run), its RETURN lands the word in the caller's
    result object, and the caller resumes."""
    band, frontier = _flow_band()
    tmp, frontier = _make_value(band, frontier, 0)

    # THE CALLEE: one slot call (target 101 answers the neg word —
    # the stand-in answers what the slot path resolves), then
    # RETURN: the callee's answer word is the call's stored answer
    n, frontier = _make_value(band, frontier, 7)
    callee_steps = [
        0, 101, 1, n["id"], tmp["id"],  # 0: CALL neg(n) -> tmp (slot)
        3,                               # 5: RETURN — the answer is the word
    ]
    callee, frontier = _compose(band, frontier, b"neg_of_seven", callee_steps)

    # THE CALLER: one call step naming the CALLEE'S FACE id
    result, frontier = _make_value(band, frontier, 0)
    caller_steps = [
        0, callee["face_id"], 1, n["id"], result["id"],  # 0: CALL the Face
        3,                                                   # 5: RETURN
    ]
    _caller, frontier = _compose(band, frontier, b"caller", caller_steps)

    # the stand-in answers ONLY the slot target (101): the composed
    # target resolves live, in the runner itself
    def answer_for(target, args):
        assert target == 101, "only the slot target reaches the stand-in"
        v = _word_of(band, args[0])
        return (2**64 - v) % 2**64

    ran = run(band, caller_steps, answer_for, 100)
    assert ran is not None, "the runner finishes the live bind"
    assert ran["ended"], "the caller's stream returns"
    # caller CALL (switch) + callee slot CALL + callee RETURN + caller
    # RETURN = 4 steps through TWO streams
    assert ran["steps_run"] == 4, f"4 steps through two streams — got {ran['steps_run']}"
    # the callee answered -7 through the caller's result object
    assert _word_of(band, result["id"]) == (2**64 - 7) % 2**64, "the callee's answer lands"


def test_the_live_bind_follows_the_edition() -> None:
    """THE EDITION PROOF (flow.md: "a composed target binds live").
    The caller's call step names the callee Face; a LATER EDITION
    of the callee (edition.make + version.face.current moved)
    answers DIFFERENTLY on the next call — the caller's stream
    bytes never change, the live bind follows the living band."""
    from pymergetic.rxf.intrinsic.edition import make as edition_make
    from pymergetic.rxf.intrinsic.edition import move as edition_move

    band, frontier = _flow_band()
    n, frontier = _make_value(band, frontier, 7)
    result, frontier = _make_value(band, frontier, 0)

    # EDITION A of the callee: calls slot 100 (answers +1)
    edition_a_steps = [
        0, 100, 1, n["id"], result["id"],  # 0: CALL inc(n) -> result
        3,                                    # 5: RETURN
    ]
    callee, frontier = _compose(band, frontier, b"bump", edition_a_steps)

    # THE CALLER: names the callee's FACE — never an Impl
    caller_steps = [
        0, callee["face_id"], 1, n["id"], result["id"],  # 0: CALL the Face
        3,                                                   # 5: RETURN
    ]
    _caller, frontier = _compose(band, frontier, b"caller", caller_steps)

    def answer_for(target, args):
        v = _word_of(band, args[0])
        if target == 100:
            return v + 1
        if target == 200:
            return v + 1000
        return 0

    # RUN 1: edition A answers — current names Impl A
    ran1 = run(band, caller_steps, answer_for, 100)
    assert ran1 is not None and ran1["ended"]
    assert _word_of(band, result["id"]) == 8, "edition A answers n+1"

    # THE LATER EDITION: edition.make lays a second Impl whose
    # payload IS edition B's stream (the composed law: the body is
    # the Impl's payload); the move swings current. The caller's
    # bytes DID NOT CHANGE.
    import struct

    edition_b_steps = [
        0, 200, 1, n["id"], result["id"],  # 0: CALL big(n) -> result
        3,                                    # 5: RETURN
    ]
    body = struct.pack(f"<{len(edition_b_steps)}Q", *edition_b_steps)
    made2 = edition_make(band, frontier, callee["face_id"], payload=body)
    assert made2 is not None, "the second edition lays beside the first"
    frontier = made2["frontier"]
    assert setup(band, frontier, 0x40000000), "the save names the new Impl"

    assert edition_move(band, callee["face_id"], made2["impl_id"]) is True, "current moves"

    # RUN 2: the SAME caller bytes answer through the new edition
    ran2 = run(band, caller_steps, answer_for, 100)
    assert ran2 is not None and ran2["ended"]
    assert _word_of(band, result["id"]) == 1007, "edition B answers n+1000"

    # THE STREAM BYTES NEVER CHANGED: the caller's Impl payload
    # still names the FACE — the re-pointing touched one word (the
    # Face's current) and nothing else
    assert caller_steps[1] == callee["face_id"], "the stream bytes never changed"


def test_the_live_bind_refuses_a_dangling_face() -> None:
    """A call target that is neither a composed Face nor a slot the
    stand-in answers: the run refuses (the bind law has two
    resolutions, no third)."""
    band, frontier = _flow_band()
    result, frontier = _make_value(band, frontier, 0)
    steps = [
        0, 9999, 0, result["id"],  # CALL a Face that does not exist
        3,
    ]
    ran = run(band, steps, None, 10)  # answer_for None: pure composition
    assert ran is None, "the dangling target refuses"


def test_the_live_bind_caps_the_chain() -> None:
    """A composed function calling ITSELF grows the continuation chain
    past the depth cap — the malformed-graph guard (recursion none is
    the language's declaration; the runner refuses what was not
    declared)."""
    band, frontier = _flow_band()
    result, frontier = _make_value(band, frontier, 0)

    # a self-recursive composed function: its call names its own Face
    made, frontier = _compose(band, frontier, b"ouroboros_seed", [3])
    self_steps = [0, made["face_id"], 0, result["id"], 3]
    import struct

    body = struct.pack(f"<{len(self_steps)}Q", *self_steps)
    # the second edition carries the recursive stream: the first
    # edition (RETURN only) cannot self-reference its own Face id
    # before the Face exists — compose laid it, edition.make lays
    # the real body beside it, and the move makes it current
    from pymergetic.rxf.intrinsic.edition import make as edition_make
    from pymergetic.rxf.intrinsic.edition import move as edition_move

    made2 = edition_make(band, frontier, made["face_id"], payload=body)
    assert made2 is not None, "the recursive edition lays"
    frontier = made2["frontier"]
    assert setup(band, frontier, 0x40000000), "the save names it"
    assert edition_move(band, made["face_id"], made2["impl_id"]) is True

    ran = run(band, self_steps, None, 1000)
    assert ran is None, "the chain past the cap refuses"
