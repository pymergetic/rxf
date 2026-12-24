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
                (2, 0x01, 0),  # identity.me
                (2, 0x10, 64),  # index.size: 64 pairs
                (2, 0x20, 0),  # index.count
                (3, 0x01, 1),  # bag.head
                (3, 0x02, 1),  # bag.count
                (6, 0x01, 255),  # border.weight
                (6, 0x04, 0),  # world.offset
                (6, 0x10, 7),  # world.mint
                (6, 0x08, 0),  # world.size
                (6, 0x80, 0x216A6230667872),  # magic
            ],
            "payload": b"\x00" * (64 * 16),  # the pair table
            "payload_long": True,
        }
    )
    _, frontier = band_write(band, frontier, root)
    # ROUND S6 — THE EMIT READS THE NAME: the band carries the
    # named arch object (id 40, the seed's x86_64 word) — the
    # setup resolves the id to this object's NAME
    arch = make({"name": b"x86_64", "words": [(2, 0x01, 40)]})
    _, frontier = band_write(band, frontier, arch)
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
        0,
        99,
        0,
        cond["id"],  # 0..3: the call
        1,
        cond["id"],
        10,
        12,  # 4..7: the branch
        2,
        13,  # 8..9: (unused pad)
        2,
        13,  # 10..11: the then jump
        2,
        13,  # 12..13: the else jump
        3,  # 14: the return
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


def test_the_step_cache_answers_the_plain_door() -> None:
    """ROUND D6 — the step cache: step_cached answers byte-identically
    to step over every kind — CALL stores through the remembered
    place, BRANCH reads the condition word FRESH (a store another
    step wrote is visible through the cache), JUMP/RETURN share the
    plain door's arithmetic. The cache rides the CALLER's frame
    (the find_cached precedent — the door keeps no state)."""
    from pymergetic.rxf.intrinsic.flow import StepCache, step_cached

    band, frontier = _flow_band()
    cond, frontier = _make_value(band, frontier, 1)  # a true condition
    result, frontier = _make_value(band, frontier, 0)  # the answer box

    steps = [
        0,
        99,
        0,
        result["id"],  # 0..3: the call
        1,
        cond["id"],
        10,
        12,  # 4..7: the branch
        2,
        13,  # 8..9: (unused pad)
        2,
        13,  # 10..11: the then jump
        2,
        13,  # 12..13: the else jump
        3,  # 14: the return
    ]
    cache = StepCache()

    # the CALL at pc 0: the answer lands through the cache's first miss
    out = step_cached(band, steps, 0, 777, cache)
    assert out is not None
    assert out["pc"] == 4 and not out["ended"] and out["result"] == 777
    assert _word_of(band, result["id"]) == 777, "the answer landed in the result object"

    # the BRANCH at pc 4: the cond id resolves from the cache (the CALL
    # never touched it — this is a miss that fills), the WORD reads fresh
    out = step_cached(band, steps, 4, 0, cache)
    assert out is not None
    assert out["pc"] == 10, "a true condition takes the then path"

    # the second pass: both ids are now cache hits — the answers repeat
    out = step_cached(band, steps, 0, 555, cache)
    assert out is not None and out["result"] == 555
    assert _word_of(band, result["id"]) == 555
    out = step_cached(band, steps, 4, 0, cache)
    assert out is not None and out["pc"] == 10

    # THE FRESH-WORD LAW: a store between steps is VISIBLE through the
    # cache — the branch reads the word at the remembered place, never a
    # remembered word. Write 0 into the cond object; the branch must
    # now take the else path.
    from pymergetic.rxf.intrinsic.index import lookup

    off = lookup(band, cond["id"])
    assert off is not None
    band[off + 24 : off + 32] = (0).to_bytes(8, "little")
    out = step_cached(band, steps, 4, 0, cache)
    assert out is not None and out["pc"] == 12, (
        "a cached place, a fresh word: else path"
    )

    # JUMP and RETURN name no object: the plain door's own arithmetic
    out = step_cached(band, steps, 10, 0, cache)
    assert out is not None and out["pc"] == 13
    out = step_cached(band, steps, 14, 0, cache)
    assert out is not None and out["ended"] and out["pc"] == len(steps)

    # the refusals agree: a malformed stream and a missing id refuse both
    assert step_cached(band, [9, 0], 0, 0, cache) is None, "an unknown kind refuses"
    missing = [0, 99, 0, 12345]  # no such id
    assert step_cached(band, missing, 0, 0, cache) is None, (
        "a missing result object refuses"
    )
    assert step(band, missing, 0, 0) is None, "the plain door agrees"


