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

ROUND T2 — THE TIER REMAINDER (the cuts closed): the promoted
body CALLS composed callees (the bridge's composed fork — the
live bind every call, the argv bind through the callee's param
frames, the callee's own shape: stream through the runner's
loop, promoted through the native entry); tier.code.word 2
(AUTO) becomes a real policy the driver reads (the word names
who may pull the trigger; heat still gates); the promotion
driver answers the arch law (x86_64 only this round — the honest
cut, flow.md). The proofs:

- THE COMPOSED CALL: a promoted caller whose CALL names a
  composed Face answers byte-identically to the stream path;
  promoting the CALLEE keeps the answers (the promoted caller
  enters the native callee); moving the callee's current BACK
  makes the caller follow the live bind again (the seamless
  switch in both directions).
- THE AUTO POLICY: tier word 2 + heat past the threshold
  promotes on the driver's pass; tier word 1 never re-promotes;
  tier 0/absent without heat refuses.
- THE ARCH LAW: a promote for a non-x86_64 arch refuses before
  anything is laid.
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
    # ROUND S6 — THE EMIT READS THE NAME: the promote resolves the
    # arch word to its object's NAME — lay the aarch64 and wasm32
    # arch objects beside the build's x86_64 one (ids 41/42, the
    # seed's words; the mint sits at 100, above them)
    from pymergetic.rxf.intrinsic.band import write as band_write
    from pymergetic.rxf.intrinsic.core import make as core_make
    from pymergetic.rxf.intrinsic.flow import lower

    for oid, name in ((41, b"aarch64"), (42, b"wasm32")):
        obj = core_make({"name": name, "words": [(2, 0x01, oid)]})
        _, frontier = band_write(band, frontier, obj)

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
    assert word_get(band, hot["impl_off"], 7, C7_USE_COUNT) == 0, (
        "the heat word starts at 0"
    )

    # current moves to the hot edition (the bind law's move)
    assert edition_move(band, face_id, hot_impl) is True, (
        "current names the hot edition"
    )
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
    assert word_get(band, hot_off, 7, C7_USE_COUNT) == 1000, (
        "the heat crossed the threshold"
    )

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
        assert ran_native is not None and ran_native["ended"], (
            f"pow256({n}) runs native"
        )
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
    assert ran_stream["last_word"] == 256**4 % 2**64, (
        "the rolled-back stream answers identically"
    )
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


# ------------------------------------------------------------------
# ROUND T2 — the tier remainder: the composed call, the auto policy
# ------------------------------------------------------------------


def _heat_and_promote(
    band: bytearray, hot_impl: int, face_id: int, frontier: int
) -> dict | None:
    """The fast promote: force the heat past the threshold (one
    word_set is the shape 1000 runs would make — the same law
    test_the_rollback spells) and fire the driver."""
    from pymergetic.rxf.intrinsic.core import word_set

    assert word_set(band, lookup(band, hot_impl), 7, C7_USE_COUNT, 1000) is True
    return promote(band, frontier, face_id, arch_x86_64)


