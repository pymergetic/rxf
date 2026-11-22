"""The bound for the biggest hole: `make` looks for room only when a hole could be big enough.

The root says (`world.hole_max`) that no hole is bigger than this. A make whose object is bigger goes to the frontier at
once, without a walk over the band to find out that there is no hole for it. The bound is exact after every release,
`compact` and growth of a section, a make that walked past every hole lowers it to what it saw, and the opened band is
refused when it is too low (a make would send every object to the frontier then).
"""

from __future__ import annotations

import random

import build_ext
import pytest

build_ext.build()

from pymergetic.rxf import Arena, ObjectError, analyst, bootstrap, ids
from tests.rxf_seeds import seeds

HOLE_MAX_WORD = 9  # the tenth word of the world


def bound(arena: Arena) -> int:
    root = arena.object(0)
    assert root is not None and root.context is not None
    return root.context[HOLE_MAX_WORD]


def holes(arena: Arena) -> list[int]:
    return [v.size for v in arena.objects() if v.id is None]


def bare() -> Arena:
    return bootstrap.new_arena(1 << 16, image=False, with_schema=False)


def test_a_band_without_holes_has_no_bound() -> None:
    assert bound(bare()) == 0


def test_a_release_sets_the_bound_to_the_biggest_hole() -> None:
    arena = bare()
    arena.release(ids.U8)  # 80 bytes
    arena.release(ids.U16)  # touches it: one hole of 160
    assert holes(arena)[0] == 160 and bound(arena) == 160


def test_the_bound_is_the_biggest_of_several_holes_and_exact_after_each_release() -> (
    None
):
    arena = bare()
    arena.release(ids.F32)  # 80
    assert bound(arena) == 80
    arena.release(ids.BOOL)  # 80, not next to the first one
    assert bound(arena) == 80 and len(holes(arena)) == 2
    arena.release(ids.STRING)  # 80, next to bytes (22) and list (24): not touching
    assert bound(arena) == max(holes(arena))
    assert analyst.check(arena) == []


def test_an_object_bigger_than_every_hole_goes_to_the_frontier() -> None:
    arena = bare()
    arena.release(ids.U8)
    frontier = arena.frontier
    big = arena.make(parent=ids.UINT, type=ids.TYPE, name="big", payload=bytes(300))
    assert (
        arena.locate(big) == frontier
    )  # more than the 80-byte hole, so no hole was looked at
    small = arena.make(parent=ids.UINT, type=ids.TYPE, name="s")
    at = arena.locate(small)
    assert at is not None and at < frontier  # this one fits the hole
    assert analyst.check(arena) == []


def test_the_bound_is_lowered_when_a_make_has_seen_every_hole() -> None:
    arena = bare()
    arena.release(ids.U8)
    arena.release(ids.F32)
    assert bound(arena) == 80
    arena.make(
        parent=ids.UINT, type=ids.TYPE, name="a", payload=bytes(30)
    )  # takes one hole, 8 bytes are left
    arena.make(
        parent=ids.UINT, type=ids.TYPE, name="b", payload=bytes(30)
    )  # and the other
    # two holes of 8 bytes are left: nothing of 40 bytes fits, and the walk that learns it lowers the bound
    arena.make(parent=ids.UINT, type=ids.TYPE, name="c", payload=bytes(30))
    assert bound(arena) <= 80
    assert max(holes(arena)) <= bound(arena)
    assert analyst.check(arena) == []


def test_a_band_whose_bound_is_too_low_is_refused_when_it_is_opened() -> None:
    arena = bare()
    arena.release(ids.U8)
    raw = bytearray(arena.bytes())
    root_context = 96  # the root: 96 bytes of header and words, then the world
    word = root_context + 8 * HOLE_MAX_WORD
    assert int.from_bytes(raw[word : word + 8], "little") == 80
    raw[word : word + 8] = (8).to_bytes(8, "little")
    with pytest.raises(ObjectError, match="broken"):
        Arena.from_bytes(bytes(raw), arena.capacity)
    raw[word : word + 8] = (1 << 20).to_bytes(
        8, "little"
    )  # a bound that is too high is only slow
    assert analyst.check(Arena.from_bytes(bytes(raw), arena.capacity)) == []


@pytest.mark.parametrize("seed", seeds(16))
def test_random_makes_and_releases_never_leave_a_hole_above_the_bound(
    seed: int,
) -> None:
    rng = random.Random(seed)
    arena = bootstrap.new_arena(
        1 << 16, index=rng.random() < 0.5, reserve=rng.random() < 0.5
    )
    live: list[int] = []
    for _ in range(300):
        pick = rng.random()
        if pick < 0.55 or len(live) < 4:
            weight = rng.choice([0, 0, 0, 5000, 3500, 1200])
            try:
                live.append(
                    arena.make(
                        parent=ids.IMAGE,
                        type=ids.MODULE,
                        name=f"o{rng.randrange(999)}",
                        payload=bytes(rng.randrange(150)),
                        words={"alloc_weight": weight} if weight else None,
                    )
                )
            except ObjectError as refused:
                assert "no_space" in str(refused)
        elif pick < 0.9:
            id_ = rng.choice(live)
            try:
                arena.release(id_)
            except ObjectError:
                continue
            live.remove(id_)
        else:
            arena.compact(rng.choice([0, 1, 2000]))
        sizes = holes(arena)
        assert not sizes or max(sizes) <= bound(arena)
    assert analyst.check(arena) == []
    again = Arena.from_bytes(
        arena.bytes(), arena.capacity
    )  # open accepts what the doors made
    assert analyst.check(again) == []