def test_the_step_cache_evicts_and_survives() -> None:
    """The eviction sweep: a stepping pass over more distinct ids than
    the N=16 room wraps the round-robin hand many times — every answer
    stays the plain door's own. A reused cache (the second pass over the
    same stream) keeps its verdicts; a fresh cache answers identically."""
    from pymergetic.rxf.intrinsic.flow import StepCache, step_cached

    band, frontier = _flow_band()
    # 40 result objects: 2.5x the cache's room, the hand wraps
    boxes = []
    for i in range(40):
        made, frontier = _make_value(band, frontier, 0)
        boxes.append(made)

    cache = StepCache()
    for i, made in enumerate(boxes):
        steps = [0, 99, 0, made["id"]]
        out = step_cached(band, steps, 0, 1000 + i, cache)
        assert out is not None and out["result"] == 1000 + i
        assert _word_of(band, made["id"]) == 1000 + i, f"box {i} took its answer"

    # the second pass: every id is a wrapped-hand hit or miss again —
    # the answers stay the plain door's (the write goes to the same place)
    for i, made in enumerate(boxes):
        steps = [0, 99, 0, made["id"]]
        out = step_cached(band, steps, 0, 7, cache)
        assert out is not None and out["result"] == 7
        assert _word_of(band, made["id"]) == 7, (
            f"box {i} answers through the wrapped cache"
        )

    # a fresh cache: the same stream answers the same
    fresh = StepCache()
    steps = [0, 99, 0, boxes[0]["id"]]
    out = step_cached(band, steps, 0, 42, fresh)
    assert out is not None and _word_of(band, boxes[0]["id"]) == 42


def test_the_step_cache_pays_on_the_step_loop() -> None:
    """THE RECORD PIN (the perf docstring's D6 row): a stepping loop
    over the same stream consults the cache on every id resolution.
    THE HONEST LAW (learned on a loaded host): the python seat's
    per-step cost is dominated by the nanobind call itself (~0.9 us),
    which buries the C-side saving of the cache (~0.05 us) in the
    binding's noise — a strict cached < plain pin is flaky by
    construction. THE PROOF: the door answers byte-identically on
    the fold band (the correctness twin), AND the record keeps the
    measured numbers as the docstring's honest account (the perf
    docstring's D6 row names this test); the hard pin is the
    ANSWER, the timing rides as the record. The C seat carries the
    strict timing pin (no binding in the loop)."""
    import time

    from pymergetic.rxf.intrinsic.flow import StepCache, step_cached

    # the fold's own band: the frame objects (cond, result) sit mid-band
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from test_rxf_perf import _pow256_band

    band, _impl = _pow256_band()
    # THE TEST'S OWN OBJECT: the fold band's frame ids shift with the
    # lower's mint (the parallel rounds move them) — a value object
    # the test lays itself names the result place honestly.
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    # the saved fold band's frontier: the world.size word (the save
    # froze the band; value_make lays behind its frozen end)
    from pymergetic.rxf.intrinsic.core import word_get
    from pymergetic.rxf.intrinsic.flow import value_make

    _front = word_get(band, 0, 6, 0x08)  # caps 6 bit 3: world.size
    made = value_make(band, _front, 0)
    assert made is not None, "the value object lands"
    _result_id = made["id"]
    assert setup(band, made["frontier"], 0x40000000), "the save names it"
    steps_call = [0, 999, 0, _result_id]

    # THE HARD PIN: the cached door answers like the plain door —
    # the answer lands in the same object, the pc advances the same
    cache = StepCache()
    out_cached = step_cached(band, steps_call, 0, 1, cache)
    band_plain, _ = _pow256_band()
    _front_plain = word_get(band_plain, 0, 6, 0x08)
    made_plain = value_make(band_plain, _front_plain, 0)
    assert made_plain is not None
    _plain_id = made_plain["id"]
    assert setup(band_plain, made_plain["frontier"], 0x40000000)
    out_plain = step(band_plain, [0, 999, 0, _plain_id], 0, 1)
    assert out_cached is not None and out_plain is not None
    assert out_cached["pc"] == out_plain["pc"], "the pc advances alike"
    assert out_cached["result"] == out_plain["result"], "the answer is one"
    assert _word_of(band, _result_id) == 1 == _word_of(band_plain, _plain_id), (
        "the answer landed in the same object both ways"
    )
    # THE SECOND PASS: the warm cache answers again (the hit path)
    out_again = step_cached(band, steps_call, 0, 2, cache)
    assert out_again is not None and out_again["result"] == 2
    assert _word_of(band, _result_id) == 2, "the warm hit writes through"

    # THE RECORD (the docstring's account, never a hard pin): the
    # timing sweep, honestly named — the numbers ride the perf
    # docstring's D6 row; a regression shows there, not here.
    reps = 2000
    t0 = time.perf_counter()
    for _ in range(reps):
        step(band, steps_call, 0, 1)
    per_plain = (time.perf_counter() - t0) / reps
    t0 = time.perf_counter()
    for _ in range(reps):
        step_cached(band, steps_call, 0, 1, cache)
    per_cached = (time.perf_counter() - t0) / reps
    print(
        f"[D6 record] plain {per_plain * 1e6:.2f} us,"
        f" cached {per_cached * 1e6:.2f} us (the binding dominates; the C seat pins the win)"
    )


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
        0,
        100,
        1,
        n["id"],
        tmp["id"],  # 0: CALL isneg(n) -> tmp
        1,
        tmp["id"],
        9,
        14,  # 5: BRANCH tmp, then 9, else 14
        0,
        101,
        1,
        n["id"],
        tmp["id"],  # 9: CALL neg(n) -> tmp
        3,  # 14: RETURN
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
        0,
        100,
        1,
        n2["id"],
        t2["id"],  # 0: CALL isneg(n) -> tmp
        1,
        t2["id"],
        9,
        14,  # 5: BRANCH tmp, then 9, else 14
        0,
        101,
        1,
        n2["id"],
        t2["id"],  # 9: CALL neg(n) -> tmp
        3,  # 14: RETURN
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


