"""Round T1 — THE TIER: the promotion pipeline's proofs.

A hot composed Impl's step stream is emitted to x86_64 machine
code (compiler/tier.h), the binary laid beside the stream as a
new Impl edition, and the Face's current moves — the seamless
switch the bind law already promises (flow.md — The tier): the
run answers IDENTICALLY before and after the promotion; a
current move BACK makes the stream answer again (the bind law's
both directions).

The pieces (flow.md — The tier):

- THE HEAT: every run_of of a composed body counts — code.use.
  count +1 on the stream Impl, MONOTONIC (the Binary's +1/-1 pin
  pair is a holder count; this word is the run count).
- THE PROMOTION: flow.promote(face_id) — the driver checks the
  heat, emits the stream, lays the Binary (code.edition.bind
  names the origin Impl — the body addresses its stream bytes
  through it), edition.makes the native Impl (binary pair +
  tier.code.word 1), moves current.
- THE PROOF: the next run answers through the NATIVE path (the
  Impl carries the binary pair, the tier word is 1, current
  moved) — byte-identical answers.
- THE ROLLBACK: current moved back -> the stream answers again.

The band shape: the perf suite's pow256 fold (the FLOOR door
lowers it — lower.c is another round's surface), then a HOT
EDITION of the same Face laid with edition.make: the SAME stream
bytes and alias pairs as payload/words plus the code.use.count
word (the heat target — the lowering does not lay the word, the
edition does). current moves to the hot edition; the run count
grows its heat; the promote driver fires on it.

The T1 CUTS the proof documents (flow.md — The tier): the
promoted body has no composed callees (a CALL step whose target
is a Face id, not an operator slot 0..15, refuses the emit); the
emitted body's CALL steps call back into the floor's C bridge
(one native call per step — the operator door itself, its pin,
its page, its entry — the emit's win is the DISPATCH LOOP and
the per-step resolution overhead).
"""

from __future__ import annotations

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))  # the test helpers

from test_rxf_lower import _payload_off_of, build_lower_band
from test_rxf_perf import POW256, _bind_param

from pymergetic.rxf.intrinsic.band import save as band_save
from pymergetic.rxf.intrinsic.compiler import arch_x86_64
from pymergetic.rxf.intrinsic.core import len_get, word_get
from pymergetic.rxf.intrinsic.edition import make as edition_make
from pymergetic.rxf.intrinsic.edition import move as edition_move
from pymergetic.rxf.intrinsic.flow import compose_make, promote, run_of, value_make
from pymergetic.rxf.intrinsic.index import lookup

# the caps bits (types/object.h)
C2_ME = 0x01
C3_BAG_HEAD = 0x01
C3_BAG_COUNT = 0x02
C4_FACE_CURRENT = 0x04
C4_FACE_HEAD = 0x01
C4_IMPL_BIND = 0x20
C4_IMPL_PREV = 0x08
C7_ALIAS_COUNT = 0x20
C7_BINARY_COUNT = 0x04
C7_EDITION_BIND = 0x80
C7_USE_COUNT = 0x40
C8_TIER_CODE_WORD = 0x04


def _alias_pairs_of(band: bytearray, impl_off: int) -> tuple[int, bytes]:
    """The Impl's alias pair list: (the count, the pair bytes) —
    the span walk bit-map.md spells: the alias pairs ride after
    the last word, BEHIND the inherit/field pairs, the include
    ids and the binary pairs, in bit order. The payload start
    minus the alias span names where they stand."""
    count = word_get(band, impl_off, 7, C7_ALIAS_COUNT)
    if count is None or count == 0:
        return 0, b""
    end = _payload_off_of(band, impl_off)  # where the alias pairs end
    start = end - 16 * count
    return count, bytes(band[impl_off + start : impl_off + end])


