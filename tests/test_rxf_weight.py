"""The band is sorted by weight: the borders end the sections, the room before a border is its reserve.

The image has seven borders, `core` 255, `original` 192, `changed` 160, `state` 128, `registers` 96, `index` 80
and `temp` 64 (the weight is one byte, 256 classes), in the order of falling weight, and room (a hole) in front of each: 256 bytes, the room of the fields
of the base types in front of `original` (the bands here have no schema, so that the room is all there), and a tenth of
the type library in front of `core` (whose objects, the bootstrap, have the weight 255). An object that has a weight stands in the section that
ends at the first border whose weight is not above its own; an object without a weight stands behind the last
border. These tests hold `make`, `move`, the analyst and the opened band to that.
"""

from __future__ import annotations

import gc
import random
from pathlib import Path
from typing import Any

import build_ext
import pytest

build_ext.build()

from pymergetic.rxf import (
    Arena,
    Object,
    ObjectError,
    StaleViewError,
    analyst,
    bootstrap,
    ids,
)
from tests.rxf_doc import GAPS
from tests.rxf_seeds import seeds

# the sections by weight: a weight, and where the room of its section stands (the hole in front of its border)
CORE_GAP, ORIGINAL_GAP, CHANGED_GAP, STATE_GAP, REGISTERS_GAP, INDEX_GAP, TEMP_GAP = (
    at for at, _size in GAPS
)
SECTIONS = [
    (255, CORE_GAP),  # the weight of the border: before it
    (224, ORIGINAL_GAP),  # above original
    (192, ORIGINAL_GAP),  # the weight of the border: before it
    (176, CHANGED_GAP),
    (144, STATE_GAP),
    (112, REGISTERS_GAP),
    (96, REGISTERS_GAP),  # the weight of the border: before it
    (88, INDEX_GAP),
    (72, TEMP_GAP),
]


def fresh() -> Arena:
    return bootstrap.new_arena(1 << 15, with_schema=False)


def refused(reason: str) -> pytest.RaisesExc[ObjectError]:
    return pytest.raises(ObjectError, match=reason)


def leaf(arena: Arena, weight: int | None = None, name: str = "x", **more: Any) -> int:
    """A small object under the image: with a weight when told one."""
    words = None if weight is None else {"alloc_weight": weight}
    return arena.make(parent=ids.IMAGE, type=ids.MODULE, name=name, words=words, **more)


def view(arena: Arena, id: int) -> Object:
    found = arena.object(id)
    assert found is not None, id
    return found


def stands(arena: Arena, id: int) -> int:
    at = arena.locate(id)
    assert at is not None, id
    return at


def test_every_border_has_room_in_front_of_it_and_the_laws_hold() -> None:
    arena = fresh()
    holes = [(v.at, v.size) for v in arena.objects() if v.id is None]
    assert holes == GAPS
    assert arena.hole_count == len(GAPS) and arena.hole_head == GAPS[0][0]
    assert [
        view(arena, border).word("alloc_weight")
        for border in (
            ids.CORE,
            ids.ORIGINAL,
            ids.CHANGED,
            ids.STATE,
            ids.REGISTERS,
            ids.INDEX,
            ids.TEMP,
        )
    ] == [255, 192, 160, 128, 96, 80, 64]
    assert analyst.check(arena) == []


@pytest.mark.parametrize(("weight", "room"), SECTIONS)
def test_an_object_stands_in_the_room_of_its_section(weight: int, room: int) -> None:
    arena = fresh()
    made = leaf(arena, weight)
    assert stands(arena, made) == room
    assert view(arena, made).word("alloc_weight") == weight
    assert analyst.check(arena) == []


def test_a_weight_below_every_border_stands_behind_the_last_one() -> None:
    arena = fresh()
    end = arena.frontier
    made = leaf(arena, 32)
    assert stands(arena, made) == end
    assert analyst.check(arena) == []


def test_an_object_without_a_weight_does_not_take_the_reserve() -> None:
    arena = fresh()
    end = arena.frontier
    first = leaf(arena)
    zero = leaf(arena, 0, name="y")  # a weight of 0 is no weight
    assert stands(arena, first) == end
    assert stands(arena, zero) > end
    assert arena.hole_count == len(GAPS)  # the four rooms are untouched
    assert analyst.check(arena) == []


