"""The lock of an object: bit 6 of its gate, taken and given back in one atomic step on byte 0.

Nothing of the layout depends on the lock. The doors of the arena take the lock of the root for their time (see
tests/test_rxf_structure.py); these tests hold the bit itself, what the views say of it, the law of the analyst that
no other object has it, and that it is one lock for every process that maps the band.
"""

from __future__ import annotations

import subprocess
import sys
import uuid
from collections.abc import Iterator
from pathlib import Path
from typing import Any

import build_ext
import pytest

build_ext.build()

from pymergetic.rxf import Arena, analyst, bootstrap, ids, shared

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent


def fresh() -> Arena:
    return bootstrap.new_arena(1 << 16)


def laws(arena: Arena) -> list[str]:
    return [finding.law for finding in analyst.check(arena)]


def test_the_lock_is_bit_6_of_the_gate_and_is_taken_once() -> None:
    arena = fresh()
    view = arena.object(ids.U8)
    assert view is not None
    gate, size = view.gate, view.size
    assert not view.locked and gate & 0x40 == 0
    assert view.try_lock() and view.locked
    assert view.gate == gate | 0x40
    assert not view.try_lock()  # held already: nothing is changed
    assert view.gate == gate | 0x40
    view.unlock()
    assert not view.locked and view.gate == gate and view.size == size
    view.unlock()  # giving back what is not held changes nothing
    assert view.gate == gate


def test_a_locked_object_has_the_same_layout() -> None:
    arena = fresh()
    view = arena.object(ids.MODULE)
    assert view is not None
    before: dict[str, Any] = view.describe()
    assert view.try_lock()
    after: dict[str, Any] = view.describe()
    for field, value in before.items():
        if field not in ("gate", "caps"):
            assert after[field] == value, field
    assert (
        after["caps"][1:] == before["caps"][1:]
        and after["gate"] == before["gate"] | 0x40
    )
    view.unlock()


def test_a_hole_can_be_locked_too() -> None:
    arena = fresh()
    hole = next(v for v in arena.objects() if v.id is None)
    assert hole.gate == 0x23 and hole.try_lock() and hole.gate == 0x63
    assert laws(arena) == ["locks"]
    hole.unlock()
    assert laws(arena) == []


def test_the_analyst_says_what_is_locked_in_a_band_that_nobody_works_on() -> None:
    arena = fresh()
    assert laws(arena) == []
    first, second = arena.object(ids.U8), arena.object(ids.U16)
    assert first is not None and second is not None
    first.try_lock()
    second.try_lock()
    details = [f.detail for f in analyst.check(arena)]
    assert laws(arena) == ["locks", "locks"]
    assert any(f"id {ids.U8}" in d for d in details) and any(
        f"id {ids.U16}" in d for d in details
    )
    first.unlock()
    second.unlock()
    assert laws(arena) == []


def test_no_door_of_the_arena_takes_the_lock_yet() -> None:
    """A locked parent is made under, found in and released from as before: the lock is for whoever takes it."""
    arena = fresh()
    holder = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="held", hold=True)
    view = arena.object(holder)
    assert view is not None and view.try_lock()
    child = arena.make(parent=holder, type=ids.MODULE, name="child")
    assert arena.find(holder, "child") == child and arena.children(holder) == [child]
    arena.release(child)
    assert view.locked  # and the doors left it as it was
    view.unlock()
    assert laws(arena) == []


def test_a_band_with_locks_is_opened_as_it_is() -> None:
    """A reader that maps a live band may find a lock: the lock is no reason to refuse the band."""
    arena = fresh()
    view = arena.object(ids.TYPES)
    assert view is not None and view.try_lock()
    again = Arena.from_bytes(arena.bytes(), arena.capacity)
    assert laws(again) == ["locks"]
    other = again.object(ids.TYPES)
    assert other is not None and other.locked
    view.unlock()


def test_extension_roles_are_made_found_and_kept_through_the_arena() -> None:
    arena = fresh()
    made = arena.make(
        parent=ids.IMAGE,
        type=ids.MODULE,
        name="wide",
        words={"role_20": 5, "role_39": 7, "role_61": 9, "alloc_weight": 0},
    )
    view = arena.object(made)
    assert view is not None
    assert view.gate & 0x80  # the gate says an extension follows
    assert [view.word(r) for r in ("role_20", "role_39", "role_61")] == [5, 7, 9]
    assert view.word("role_21") is None  # not switched on
    assert laws(arena) == []
    again = Arena.from_bytes(arena.bytes(), arena.capacity)
    found = again.object(made)
    assert found is not None and found.word("role_61") == 9 and found.size == view.size
    assert laws(again) == []
    arena.release(made)
    assert laws(arena) == []


# ---- one lock for every process that maps the band -----------------------------------------------------------------


@pytest.fixture
def segment(tmp_path: Path) -> Iterator[Path]:
    root = Path("/dev/shm") if Path("/dev/shm").is_dir() else tmp_path
    path = root / f"rxf-lock-{uuid.uuid4().hex}"
    yield path
    path.unlink(missing_ok=True)


def test_a_lock_that_another_process_holds_is_held_for_every_process(
    segment: Path,
) -> None:
    writer = shared.create(segment, 1 << 16)
    bootstrap.fill(writer.arena)
    mine = writer.arena.object(ids.U8)
    assert mine is not None
    env = {
        "PATH": "/usr/bin:/bin",
        "PYTHONPATH": ":".join(
            str(p) for p in (ROOT / "tools", ROOT / "src", ROOT, HERE)
        ),
    }
    holder = subprocess.Popen(
        [sys.executable, str(HERE / "rxf_lock_holder.py"), str(segment), str(ids.U8)],
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        text=True,
        env=env,
        cwd=ROOT,
    )
    assert holder.stdin is not None and holder.stdout is not None
    try:
        assert holder.stdout.readline().strip() == "held"
        assert (
            mine.locked
        )  # the other process holds it, and this one sees it in the same byte
        assert not mine.try_lock()  # and cannot take it
        reader = shared.attach(segment)
        seen = reader.arena.object(ids.U8)
        assert (
            seen is not None and seen.locked
        )  # a reader that cannot write sees it too
        with pytest.raises(PermissionError):
            seen.try_lock()
        with pytest.raises(PermissionError):
            seen.unlock()
        holder.stdin.write("go\n")
        holder.stdin.flush()
        assert holder.stdout.readline().strip() == "released"
        assert not mine.locked and mine.try_lock()  # now it is free for this process
        mine.unlock()
        del seen
        reader.close()
    finally:
        holder.stdin.close()
        holder.wait(timeout=30)
    del mine
    writer.close()