def _pow256_band() -> tuple[bytearray, int, int, int, int]:
    """The pow256 fold lowered, then a HOT EDITION of its Face
    laid with edition.make (the same stream bytes + alias pairs +
    the heat word), current moved to it. Answers the band, the
    hot Impl's id, the Face's id, the frontier and the STREAM
    Impl's id (the frames' owner)."""
    band, frontier, module_id, _ = build_lower_band()
    from pymergetic.rxf.intrinsic.flow import lower

    made = lower(band, frontier, module_id, POW256)
    assert made is not None and made["refuse"] == 0, "pow256 lowers"
    frontier = made["frontier"]
    stream_impl = made["first_fn_impl_id"]
    impl_off = lookup(band, stream_impl)
    assert impl_off is not None

    # the Face: the Impl's version.impl.bind names it
    face_id = word_get(band, impl_off, 4, C4_IMPL_BIND)
    assert face_id is not None and face_id != 0

    # the stream bytes (the hot edition carries the same body)
    p_off = _payload_off_of(band, impl_off)
    stream_len = len_get(band, impl_off, 1)  # the payload length
    stream = bytes(band[impl_off + p_off : impl_off + p_off + stream_len])

    # the alias pairs (the hot body resolves the same slots)
    acount, apairs = _alias_pairs_of(band, impl_off)
    assert acount > 0, "the lowered stream carries its alias pairs"

    # THE HOT EDITION: same payload + same pairs + the heat word
    extra = [7, C7_ALIAS_COUNT, acount, 7, C7_USE_COUNT, 0]
    hot = edition_make(band, frontier, face_id, extra, stream, apairs)
    assert hot is not None, "the hot edition lays"
    frontier = hot["frontier"]
    hot_impl = hot["impl_id"]
    assert word_get(band, hot["impl_off"], 7, C7_USE_COUNT) == 0, "the heat word starts at 0"

    # current moves to the hot edition (the bind law's move)
    assert edition_move(band, face_id, hot_impl) is True, "current names the hot edition"
    assert band_save(band, frontier), "the save names the edition's objects"
    return band, hot_impl, face_id, frontier, stream_impl


def _tier_word(band: bytearray, impl_off: int) -> int | None:
    """The Impl's tier.code.word — None when the word is absent."""
    return word_get(band, impl_off, 8, C8_TIER_CODE_WORD)


def test_the_composed_run_counts_heat() -> None:
    """THE HEAT SIGNAL: every run_of of the composed body counts —
    code.use.count grows by exactly one per call (monotonic, the
    run count; the Binary's +1/-1 pin pair is another law)."""
    band, hot_impl, _face_id, _frontier, stream_impl = _pow256_band()
    hot_off = lookup(band, hot_impl)
    assert word_get(band, hot_off, 7, C7_USE_COUNT) == 0
    for n, heat in ((3, 1), (3, 2), (5, 3)):
        _bind_param(band, stream_impl, b"i", n)
        ran = run_of(band, hot_impl, None, 100_000, arch_x86_64)
        assert ran is not None and ran["last_word"] == 256**n % 2**64
        assert word_get(band, hot_off, 7, C7_USE_COUNT) == heat, (
            f"the heat counts every run: {heat}"
        )