def borders_at(arena: Arena) -> dict[int, int]:
    return {
        border: stands(arena, border)
        for border in (
            ids.CORE,
            ids.ORIGINAL,
            ids.CHANGED,
            ids.STATE,
            ids.REGISTERS,
            ids.INDEX,
            ids.TEMP,
        )
    }


def test_a_section_whose_room_is_used_up_grows_into_the_room_of_the_one_behind_it() -> (
    None
):
    arena = fresh()

    def room() -> int:
        """What is left of the room in front of `original`."""
        return original_room(arena)

    size = view(arena, leaf(arena, 224, name="a")).size
    made = [arena.find(ids.IMAGE, "a")]
    while room() >= size:
        made.append(leaf(arena, 224, name=f"{len(made)}"))
    before = borders_at(arena)
    last = leaf(
        arena, 224, name="grown"
    )  # one more than the room holds: the section grows
    after = borders_at(arena)
    assert after[ids.ORIGINAL] > before[ids.ORIGINAL]  # its border moved up
    # the room right behind the border was the room of the next section: only the border moved
    assert {b: at for b, at in after.items() if b != ids.ORIGINAL} == {
        b: at for b, at in before.items() if b != ids.ORIGINAL
    }
    for id_ in [*made, last]:
        assert (
            stands(arena, id_) < after[ids.ORIGINAL]
        )  # every object stands in its section
    assert analyst.check(arena) == []


def test_a_section_that_grows_moves_what_stands_behind_its_border_and_keeps_every_id() -> (
    None
):
    arena = fresh()
    keep = leaf(
        arena, 176, name="keeper"
    )  # in the room of `changed`, right behind the border of `original`
    other = leaf(arena, 72, name="other")  # in the room of `temp`, further behind
    names = {v.id: v.name for v in arena.objects() if v.id is not None}
    keep_at, other_at = stands(arena, keep), stands(arena, other)
    heavy = [
        leaf(arena, 224, name=f"h{i}") for i in range(30)
    ]  # the section grows when it has to
    assert analyst.check(arena) == []
    assert (
        stands(arena, keep) > keep_at
    )  # it stood between the border and the room that gave way: it moved up
    assert (
        stands(arena, other) == other_at
    )  # what stands behind the room that gave way does not move
    after = {v.id: v.name for v in arena.objects() if v.id is not None}
    assert {
        id_: after[id_] for id_ in names
    } == names  # every id still names the same object
    assert arena.find(ids.IMAGE, "keeper") == keep
    assert arena.find(ids.IMAGE, "other") == other
    for id_ in heavy:
        assert stands(arena, id_) < stands(arena, ids.ORIGINAL)
    assert stands(arena, keep) < stands(arena, ids.CHANGED)
    assert stands(arena, other) < stands(arena, ids.TEMP)


def holes_in(arena: Arena, before: int, after: int = 0) -> int:
    """The bytes of the holes that stand in front of `before` (and behind `after`)."""
    return sum(
        v.size for v in arena.objects() if v.id is None and after < v.at < before
    )


def original_room(arena: Arena) -> int:
    """What is left of the room of `original`: the holes between the border of `core` and the border of `original`."""
    return holes_in(arena, stands(arena, ids.ORIGINAL), stands(arena, ids.CORE))


def test_compact_closes_the_holes_of_the_tight_sections_and_keeps_every_id() -> None:
    arena = fresh()
    mine = [
        leaf(arena, 224, name="a"),
        leaf(arena, 176, name="b"),
        leaf(arena, 144, name="c"),
    ]
    gone = leaf(arena, 224, name="gone")
    arena.release(gone)  # a hole in the middle of a tight section
    names = {v.id: v.name for v in arena.objects() if v.id is not None}
    free_before = holes_in(arena, stands(arena, ids.STATE))
    assert free_before > 0
    saved = arena.compact(128)  # `original`, `changed` and `state` are tight
    assert saved == free_before
    assert arena.tight == 128
    assert (
        holes_in(arena, stands(arena, ids.STATE)) == 0
    )  # no room before the border of `state`
    # what was freed is one hole behind them, where the section `registers` begins; the sections behind have their room
    assert holes_in(arena, stands(arena, ids.TEMP)) > 0
    after = {v.id: v.name for v in arena.objects() if v.id is not None}
    assert after == names  # the same objects, with the same ids
    for id_, weight in zip(mine, (224, 176, 144), strict=True):
        assert view(arena, id_).word("alloc_weight") == weight
    assert stands(arena, mine[0]) < stands(arena, ids.ORIGINAL)
    assert stands(arena, mine[1]) < stands(arena, ids.CHANGED)
    assert stands(arena, mine[2]) < stands(arena, ids.STATE)
    assert analyst.check(arena) == []
    again = Arena.from_bytes(arena.bytes(), arena.capacity)
    assert (again.tight, again.hole_count, again.hole_head) == (
        128,
        arena.hole_count,
        arena.hole_head,
    )