def _compose(
    band: bytearray, frontier: int, name: bytes, steps: list[int]
) -> tuple[dict, int]:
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
        0,
        101,
        1,
        n["id"],
        tmp["id"],  # 0: CALL neg(n) -> tmp (slot)
        3,  # 5: RETURN — the answer is the word
    ]
    callee, frontier = _compose(band, frontier, b"neg_of_seven", callee_steps)

    # THE CALLER: one call step naming the CALLEE'S FACE id
    result, frontier = _make_value(band, frontier, 0)
    caller_steps = [
        0,
        callee["face_id"],
        1,
        n["id"],
        result["id"],  # 0: CALL the Face
        3,  # 5: RETURN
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
    assert ran["steps_run"] == 4, (
        f"4 steps through two streams — got {ran['steps_run']}"
    )
    # the callee answered -7 through the caller's result object
    assert _word_of(band, result["id"]) == (2**64 - 7) % 2**64, (
        "the callee's answer lands"
    )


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
        0,
        100,
        1,
        n["id"],
        result["id"],  # 0: CALL inc(n) -> result
        3,  # 5: RETURN
    ]
    callee, frontier = _compose(band, frontier, b"bump", edition_a_steps)

    # THE CALLER: names the callee's FACE — never an Impl
    caller_steps = [
        0,
        callee["face_id"],
        1,
        n["id"],
        result["id"],  # 0: CALL the Face
        3,  # 5: RETURN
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
        0,
        200,
        1,
        n["id"],
        result["id"],  # 0: CALL big(n) -> result
        3,  # 5: RETURN
    ]
    body = struct.pack(f"<{len(edition_b_steps)}Q", *edition_b_steps)
    made2 = edition_make(band, frontier, callee["face_id"], payload=body)
    assert made2 is not None, "the second edition lays beside the first"
    frontier = made2["frontier"]
    assert setup(band, frontier, 0x40000000), "the save names the new Impl"

    assert edition_move(band, callee["face_id"], made2["impl_id"]) is True, (
        "current moves"
    )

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
        0,
        9999,
        0,
        result["id"],  # CALL a Face that does not exist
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