def test_the_promotion_answers_identically() -> None:
    """THE PROMOTION PROOF: the hot body runs 1000 times (the heat
    grows), promote fires, the next run answers IDENTICALLY but
    through the native path — the native Impl carries the binary
    pair, tier.code.word is 1, current moved, and the answers
    match the stream's answers to the letter. The stream Impl's
    bytes never change."""
    band, hot_impl, face_id, frontier, stream_impl = _pow256_band()
    hot_off = lookup(band, hot_impl)
    stream_off = lookup(band, stream_impl)

    # the stream Impl's bytes are pinned (the never-change proof)
    s_off = _payload_off_of(band, stream_off)
    s_len = len_get(band, stream_off, 1)
    stream_before = bytes(band[stream_off + s_off : stream_off + s_off + s_len])

    # 1000 runs grow the heat past the threshold
    for _ in range(1000):
        _bind_param(band, stream_impl, b"i", 1)
        ran = run_of(band, hot_impl, None, 100_000, arch_x86_64)
        assert ran is not None and ran["last_word"] == 256
    assert word_get(band, hot_off, 7, C7_USE_COUNT) == 1000, "the heat crossed the threshold"

    # THE STREAM'S ANSWER (the before word): one more run
    _bind_param(band, stream_impl, b"i", 3)
    ran_stream = run_of(band, hot_impl, None, 100_000, arch_x86_64)
    assert ran_stream is not None and ran_stream["last_word"] == 256**3

    # THE PROMOTE: the driver fires
    got = promote(band, frontier, face_id, arch_x86_64)
    assert got is not None, "the promotion fires on the hot Face"
    native_impl = got["impl_id"]
    native_off = lookup(band, native_impl)
    assert native_off == got["impl_off"]

    # THE PIN: the native Impl carries the binary pair + the tier
    # word 1; current moved; the Binary names the origin
    assert word_get(band, native_off, 7, C7_BINARY_COUNT) == 1, "the binary pair word"
    assert _tier_word(band, native_off) == 1, "tier.code.word = 1 (native)"
    face_off = lookup(band, face_id)
    assert word_get(band, face_off, 4, C4_FACE_CURRENT) == native_impl, "current moved"
    binary_off = got["binary_off"]
    assert word_get(band, binary_off, 7, C7_EDITION_BIND) == hot_impl, (
        "the Binary names the origin Impl (code.edition.bind)"
    )

    # THE SAVE (the new objects resolve)
    assert band_save(band, got["frontier"]), "the save names the promotion's objects"

    # THE ANSWER: runs of the native Impl answer IDENTICALLY —
    # the runner recognizes the promoted shape (binary + tier 1)
    for n, want in ((3, 256**3), (5, 256**5 % 2**64), (8, 256**8 % 2**64)):
        _bind_param(band, stream_impl, b"i", n)
        ran_native = run_of(band, native_impl, None, 100_000, arch_x86_64)
        assert ran_native is not None and ran_native["ended"], f"pow256({n}) runs native"
        assert ran_native["last_word"] == want, (
            f"pow256({n}) native: {ran_native['last_word']} != {want}"
        )

    # the stream bytes never changed
    assert (
        bytes(band[stream_off + s_off : stream_off + s_off + s_len]) == stream_before
    ), "the stream Impl's bytes never change"


def test_the_rollback_makes_the_stream_answer_again() -> None:
    """THE ROLLBACK: current moved BACK -> the stream answers
    again (the bind law's both directions). After the promotion a
    current move back to the stream Impl makes the very next run
    walk the stream — the answers stay identical, the native
    Impl's tier word stays 1 (the BODY is native — the current
    move only picks which Impl a call binds)."""
    band, hot_impl, face_id, frontier, stream_impl = _pow256_band()
    from pymergetic.rxf.intrinsic.core import word_set

    # force the heat past the threshold (the run-of count is the
    # heat; one word_set is the same shape 1000 runs would make)
    assert word_set(band, lookup(band, hot_impl), 7, C7_USE_COUNT, 1000) is True
    got = promote(band, frontier, face_id, arch_x86_64)
    assert got is not None, "the promotion fires"
    native_impl = got["impl_id"]
    # the save: the pairs must name the promotion's objects (the
    # native run resolves them)
    assert band_save(band, got["frontier"]), "the save names the promotion's objects"

    # the native run answers
    _bind_param(band, stream_impl, b"i", 4)
    ran_native = run_of(band, native_impl, None, 100_000, arch_x86_64)
    assert ran_native is not None and ran_native["last_word"] == 256**4 % 2**64

    # THE ROLLBACK: current moves back to the stream Impl
    assert edition_move(band, face_id, hot_impl) is True, "current moves back"

    # the stream answers again — IDENTICALLY
    _bind_param(band, stream_impl, b"i", 4)
    ran_stream = run_of(band, hot_impl, None, 100_000, arch_x86_64)
    assert ran_stream is not None and ran_stream["ended"], "the stream answers again"
    assert ran_stream["last_word"] == 256**4 % 2**64, "the rolled-back stream answers identically"
    # the native Impl's tier word stays 1 — the BODY is native
    assert _tier_word(band, lookup(band, native_impl)) == 1