def test_a_tight_section_grows_by_what_it_needs_and_no_slack() -> None:
    arena = fresh()
    arena.compact(128)
    size = view(arena, leaf(arena, 224, name="first")).size
    for i in range(5):
        before = stands(arena, ids.ORIGINAL)
        leaf(arena, 224, name=f"n{i}")
        assert (
            stands(arena, ids.ORIGINAL) == before + size
        )  # exactly its own size: no room is left over
        assert original_room(arena) == 0
    assert analyst.check(arena) == []


def test_a_section_that_is_not_tight_takes_its_slack() -> None:
    arena = fresh()
    assert arena.tight == 0
    # a hole behind the border that holds the slack: the room of `changed`, made larger by a released object
    arena.release(leaf(arena, 176, name="big", payload=bytes(1000)))
    size = view(arena, leaf(arena, 224, name="fill")).size
    while original_room(arena) >= size:
        leaf(arena, 224, name="fill")  # use up the room in front of `original`
    leaf(arena, 224, name="more")  # it grows, and takes more than the object needs
    assert original_room(arena) > 100
    assert analyst.check(arena) == []


def test_compact_of_zero_closes_nothing_and_says_that_no_section_is_tight() -> None:
    arena = fresh()
    arena.compact(128)
    walked = [(v.at, v.size) for v in arena.objects()]
    assert arena.compact(0) == 0
    assert arena.tight == 0
    assert [(v.at, v.size) for v in arena.objects()] == walked  # nothing moved
    assert analyst.check(arena) == []


def test_compact_of_every_section_gives_the_room_back_to_the_band() -> None:
    arena = fresh()
    leaf(arena, 72, name="in temp")
    frontier = arena.frontier
    saved = arena.compact(1)  # every border weighs this much: the whole band is tight
    assert saved > 0
    assert (
        arena.frontier == frontier - saved
    )  # the hole behind the last border is room again
    assert arena.hole_count == 0
    assert analyst.check(arena) == []
    assert leaf(arena, None, name="after") is not None  # and it works
    assert analyst.check(arena) == []


def test_compact_is_refused_for_a_band_that_is_attached_read_only(
    tmp_path: Path,
) -> None:
    from pymergetic.rxf import shared

    path = tmp_path / "band"
    with shared.create(path, 1 << 15) as made:
        bootstrap.fill(made.arena)
        bootstrap.fill_image(made.arena)
    with shared.attach(path) as seen:
        with pytest.raises(PermissionError):
            seen.arena.compact(128)
        gc.collect()


def test_a_view_of_an_object_that_moved_or_was_released_says_so() -> None:
    arena = fresh()
    keep = leaf(arena, 176, name="keeper")
    still = leaf(arena, 72, name="still")
    old, unmoved = view(arena, keep), view(arena, still)
    at = old.at
    for i in range(
        30
    ):  # the section in front grows: what stands behind its border moves up
        leaf(arena, 224, name=f"h{i}")
    assert stands(arena, keep) > at
    with pytest.raises(StaleViewError, match="no longer at"):
        _ = old.size
    with pytest.raises(StaleViewError):
        old.describe()
    assert unmoved.name == b"still"  # what did not move is read as before
    assert view(arena, keep).name == b"keeper"  # a view taken now is right
    again = view(arena, keep)
    arena.release(keep)
    with pytest.raises(StaleViewError):  # a view of what was released
        _ = again.name
    assert isinstance(StaleViewError("x"), ObjectError)


def register_of(arena: Arena) -> int:
    root = view(arena, 0)
    context = root.context
    assert context is not None
    return context[5]  # the id of the register of the free ids, a world word


