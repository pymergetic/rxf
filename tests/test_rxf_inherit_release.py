"""Round IN — THE RELEASE TRANSACTION: the inheritance mirror.

The release door (edition.release) grows the transaction's other
side: a releasing Impl that CARRIES bases is a derived edition
going away — every base's inherit.reverse.count DECREMENTS first
(all verified, all decremented, THEN the ring unhook — a failure
mid-walk undoes the decrements already written and refuses; the
band never keeps a half release).

THE LAWS PROVEN HERE:

- THE DECREMENT: lower a band with `class Base` + `class Echo(Base)`;
  release Echo — Base's inherit.reverse.count reads 0 after (it
  read 1 before), the ring unhooked, the Face's count dropped.
- THE GUARDS: an Impl others point at still refuses (reverse != 0,
  the old law); the live edition still never releases; a corrupt
  band (the base's reverse hand-set below the derived count's
  truth) refuses — the undo leaves the counts as they were.
- THE MULTI-BASE SHAPE: `class Dual(Base, Echo)` releases — BOTH
  bases decrement (the transaction's own pass).
"""

from __future__ import annotations

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))  # the test helpers

from test_rxf_lower import build_lower_band

from pymergetic.rxf.intrinsic.core import word_get, word_set
from pymergetic.rxf.intrinsic.edition import release as edition_release
from pymergetic.rxf.intrinsic.flow import lower
from pymergetic.rxf.intrinsic.index import lookup

C3_BASES = 0x40  # inherit.bases.count
C3_REVERSE = 0x80  # inherit.reverse.count
C4_FACE_COUNT = 0x02  # version.face.count

INHERIT_TEXT = b'''"""Inherit."""

from pymergetic.rxf.types.uint import u32

class Base:
    u32 a

class Echo(Base):
    u32 b

class Dual(Base, Echo):
    u32 c
'''


def _face_impl(band: bytearray, module_id: int, name: bytes) -> int:
    """The module child Face's live Impl id, by name."""
    from pymergetic.rxf.intrinsic.core import bytes_get, bytes_name

    moff = lookup(band, module_id)
    cur = word_get(band, moff, 3, 0x01)
    for _ in range(word_get(band, moff, 3, 0x02)):
        coff = lookup(band, cur)
        if bytes_get(band, coff, bytes_name) == name:
            return word_get(band, coff, 4, 0x04)
        cur = word_get(band, coff, 3, 0x08)
    raise AssertionError(f"the Face {name!r} does not hang under the module")


def _lowered_band() -> tuple[bytearray, int, int]:
    """A band with the inheritance family lowered; answers
    (band, module id, frontier)."""
    band, frontier, module_id, _ = build_lower_band()
    made = lower(band, frontier, module_id, INHERIT_TEXT)
    assert made is not None, "the C door answers"
    assert made["refuse"] == 0, f"the C door lowers the inheritance text: {made['refuse']}"
    return band, module_id, made["frontier"]


def _make_releasable(band: bytearray, module_id: int, name: bytes, frontier: int) -> int:
    """The class lowering makes every Impl the CURRENT edition of
    its Face (the one-Impl ring) — and the live edition never
    releases (the old law). The release transaction's own proof
    needs a NON-current derived Impl: lay a fresh edition under
    the Face, swing the current onto it, then the ORIGINAL Impl
    (the one that carries the bases pairs) may release."""
    from pymergetic.rxf.intrinsic.edition import make as edition_make
    from pymergetic.rxf.intrinsic.edition import move as edition_move

    impl_id = _face_impl(band, module_id, name)
    dual_off = lookup(band, impl_id)
    face_id = word_get(band, dual_off, 4, 0x20)  # version.impl.bind
    made = edition_make(band, frontier, face_id)
    assert made is not None, "the second edition lays beside the first"
    moved = edition_move(band, face_id, made["impl_id"])
    assert moved is not None and moved, "the current swings to the fresh edition"
    return made["frontier"]


def test_release_decrements_every_base() -> None:
    """THE DECREMENT: releasing Dual drops BOTH bases' reverse
    counts (Base 2 -> 1, Echo 1 -> 0) in the same transaction as
    the unhook."""
    band, module_id, frontier = _lowered_band()
    base_impl = _face_impl(band, module_id, b"base")
    echo_impl = _face_impl(band, module_id, b"echo")
    dual_impl = _face_impl(band, module_id, b"dual")

    assert word_get(band, lookup(band, base_impl), 3, C3_REVERSE) == 2
    assert word_get(band, lookup(band, echo_impl), 3, C3_REVERSE) == 1

    _make_releasable(band, module_id, b"dual", frontier)
    assert edition_release(band, dual_impl) is True, "the derived release answers"

    assert word_get(band, lookup(band, base_impl), 3, C3_REVERSE) == 1, (
        "Base's reverse dropped by one"
    )
    assert word_get(band, lookup(band, echo_impl), 3, C3_REVERSE) == 0, (
        "Echo's reverse dropped to zero"
    )
    # the bases count stays on the released Impl (the record of what
    # it was; the ring words unhooked)
    assert word_get(band, lookup(band, dual_impl), 3, C3_BASES) == 2