def test_the_promoted_caller_calls_a_composed_callee() -> None:
    """THE COMPOSED CALL, THE FIRST HALF (T2 — cut (a) closed): a
    PROMOTED caller whose CALL step names a composed Face
    answers byte-identically to the stream path — the emit no
    longer refuses the Face-id target, the bridge performs the
    live bind, the argv words cross through the callee's param
    frames, and the callee's stream runs through the runner's
    own loop. The promoted caller's own bytes never change."""
    band, _hot_impl, face_id, frontier, stream_impl = _pow256_band()
    from pymergetic.rxf.intrinsic.core import measure

    # THE CALLER: a composed body whose one CALL names the callee
    # Face — laid first (compose_make names its own Face), then a
    # HOT EDITION of the caller's Face carrying the SAME stream
    # bytes plus the heat word (the shape the promote driver
    # reads — the lowering lays no use.count, the edition does)
    made3 = value_make(band, frontier, 3)
    assert made3 is not None
    frontier = made3["frontier"]
    made0 = value_make(band, frontier, 0)
    assert made0 is not None
    frontier = made0["frontier"]
    # the caller's body: CALL callee(3) -> result; RETURN
    words = [0, face_id, 1, made3["id"], made0["id"], 3]
    caller = compose_make(band, frontier, b"pcaller", words)
    assert caller is not None, "the caller lays"
    c_off = caller["impl_off"]
    frontier = c_off + measure(band, c_off)
    assert band_save(band, frontier), "the save names the caller's objects"
    # the hot edition of the caller: same stream, the heat word
    c_stream = bytes(
        band[
            c_off + _payload_off_of(band, c_off) : c_off
            + _payload_off_of(band, c_off)
            + 6 * 8
        ]
    )
    hot_caller = edition_make(
        band, frontier, caller["face_id"], [7, C7_USE_COUNT, 0], c_stream, b""
    )
    assert hot_caller is not None, "the caller's hot edition lays"
    frontier = hot_caller["frontier"]
    hot_caller_id = hot_caller["impl_id"]
    assert edition_move(band, caller["face_id"], hot_caller_id) is True, (
        "current names the hot caller"
    )

    # THE STREAM PATH'S ANSWER (the before word): the caller runs
    # through the interpreter — the live bind rides the runner
    assert band_save(band, frontier), "the save names the caller's objects"
    _bind_param(band, stream_impl, b"i", 3)
    ran_stream = run_of(band, hot_caller_id, None, 100_000, arch_x86_64)
    assert ran_stream is not None and ran_stream["ended"], "the stream caller runs"
    assert ran_stream["last_word"] == 256**3, "the stream path answers pow256(3)"

    # THE PROMOTION of the CALLER: the driver fires on the hot
    # caller (the emit must ACCEPT the Face-id CALL target — cut
    # (a)'s whole point)
    got = _heat_and_promote(band, hot_caller_id, caller["face_id"], frontier)
    assert got is not None, "the promotion fires on the composed-callee caller"
    native_caller = got["impl_id"]
    frontier = got["frontier"]
    assert band_save(band, frontier), "the save names the promotion's objects"

    # THE NATIVE PATH'S ANSWER: the promoted caller passes the
    # ARGUMENT OBJECT (not a constant): rewriting its word makes
    # the caller compute pow256(n) for each n — the argv words
    # cross through the callee's param frames on every call (the
    # live data the bridge re-reads per call)
    arg_off = lookup(band, made3["id"])
    arg_at = arg_off + _payload_off_of(band, arg_off)
    for n, want in ((3, 256**3), (5, 256**5 % 2**64), (8, 256**8 % 2**64)):
        band[arg_at : arg_at + 8] = n.to_bytes(8, "little")
        ran_native = run_of(band, native_caller, None, 100_000, arch_x86_64)
        assert ran_native is not None and ran_native["ended"], (
            f"pow256({n}) runs native"
        )
        assert ran_native["last_word"] == want, (
            f"pow256({n}) native: {ran_native['last_word']} != {want}"
        )


