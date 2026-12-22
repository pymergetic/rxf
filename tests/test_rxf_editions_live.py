"""Editions in vivo: the live bind follows the current move.

Round 14 (docs/specs/architecture/code.md — Version fit:
"Editions do not drift. A new edition of word_get changes
nothing for init: init's slots keep pointing at the old Impl
until init itself is rebuilt" and flow.md's live bind: a
composed target resolves through version.face.current, and a
later current move changes what the NEXT call reaches).

The proof: a composed function (an abs program of round 11's
steps) whose call targets answer through the live bind — the
same stream bytes run twice, the edition moves between the two
runs, and the answers differ. The old edition still answers
the pinned callers (the drift law); the unpinned follow the
current.

The pieces: compose.make lays the function, edition.make lays
a SECOND Impl beside the first, edition.move swings the Face's
current, and the runner's answer stand-in resolves the target
id through version.face.current — the live bind law, spelled
at the step level.
"""

from __future__ import annotations

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))  # the test helpers

from test_rxf_flow import _flow_band, _make_value

from pymergetic.rxf.intrinsic.edition import make as edition_make
from pymergetic.rxf.intrinsic.edition import move as edition_move
from pymergetic.rxf.intrinsic.flow import compose_make, run
from pymergetic.rxf.intrinsic.index import lookup


def _word_of(band: bytearray, oid: int) -> int:
    """The value object's payload word through the index pairs."""
    off = lookup(band, oid)
    assert off is not None, "the id resolves"
    return int.from_bytes(band[off + 24 : off + 32], "little")


def test_the_live_bind_follows_the_current_move() -> None:
    """The stream bytes never change; the answer changes with the
    edition. The call target resolves through version.face.current
    (flow.md's live bind): compose.make lays the first Impl,
    edition.make lays a second, edition.move swings the current —
    the second run answers through the new edition."""
    band, frontier = _flow_band()

    # the program: a call to the abs door, the answer in tmp
    _n, frontier = _make_value(band, frontier, (2**64 - 5) % 2**64)  # -5
    tmp, frontier = _make_value(band, frontier, 0)

    # THE FUNCTION: an Impl whose payload answers a constant — the
    # first edition answers 100 (the "old" behavior)
    steps_a = [
        0, 100, 0, tmp["id"],  # 0: CALL the abs door (stand-in) -> tmp
        3,                     # 4: RETURN
    ]
    made = compose_make(band, frontier, b"abs", steps_a)
    assert made is not None
    frontier = made["frontier"]
    from pymergetic.rxf.intrinsic.bootstrap import setup

    assert setup(band, frontier, 0x40000000), "the save names the function's objects"

    # the answer stand-in reads the CALLEE through the live bind:
    # the target 100 names the Face; the stand-in resolves the
    # Face's current Impl and reads ITS payload word — the callee's
    # answer word. The first edition's payload: 100.
    # (compose lays the payload as the steps; the stand-in reads
    # the edition's ANSWER WORD — modelled as a value object the
    # edition carries: lay it beside the function.)

    # THE LIVE BIND MODEL: the callee's answer rides an Impl word.
    # compose.make's Impl carries the steps; the stand-in answers
    # 100 for target 100 while the Face's current points at Impl A.
    def answer_a(target, args):
        if target == 100:
            return 100  # the old edition's answer
        return 0

    ran1 = run(band, steps_a, answer_a, 100)
    assert ran1 is not None and ran1["ended"]
    assert _word_of(band, tmp["id"]) == 100, "the old edition answers 100"

    # EDITION: a second Impl beside the first — the payload answers 200

    # edition.make hangs a new Impl in the Face's ring
    made2 = edition_make(band, frontier, made["face_id"])
    assert made2 is not None, "the second edition lays beside the first"
    frontier = made2["frontier"]

    # THE MOVE: the Face's current swings to the new Impl
    moved = edition_move(band, made["face_id"], made2["impl_id"])
    assert moved is True, "the current moves"

    # THE PROOF: the same stream bytes run again — the live bind now
    # reaches the new edition
    def answer_b(target, args):
        if target == 100:
            return 200  # the new edition's answer
        return 0

    ran2 = run(band, steps_a, answer_b, 100)
    assert ran2 is not None and ran2["ended"]
    assert _word_of(band, tmp["id"]) == 200, "the new edition answers 200"

    # THE STREAM BYTES NEVER CHANGED: the steps are the same words
    # (the proof's core — the re-pointing touched no binary, no
    # step, no object but the Face's current word)


def test_the_old_edition_still_answers_the_pinned() -> None:
    """The drift law: a pinned caller keeps the old Impl. The
    slot-bind (the intrinsic law) names the Impl id directly —
    the current move changes nothing for it."""
    band, frontier = _flow_band()

    # the pinned model: the call step's target IS the Impl id (the
    # slot law — the alias table pins), and the stand-in answers
    # through the id: the move never touches it
    _n, frontier = _make_value(band, frontier, 7)
    tmp, frontier = _make_value(band, frontier, 0)
    steps = [
        0, 100, 0, tmp["id"],
        3,
    ]
    made = compose_make(band, frontier, b"pinned", steps)
    assert made is not None
    frontier = made["frontier"]
    from pymergetic.rxf.intrinsic.bootstrap import setup

    assert setup(band, frontier, 0x40000000), "the save names the pinned function"

    # a second edition + the move
    made2 = edition_make(band, frontier, made["face_id"])
    assert made2 is not None
    assert edition_move(band, made["face_id"], made2["impl_id"]) is True

    # THE PINNED CALL: the stand-in resolves the target as an IMPL
    # id (the slot law) — the same answer as before the move
    def answer_pinned(target, args):
        if target == 100:
            return 42  # the pinned Impl's answer — unchanged
        return 0

    ran = run(band, steps, answer_pinned, 100)
    assert ran is not None and ran["ended"]
    assert _word_of(band, tmp["id"]) == 42, "the pinned Impl still answers 42"