def test_the_register_of_the_free_ids_stands_in_the_section_registers_and_grows_there() -> (
    None
):
    arena = bootstrap.new_arena(1 << 16)  # with the schema, as every band is made
    holder = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="many", hold=True)
    leaves = [
        arena.make(parent=holder, type=ids.MODULE, name=f"l{i}") for i in range(60)
    ]
    seen = set()
    for leaf_id in leaves[
        ::2
    ]:  # ranges that do not touch: the register is made larger, more than once
        arena.release(leaf_id)
        register = register_of(arena)
        seen.add(register)
        # in the section that the border `registers` ends: behind `state`, in front of `registers`
        assert (
            stands(arena, ids.STATE)
            < stands(arena, register)
            < stands(arena, ids.REGISTERS)
        )
        assert view(arena, register).word("alloc_weight") == 96
    assert len(seen) > 2
    assert analyst.check(arena) == []
    again = Arena.from_bytes(
        arena.bytes(), arena.capacity
    )  # the band that is opened is the same
    assert register_of(again) == register_of(arena)


def test_every_object_of_the_bootstrap_has_the_weight_of_the_core_and_stands_in_front_of_its_border() -> (
    None
):
    arena = fresh()
    core = stands(arena, ids.CORE)
    for id_ in range(1, 35):  # the modules, the base types, the image
        assert view(arena, id_).word("alloc_weight") == 255, id_
        assert stands(arena, id_) < core, id_
    assert (
        view(arena, 0).word("alloc_weight") == 255
    )  # the root has the weight of the core, and stands in no section


def test_a_library_object_whose_weight_is_lowered_stands_in_the_wrong_section() -> None:
    arena = fresh()
    view(arena, ids.U8).set_word(
        "alloc_weight", 128
    )  # a weight of `state`, in the room of the type library
    assert "weights" in {finding.law for finding in analyst.check(arena)}


def test_nothing_under_the_image_is_heavier_than_the_core() -> None:
    arena = fresh()
    with refused("invalid"):
        leaf(arena, 256, name="too heavy")


def test_a_band_that_has_no_room_left_says_no_space_and_nothing_is_written() -> None:
    arena = fresh()
    taken = 0
    while True:
        before = arena.bytes()
        try:
            leaf(arena, 224, name=f"{taken}")
        except ObjectError as stopped:
            assert "no_space" in str(stopped)
            assert arena.bytes() == before  # refused, nothing written
            break
        taken += 1
    assert (
        taken > GAPS[0][1] // 72
    )  # far more than the room in front of `original` holds
    assert analyst.check(arena) == []
    assert (
        arena.limit - arena.frontier < 4 * 80
    )  # what is left cannot hold the section's step


def test_a_released_object_of_a_section_is_room_for_that_section_only() -> None:
    arena = fresh()
    # `intrinsic` is a type nobody has: its room, among the objects of the first section, is a hole of 88 bytes
    where = stands(arena, ids.INTRINSIC)
    arena.release(ids.INTRINSIC)
    end = arena.frontier
    plain = arena.make(
        parent=ids.UINT, type=ids.TYPE, name="p", context=[1, ids.TYPE]
    )  # no weight: not into that hole
    assert stands(arena, plain) >= end and stands(arena, plain) != where
    other = arena.make(
        parent=ids.UINT,
        type=ids.TYPE,
        name="h",
        context=[1, ids.TYPE],
        words={"alloc_weight": 224},
    )
    assert (
        stands(arena, other) != where
    )  # the weight of `original`: the room of that section, not the core's
    core = arena.make(
        parent=ids.UINT,
        type=ids.TYPE,
        name="c",
        context=[1, ids.TYPE],
        words={"alloc_weight": 255},
    )
    assert (
        stands(arena, core) == where
    )  # the weight of the type library: the lowest room of its section that fits
    assert analyst.check(arena) == []


def test_a_border_stands_at_the_frontier_whatever_the_rooms_are() -> None:
    arena = fresh()
    end = arena.frontier
    border = arena.make(
        parent=ids.IMAGE,
        type=ids.BORDER,
        name="late",
        context=[0, 0],
        words={"alloc_weight": 32},
    )
    assert stands(arena, border) == end
    assert analyst.check(arena) == []


def test_a_border_is_lighter_than_the_one_before_it() -> None:
    arena = fresh()
    before = arena.bytes()
    for weight in (64, 80, 192, 255):  # not lighter than temp, the last
        with refused("invalid"):
            arena.make(
                parent=ids.IMAGE,
                type=ids.BORDER,
                name="late",
                context=[0, 0],
                words={"alloc_weight": weight},
            )
    assert arena.bytes() == before
    # a border without a weight orders nothing; the lightest weight there is can follow once
    arena.make(parent=ids.IMAGE, type=ids.BORDER, name="loose", context=[0, 0])
    arena.make(
        parent=ids.IMAGE,
        type=ids.BORDER,
        name="last",
        context=[0, 0],
        words={"alloc_weight": 63},
    )
    assert analyst.check(arena) == []