def test_the_promoted_caller_follows_the_callees_editions() -> None:
    """THE COMPOSED CALL, BOTH DIRECTIONS (T2): after the caller's
    promotion, promoting the CALLEE keeps the answers (the
    promoted caller enters the native callee through the bridge),
    and moving the callee's current BACK makes the caller follow
    the live bind again — the seamless switch holds on the callee
    side too, the caller's bytes never change through any of it
    (the re-point law: version.face.current is read EVERY call,
    never cached in the bytes)."""
    band, hot_impl, face_id, frontier, stream_impl = _pow256_band()
    from pymergetic.rxf.intrinsic.core import measure

    # lay the caller (a composed body calling the callee Face)
    made3 = value_make(band, frontier, 3)
    assert made3 is not None
    frontier = made3["frontier"]
    made0 = value_make(band, frontier, 0)
    assert made0 is not None
    frontier = made0["frontier"]
    words = [0, face_id, 1, made3["id"], made0["id"], 3]
    caller = compose_make(band, frontier, b"pcaller2", words)
    assert caller is not None
    c_off = caller["impl_off"]
    frontier = c_off + measure(band, c_off)
    assert band_save(band, frontier), "the save names the caller's objects"
    # the hot edition of the caller (the heat word the driver reads)
    c_stream = bytes(
        band[
            c_off + _payload_off_of(band, c_off) : c_off
            + _payload_off_of(band, c_off)
            + 6 * 8
        ]
    )
    hot_caller = edition_make(
        band, frontier, caller["face_id"], [7, C7_USE_COUNT, 0], c_stream, b""
    )
    assert hot_caller is not None, "the caller's hot edition lays"
    frontier = hot_caller["frontier"]
    hot_caller_id = hot_caller["impl_id"]
    assert edition_move(band, caller["face_id"], hot_caller_id) is True, (
        "current names the hot caller"
    )

    # promote the CALLER first
    got = _heat_and_promote(band, hot_caller_id, caller["face_id"], frontier)
    assert got is not None, "the caller promotes"
    native_caller = got["impl_id"]
    frontier = got["frontier"]

    # promote the CALLEE too (the hot pow256 edition)
    got2 = _heat_and_promote(band, hot_impl, face_id, frontier)
    assert got2 is not None, "the callee promotes"
    native_callee = got2["impl_id"]
    frontier = got2["frontier"]
    assert band_save(band, frontier), "the save names both promotions' objects"

    # THE NATIVE-CALLEE ANSWER: the promoted caller enters the
    # native callee through the bridge's fork
    _bind_param(band, stream_impl, b"i", 3)
    ran = run_of(band, native_caller, None, 100_000, arch_x86_64)
    assert ran is not None and ran["ended"], "the promoted caller runs"
    assert ran["last_word"] == 256**3, (
        "the native callee answered through the promoted caller"
    )

    # THE CALLEE'S ROLLBACK: current moves BACK to the hot stream
    # edition — the promoted caller follows the live bind again
    # (the callee's stream answers, the caller's bytes unchanged)
    assert edition_move(band, face_id, hot_impl) is True, (
        "the callee's current moves back"
    )
    _bind_param(band, stream_impl, b"i", 3)
    ran2 = run_of(band, native_caller, None, 100_000, arch_x86_64)
    assert ran2 is not None and ran2["ended"], (
        "the caller runs after the callee's rollback"
    )
    assert ran2["last_word"] == 256**3, "the stream callee answers identically again"

    # and forward once more — the switch is seamless both ways
    assert edition_move(band, face_id, native_callee) is True, (
        "the callee's current moves again"
    )
    _bind_param(band, stream_impl, b"i", 3)
    ran3 = run_of(band, native_caller, None, 100_000, arch_x86_64)
    assert ran3 is not None and ran3["last_word"] == 256**3, (
        "the native callee answers again"
    )


def test_the_auto_word_promotes_on_the_drivers_pass() -> None:
    """THE AUTO POLICY (T2 — cut (b) closed): tier.code.word 2 on
    a hot composed Impl means the driver's pass may fire without
    an explicit caller's intent — the promote door (the driver's
    own pass, flow.md) reads the word and proceeds. The word does
    NOT bypass heat: a tier-2 Impl below the threshold refuses
    exactly like a tier-0 one."""
    band, hot_impl, face_id, frontier, stream_impl = _pow256_band()
    from pymergetic.rxf.intrinsic.core import word_set

    # THE WORD: a fresh AUTO EDITION of the same Face — the same
    # stream bytes and alias pairs plus tier.code.word 2 and the
    # heat word (the word rides the edition's extra words; the
    # stream edition keeps its own bytes)
    h_off = lookup(band, hot_impl)
    p_off = _payload_off_of(band, h_off)
    s_len = len_get(band, h_off, 1)
    stream = bytes(band[h_off + p_off : h_off + p_off + s_len])
    acount, apairs = _alias_pairs_of(band, h_off)
    auto = edition_make(
        band,
        frontier,
        face_id,
        [7, C7_ALIAS_COUNT, acount, 7, C7_USE_COUNT, 0, 8, C8_TIER_CODE_WORD, 2],
        stream,
        apairs,
    )
    assert auto is not None, "the auto edition lays"
    frontier = auto["frontier"]
    auto_impl = auto["impl_id"]
    assert edition_move(band, face_id, auto_impl) is True, (
        "current names the auto edition"
    )
    assert band_save(band, frontier), "the save names the auto edition's objects"

    # below the threshold: the auto word does not bypass heat
    cold = promote(band, frontier, face_id, arch_x86_64)
    assert cold is None, "a tier-2 Impl without heat refuses"

    # past the threshold: the driver's pass fires
    assert word_set(band, lookup(band, auto_impl), 7, C7_USE_COUNT, 1000) is True
    got = promote(band, frontier, face_id, arch_x86_64)
    assert got is not None, "the auto word promotes on the driver's pass"
    native_impl = got["impl_id"]
    native_off = lookup(band, native_impl)

    # the promotion laid the native edition (tier word 1, current moved)
    assert _tier_word(band, native_off) == 1, "the native edition carries tier word 1"
    face_off = lookup(band, face_id)
    assert word_get(band, face_off, 4, C4_FACE_CURRENT) == native_impl, "current moved"
    assert band_save(band, got["frontier"]), "the save names the promotion's objects"

    # THE ANSWER stays byte-identical
    _bind_param(band, stream_impl, b"i", 4)
    ran = run_of(band, native_impl, None, 100_000, arch_x86_64)
    assert ran is not None and ran["last_word"] == 256**4 % 2**64