def test_the_promote_refuses_a_cold_face() -> None:
    """The driver is a POLICY door: a Face whose Impl has not
    crossed the heat threshold refuses (no emit, no edition, no
    current move — the band keeps its answers)."""
    band, hot_impl, face_id, frontier, _stream_impl = _pow256_band()
    cold = promote(band, frontier, face_id, arch_x86_64)
    assert cold is None, "a cold Face refuses the promotion"

    # heat below the threshold still refuses
    from pymergetic.rxf.intrinsic.core import word_set

    assert word_set(band, lookup(band, hot_impl), 7, C7_USE_COUNT, 999) is True
    still = promote(band, frontier, face_id, arch_x86_64)
    assert still is None, "999 runs is below the 1000 threshold"


def test_the_promote_refuses_twice() -> None:
    """After one promotion the Face's current names the native
    Impl — a second promote refuses (the current Impl carries a
    binary: promoted, the driver's own check)."""
    band, hot_impl, face_id, frontier, _stream_impl = _pow256_band()
    from pymergetic.rxf.intrinsic.core import word_set

    assert word_set(band, lookup(band, hot_impl), 7, C7_USE_COUNT, 1000) is True
    first = promote(band, frontier, face_id, arch_x86_64)
    assert first is not None
    second = promote(band, first["frontier"], face_id, arch_x86_64)
    assert second is None, "a second promotion on the same Face refuses"


def test_the_native_callee_runs_from_a_stream() -> None:
    """THE SEAMLESS SWITCH FROM THE STREAM SIDE: a STREAM caller
    whose CALL names a promoted Face runs the callee natively —
    the live bind recognizes the promoted Impl, the argv words
    cross through the frames' owner, the answer lands in the
    caller's result object."""
    band, hot_impl, face_id, frontier, _stream_impl = _pow256_band()
    from pymergetic.rxf.intrinsic.core import measure, word_set

    # promote the callee
    assert word_set(band, lookup(band, hot_impl), 7, C7_USE_COUNT, 1000) is True
    got = promote(band, frontier, face_id, arch_x86_64)
    assert got is not None
    frontier = got["frontier"]

    # THE CALLER: a composed function whose one CALL step names
    # the promoted Face — the stream runs it through the live
    # bind (the promoted callee enters natively)
    made3 = value_make(band, frontier, 3)
    assert made3 is not None
    frontier = made3["frontier"]
    made0 = value_make(band, frontier, 0)
    assert made0 is not None
    frontier = made0["frontier"]
    # one CALL step + one RETURN: target = the Face id, argc 1,
    # the argument object, the result object
    words = [0, face_id, 1, made3["id"], made0["id"], 3]
    caller = compose_make(band, frontier, b"caller", words)
    assert caller is not None, "the caller lays"
    frontier = caller["impl_off"] + measure(band, caller["impl_off"])

    # save so the caller resolves
    assert band_save(band, frontier), "the save names the caller's objects"

    ran = run_of(band, caller["impl_id"], None, 100_000, arch_x86_64)
    assert ran is not None and ran["ended"], "the caller runs"
    # the callee's answer landed in the result object
    r_off = lookup(band, made0["id"])
    r_at = r_off + _payload_off_of(band, r_off)
    got_word = int.from_bytes(band[r_at : r_at + 8], "little")
    assert got_word == 256**3, (
        f"the promoted callee answered through the stream caller: {got_word}"
    )