def test_a_high_weight_is_not_the_child_of_a_lower_one() -> None:
    arena = fresh()
    holder = leaf(arena, 176, name="holder", hold=True)
    assert arena.make(
        parent=holder, type=ids.MODULE, name="light", words={"alloc_weight": 160}
    )
    before = arena.bytes()
    with refused("invalid"):
        arena.make(
            parent=holder, type=ids.MODULE, name="heavy", words={"alloc_weight": 224}
        )
    assert arena.bytes() == before
    # an object without a weight says nothing: it can hang anywhere
    assert arena.make(parent=holder, type=ids.MODULE, name="none")
    # and the same rule holds for a move
    heavy = leaf(arena, 224, name="heavy")
    with refused("invalid"):
        arena.move(heavy, holder)
    assert analyst.check(arena) == []


def test_a_gap_is_on_the_grid_and_only_for_an_object_that_has_no_section() -> None:
    arena = fresh()
    before = arena.bytes()
    with refused("invalid"):
        leaf(arena, gap=7)
    with refused("invalid"):
        leaf(arena, 224, gap=8)  # a weighted object stands in its section
    with refused("no_space"):
        leaf(arena, gap=1 << 20)
    assert arena.bytes() == before
    holes = arena.hole_count
    end = arena.frontier
    made = leaf(arena, gap=24)  # room of its own in front of it
    assert (stands(arena, made), arena.hole_count) == (end + 24, holes + 1)
    assert analyst.check(arena) == []


def test_the_analyst_names_an_object_that_stands_in_the_wrong_section() -> None:
    arena = fresh()
    made = leaf(arena, 0)  # the word is there, with no weight
    view(arena, made).set_word("alloc_weight", 224)
    laws = [f.law for f in analyst.check(arena)]
    assert laws == ["weights"]


def test_the_analyst_names_borders_that_are_not_in_the_order_of_falling_weight() -> (
    None
):
    arena = fresh()
    view(arena, ids.CHANGED).set_word("alloc_weight", 208)
    assert {f.law for f in analyst.check(arena)} == {"weights"}


def test_an_opened_band_keeps_its_rooms() -> None:
    arena = fresh()
    leaf(arena, 224)
    again = Arena.from_bytes(arena.bytes(), arena.capacity)
    assert analyst.check(again) == []
    assert (again.hole_count, again.hole_head) == (arena.hole_count, arena.hole_head)
    made = leaf(again, 176)
    assert stands(again, made) == CHANGED_GAP


@pytest.mark.parametrize("seed", seeds(15))
def test_random_weights_keep_every_law(seed: int) -> None:
    """Weighted and plain makes, releases and moves: every refusal leaves the bytes alone, and the laws hold."""
    rng = random.Random(seed)
    arena = fresh()
    made: list[int] = []
    for step in range(300):
        choice = rng.random()
        before = arena.bytes()
        if choice < 0.6 or not made:
            weight = rng.choice([None, None, 0, 32, 80, 144, 176, 192, 224])
            try:
                made.append(
                    leaf(
                        arena,
                        weight,
                        name=rng.choice("abcdefgh"),
                        hold=rng.random() < 0.3,
                    )
                )
            except ObjectError as refused_by:
                assert "no_space" in str(refused_by)
                assert arena.bytes() == before
        elif choice < 0.9:
            victim = rng.choice(made)
            try:
                arena.release(victim)
                made.remove(victim)
            except ObjectError as refused_by:
                assert str(refused_by).endswith("invalid")  # it holds children
                assert arena.bytes() == before
        else:
            who = rng.choice(made)
            to = rng.choice(made)
            try:
                arena.move(who, to)
            except ObjectError as refused_by:
                assert str(refused_by).endswith("invalid")
                assert arena.bytes() == before
        if step % 20 == 0:
            assert analyst.check(arena) == [], (seed, step)
    assert analyst.check(arena) == []
    again = Arena.from_bytes(arena.bytes(), arena.capacity)
    assert analyst.check(again) == []