def test_the_tier_one_mark_never_re_promotes() -> None:
    """THE ALREADY-NATIVE MARK (T2): tier.code.word 1 on the
    current Impl refuses the driver — the word is the mark of an
    ALREADY-native body (or an explicit keep-native intent), the
    driver never re-promotes it. A second promote on a promoted
    Face refuses (T1's law), and a hand-laid tier-1 stream Impl
    refuses the same way."""
    band, hot_impl, face_id, frontier, _stream_impl = _pow256_band()

    # the normal T1 shape: promote once, the second refuses
    got = _heat_and_promote(band, hot_impl, face_id, frontier)
    assert got is not None
    second = promote(band, got["frontier"], face_id, arch_x86_64)
    assert second is None, "a second promotion on the same Face refuses"

    # THE HAND-LAID MARK: a fresh edition carrying tier word 1
    # (a band the operator laid: the word names the native body)
    # — the driver reads the word and refuses
    band2, hot_impl2, face_id2, frontier2, stream_impl2 = _pow256_band()
    h2 = lookup(band2, hot_impl2)
    p2 = _payload_off_of(band2, h2)
    s2 = len_get(band2, h2, 1)
    stream2 = bytes(band2[h2 + p2 : h2 + p2 + s2])
    ac2, ap2 = _alias_pairs_of(band2, h2)
    marked = edition_make(
        band2,
        frontier2,
        face_id2,
        [7, C7_ALIAS_COUNT, ac2, 7, C7_USE_COUNT, 1000, 8, C8_TIER_CODE_WORD, 1],
        stream2,
        ap2,
    )
    assert marked is not None, "the tier-1 edition lays"
    frontier2 = marked["frontier"]
    assert edition_move(band2, face_id2, marked["impl_id"]) is True
    assert band_save(band2, frontier2), "the save names the marked edition"
    refused = promote(band2, frontier2, face_id2, arch_x86_64)
    assert refused is None, "a tier-1 Impl never re-promotes"

    # the stream keeps its answers through the refusal (the band
    # did not move)
    _bind_param(band2, stream_impl2, b"i", 3)
    ran = run_of(band2, hot_impl2, None, 100_000, arch_x86_64)
    assert ran is not None and ran["last_word"] == 256**3


def test_the_promote_fires_for_the_second_arch() -> None:
    """THE ARCH FORK (T3 — the second back end): a promote naming
    aarch64 (arch 41) fires on the python seat too — the driver
    LAYS the native edition (the Binary's arch word is 41, tier
    word 1, current moved) exactly the x86_64 law spells. The
    body's EXECUTION is the aarch64 seat's own proof
    (tests/test_rxf_tier_aarch64.py under qemu) — this host is
    x86_64, so the run never enters the aarch64 bytes; the
    ROLLBACK moves current back and the stream answers again
    (the bind law's both directions, the honest host cut)."""
    from pymergetic.rxf.intrinsic.compiler import arch_aarch64

    band, hot_impl, face_id, frontier, stream_impl = _pow256_band()
    from pymergetic.rxf.intrinsic.core import word_set

    assert word_set(band, lookup(band, hot_impl), 7, C7_USE_COUNT, 1000) is True

    # THE SECOND ARCH: the aarch64 promote lays
    got = promote(band, frontier, face_id, arch_aarch64)
    assert got is not None, "the aarch64 promote fires (the second arch)"
    native_impl = got["impl_id"]
    native_off = lookup(band, native_impl)
    assert _tier_word(band, native_off) == 1, "tier.code.word = 1 (native)"
    face_off = lookup(band, face_id)
    assert word_get(band, face_off, 4, C4_FACE_CURRENT) == native_impl, "current moved"
    binary_off = got["binary_off"]
    assert word_get(band, binary_off, 7, 0x08) == arch_aarch64, (
        "the Binary's arch word is aarch64"
    )
    assert band_save(band, got["frontier"]), (
        "the save names the aarch64 promotion's objects"
    )

    # THE ROLLBACK: current moves BACK — the stream answers again
    # (this x86_64 host never enters the aarch64 bytes; the bind
    # law's both directions is the proof the seat can run)
    assert edition_move(band, face_id, hot_impl) is True, "current moves back"
    _bind_param(band, stream_impl, b"i", 3)
    ran = run_of(band, hot_impl, None, 100_000, arch_x86_64)
    assert ran is not None and ran["last_word"] == 256**3, (
        "the rolled-back stream answers identically"
    )
    assert _tier_word(band, native_off) == 1, "the native edition's tier word stays 1"