def test_release_then_the_base_frees() -> None:
    """THE LADDER: after the derived editions release, the BASE
    itself frees (its reverse reads 0 now) — the inheritance
    axis never pins a base forever."""
    band, module_id, frontier = _lowered_band()
    base_impl = _face_impl(band, module_id, b"base")
    echo_impl = _face_impl(band, module_id, b"echo")
    dual_impl = _face_impl(band, module_id, b"dual")

    _make_releasable(band, module_id, b"dual", frontier)
    assert edition_release(band, dual_impl) is True
    _make_releasable(band, module_id, b"echo", frontier)
    assert edition_release(band, echo_impl) is True, "Echo frees after Dual"
    assert word_get(band, lookup(band, base_impl), 3, C3_REVERSE) == 0


def test_release_refuses_when_pointed_at() -> None:
    """THE OLD LAW STANDS: an Impl others point at never releases —
    Base (reverse 2) refuses while Echo and Dual live."""
    band, module_id, frontier = _lowered_band()
    base_impl = _face_impl(band, module_id, b"base")
    echo_impl = _face_impl(band, module_id, b"echo")

    assert edition_release(band, base_impl) is False, "reverse 2 refuses the release"
    assert edition_release(band, echo_impl) is False, "reverse 1 refuses the release"


def test_release_refuses_the_corrupt_band() -> None:
    """THE CORRUPT GUARD: a band that lies — the base's reverse
    hand-set to 0 while a derived edition still points at it —
    refuses the derived release; the undo leaves every count as
    it stood and the ring stays whole."""
    band, module_id, frontier = _lowered_band()
    base_impl = _face_impl(band, module_id, b"base")
    echo_impl = _face_impl(band, module_id, b"echo")
    dual_impl = _face_impl(band, module_id, b"dual")

    # the corruption: Base's reverse claims 0 (below the truth: 2)
    assert word_set(band, lookup(band, base_impl), 3, C3_REVERSE, 0) is True
    # Echo's reverse claims 0 (below the truth: 1)
    assert word_set(band, lookup(band, echo_impl), 3, C3_REVERSE, 0) is True

    # the release of Dual refuses (the corrupt guard: a decrement
    # below 0 never writes) — the counts stand, the ring stands
    _make_releasable(band, module_id, b"dual", frontier)
    assert edition_release(band, dual_impl) is False, "the corrupt band refuses"
    assert word_get(band, lookup(band, base_impl), 3, C3_REVERSE) == 0, "unchanged"
    assert word_get(band, lookup(band, echo_impl), 3, C3_REVERSE) == 0, "unchanged"

    # the undo path: a two-base release whose FIRST base decremented
    # and whose SECOND is corrupt — restore the truth on Base only
    assert word_set(band, lookup(band, base_impl), 3, C3_REVERSE, 2) is True
    # (Echo stays corrupt at 0) — the release decrements Base, hits
    # Echo's corrupt 0, undoes Base's decrement and refuses
    assert edition_release(band, dual_impl) is False, "the mid-walk corrupt refuses"
    assert word_get(band, lookup(band, base_impl), 3, C3_REVERSE) == 2, (
        "the undo re-incremented Base"
    )


def test_release_keeps_the_face_counts_lawful() -> None:
    """THE RING: the release transaction keeps the Face's count
    words lawful — Dual's release drops its Face's count by one
    and the ring closes over the hole."""
    band, module_id, frontier = _lowered_band()
    dual_impl = _face_impl(band, module_id, b"dual")

    # Dual's Impl -> its Face -> the count before and after
    from pymergetic.rxf.intrinsic.core import word_get as wg

    dual_off = lookup(band, dual_impl)
    face_id = wg(band, dual_off, 4, 0x20)  # version.impl.bind
    face_off = lookup(band, face_id)
    count_before = wg(band, face_off, 4, C4_FACE_COUNT)

    # the fresh edition ADDS one to the ring; the release takes
    # the original away — the count lands where it stood (the
    # transaction keeps the Face's words lawful)
    frontier = _make_releasable(band, module_id, b"dual", frontier)
    count_mid = wg(band, face_off, 4, C4_FACE_COUNT)
    assert count_mid == count_before + 1, "the fresh edition joins the ring"
    assert edition_release(band, dual_impl) is True

    count_after = wg(band, face_off, 4, C4_FACE_COUNT)
    assert count_after == count_before, "the release takes exactly the original away"