def test_the_promote_lays_the_wasm32_module() -> None:
    """THE THIRD ARCH (W3 — the trilogy closed): a promote naming
    wasm32 (arch 42) LAYS a module — the Binary's payload IS a
    wasm module (the module envelope: the magic 00 61 73 6d, the
    type/import/function/memory/export/code sections), tier word
    1, current moved. The module's EXECUTION is the wasm seat's
    own proof (tests/test_rxf_tier_wasm.py under node); this
    host never enters the module's bytes — the LAY is the proof
    here, plus the ROLLBACK moving current back so the stream
    answers again (the bind law's both directions)."""
    from pymergetic.rxf.intrinsic.compiler import arch_wasm32

    band, hot_impl, face_id, frontier, stream_impl = _pow256_band()
    from pymergetic.rxf.intrinsic.core import word_set

    assert word_set(band, lookup(band, hot_impl), 7, C7_USE_COUNT, 1000) is True

    # THE THIRD ARCH: the wasm32 promote lays the module
    got = promote(band, frontier, face_id, arch_wasm32)
    assert got is not None, "the wasm32 promote fires (the third arch)"
    native_impl = got["impl_id"]
    native_off = lookup(band, native_impl)
    assert _tier_word(band, native_off) == 1, "tier.code.word = 1 (native)"
    face_off = lookup(band, face_id)
    assert word_get(band, face_off, 4, C4_FACE_CURRENT) == native_impl, "current moved"
    binary_off = got["binary_off"]
    assert word_get(band, binary_off, 7, 0x08) == arch_wasm32, (
        "the Binary's arch word is wasm32"
    )
    assert band_save(band, got["frontier"]), (
        "the save names the wasm32 promotion's objects"
    )

    # THE MODULE ENVELOPE: the Binary's payload is a wasm module
    #   magic 00 61 73 6d 01 00 00 00; the sections in order:
    #   type(1), import(2), function(3), memory(5), export(7),
    #   code(10); the export "f" names the entry
    from pymergetic.rxf.intrinsic.core import len_get

    payload_len = len_get(band, binary_off, 1)
    p_off = _payload_off_of(band, binary_off)
    payload = bytes(band[binary_off + p_off : binary_off + p_off + 256])
    assert payload_len is not None and payload_len >= 8
    assert payload[:8] == b"\x00asm\x01\x00\x00\x00", "the module magic"
    at = 8
    sections = []
    while at < len(payload) - 1:
        section_id = payload[at]
        size = 0
        shift = 0
        at += 1
        for _ in range(5):
            if at >= len(payload):
                break
            byte = payload[at]
            at += 1
            size |= (byte & 0x7F) << shift
            shift += 7
            if byte & 0x80 == 0:
                break
        sections.append(section_id)
        at += size
        if len(sections) > 8:
            break
    assert sections[0] == 1, "the type section leads"
    assert 2 in sections, "the import section exists (the door imports)"
    assert 5 in sections, "the memory section exists (the band rides it)"
    assert 10 in sections, "the code section exists"

    # THE ROLLBACK: current moves BACK — the stream answers again
    assert edition_move(band, face_id, hot_impl) is True, "current moves back"
    _bind_param(band, stream_impl, b"i", 3)
    ran = run_of(band, hot_impl, None, 100_000, arch_x86_64)
    assert ran is not None and ran["last_word"] == 256**3, (
        "the rolled-back stream answers identically"
    )
    assert _tier_word(band, native_off) == 1, "the native edition's tier word stays 1"
