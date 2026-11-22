"""Finding a child by its name, hanging an object elsewhere, releasing it.

Between two calls of a door the laws of the band hold (rxf.analyst), so every
test ends by asking the analyst. What a door refuses it has not written. The
random test runs the doors against a model of the tree that is nothing but
lists in python: what the model says is refused is refused, what is not, is
done, and the children of every holder agree at the end.
"""

from __future__ import annotations

import random
from typing import Any

import build_ext
import pytest

build_ext.build()

from pymergetic.rxf import (
    Arena,
    ObjectError,
    analyst,
    bootstrap,
    gaps,
    ids,
)
from tests.rxf_doc import PLACES, TREE
from tests.rxf_seeds import seeds


def fresh() -> Arena:
    return bootstrap.new_arena(1 << 15, reserve=False)


def bare() -> Arena:
    """The base types and nothing behind them: no borders, so the band is one section and any hole is open."""
    return bootstrap.new_arena(1 << 15, image=False, with_schema=False)


def plain() -> Arena:
    """The 39 bootstrap objects and the image, without the schema and the reserves: no hole anywhere."""
    return bootstrap.new_arena(1 << 15, with_schema=False, reserve=False)


def refused(reason: str) -> pytest.RaisesExc[ObjectError]:
    return pytest.raises(ObjectError, match=reason)


# ---- find and children ------------------------------------------------------------------------


def test_find_names_the_child_of_a_holder() -> None:
    arena = fresh()
    for id, name, _at, _size in PLACES[1:]:
        parent = TREE[id][0]
        assert parent is not None
        assert arena.find(parent, name) == id
        assert arena.find(parent, name.encode()) == id  # a str is its UTF-8 bytes


def test_find_says_none_for_a_name_that_is_not_there() -> None:
    arena = fresh()
    assert arena.find(ids.TYPES, "nothing") is None
    assert arena.find(ids.TYPES, "uint8") is None
    assert arena.find(ids.UINT, "i8") is None  # a child of another holder
    assert arena.find(ids.RXF, "typ") is None  # a prefix is no name
    assert arena.find(ids.RXF, "types ") is None
    assert arena.find(ids.IMAGE, "") is None


def test_find_refuses_what_is_no_holder_and_what_is_not_there() -> None:
    arena = fresh()
    with refused("invalid"):
        arena.find(ids.U8, "x")  # a type holds nothing
    with refused("missing"):
        arena.find(99999, "x")


def test_an_empty_name_is_a_name_and_no_name_is_none() -> None:
    arena = fresh()
    named = arena.make(parent=ids.RXF, type=ids.MODULE, name=b"", hold=True)
    arena.make(parent=ids.RXF, type=ids.MODULE, hold=True)  # no name at all
    assert arena.find(ids.RXF, b"") == named
    assert arena.find(ids.RXF, b"\x00") is None


def test_the_first_of_two_equal_names_is_found() -> None:
    arena = fresh()
    first = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="twin", hold=True)
    arena.make(parent=ids.IMAGE, type=ids.MODULE, name="twin", hold=True)
    assert arena.find(ids.IMAGE, "twin") == first


def test_the_children_are_the_ring_in_the_order_they_were_made() -> None:
    arena = fresh()
    assert arena.children(ids.TYPES) == [4, 5, 6, 7, 8, 13, 18, *range(21, 34)]
    assert arena.children(0) == [1]
    assert arena.children(ids.IMAGE) == [35, 36, 37, 38, 39, 40, 41]
    assert arena.children(ids.UINT) == [9, 10, 11, 12]
    leaf = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="leaf", hold=True)
    assert arena.children(leaf) == []
    with refused("invalid"):
        arena.children(ids.U8)
    with refused("missing"):
        arena.children(99999)


# ---- release ----------------------------------------------------------------------------------

SMALL = {
    "type": ids.TYPE,
    "context": [1, ids.TYPE],
}  # a type of one base, 80 bytes with a short name


def world_at(arena: Arena, index: int) -> int:
    """Where a word of the world lies in the bytes of the arena."""
    root = arena.object(0)
    assert root is not None
    described: dict[str, Any] = root.describe()
    return described["offsets"]["context"] + 8 * index


HOLE_COUNT = 4
FREE_IDS = 5


def register_id(arena: Arena) -> int:
    """The id of the register of the free ids (the root says it), 0 while there is none."""
    root = arena.object(0)
    assert root is not None and root.context is not None
    return root.context[FREE_IDS]


def test_a_released_leaf_leaves_the_band_whole() -> None:
    arena = bare()
    walked = [(v.at, v.size) for v in arena.objects()]
    at = arena.locate(ids.U8)
    assert at is not None
    arena.release(ids.U8)
    assert arena.locate(ids.U8) is None  # its id is not found any more
    assert arena.object(ids.U8) is None
    assert arena.find(ids.UINT, "u8") is None
    assert arena.children(ids.UINT) == [10, 11, 12]
    uint = arena.object(ids.UINT)
    assert uint is not None
    assert (uint.word("hold_count"), uint.word("hold_head")) == (3, 10)
    # its room is a hole: the walk still passes over exactly the same places
    after = [(v.at, v.size) for v in arena.objects()]
    assert (
        after[: len(walked)] == walked
    )  # the same places; behind them only the register the release made
    assert len(after) == len(walked) + 1 and register_id(arena) != 0
    hole = arena.at(at)
    assert (hole.id, hole.type, hole.name, hole.context) == (None, None, None, None)
    assert hole.payload is not None and not any(hole.payload)  # cleaned up: only zeros
    assert (arena.hole_count, arena.hole_head) == (1, at)
    assert arena.free_ids == [(ids.U8, 1)]
    assert analyst.check(arena) == []


def test_the_circle_of_the_ids_closes_over_the_gap() -> None:
    arena = plain()
    arena.release(25)  # map: nobody has it as a type
    root, before, after = arena.object(0), arena.object(24), arena.object(26)
    assert root is not None and before is not None and after is not None
    assert before.word("identity_next") == 26
    assert after.word("identity_prev") == 24
    # the register of the free ids was made by that release, and is the newest: the circle closes behind it
    register = register_id(arena)
    assert register != 0 and root.word("identity_prev") == register
    arena.release(41)  # temp, the one before the register
    newest = arena.object(register)
    assert newest is not None
    assert newest.word("identity_prev") == 40
    assert arena.object(40).word("identity_next") == register  # type: ignore[union-attr]
    assert analyst.check(arena) == []


def test_the_first_object_released_hands_the_circle_to_its_neighbour() -> None:
    arena = Arena(2048)
    first = arena.make(parent=0, name="a", hold=True)
    second = arena.make(parent=0, name="b", hold=True)
    arena.release(first)
    register = register_id(arena)  # made by the release, behind the others
    root = arena.object(0)
    assert root is not None
    assert (root.word("identity_next"), root.word("identity_prev")) == (
        second,
        register,
    )
    assert arena.children(0) == [second, register]
    # the register is the arena's own: it is not released, only replaced when it is full
    with refused("invalid"):
        arena.release(register)
    arena.release(second)
    assert (root.word("identity_next"), root.word("identity_prev")) == (
        register,
        register,
    )
    assert arena.children(0) == [register]


def test_release_refuses_what_would_leave_the_tree_broken() -> None:
    arena = fresh()
    before = arena.bytes()
    with refused("invalid"):
        arena.release(0)  # the root is never released
    with refused("invalid"):
        arena.release(ids.UINT)  # it still holds children
    with refused("missing"):
        arena.release(99999)
    assert arena.bytes() == before
    assert (arena.hole_count, arena.free_ids, register_id(arena)) == (
        0,
        [],
        0,
    )  # no register yet
    arena.release(ids.U8)
    with refused("missing"):
        arena.release(ids.U8)  # a released object has no id


@pytest.mark.parametrize("type_", [ids.TYPE, ids.MODULE, ids.ROOT_TYPE, ids.BORDER])
def test_a_type_that_objects_still_have_is_not_released(type_: int) -> None:
    """No object stands without its type: every one of these is the type of something."""
    arena = fresh()
    before = arena.bytes()
    with refused("invalid"):
        arena.release(type_)
    assert arena.bytes() == before


def test_a_type_is_released_when_nothing_has_it_any_more() -> None:
    arena = fresh()
    thing = arena.make(parent=ids.TYPES, **SMALL, name="thing")
    one = arena.make(parent=ids.IMAGE, type=thing, name="one")
    two = arena.make(parent=ids.IMAGE, type=thing, name="two")
    with refused("invalid"):
        arena.release(thing)
    arena.release(one)
    with refused("invalid"):
        arena.release(thing)  # one more has it
    arena.release(two)
    arena.release(thing)
    assert arena.locate(thing) is None
    assert analyst.check(arena) == []


def test_a_holder_is_released_when_its_last_child_is_gone() -> None:
    arena = bare()
    uint_at = arena.locate(ids.UINT)
    for id in (9, 10, 11, 12):
        arena.release(id)
    uint = arena.object(ids.UINT)
    assert uint is not None
    assert (uint.word("hold_head"), uint.word("hold_count")) == (0, 0)
    arena.release(ids.UINT)
    # uint and its four children stood side by side: their rooms are one hole
    assert (arena.hole_count, arena.hole_head) == (1, uint_at)
    assert (
        uint_at is not None and arena.at(uint_at).size == 96 + 4 * 88
    )  # uint (a holder) and its four children
    assert arena.free_ids == [(8, 5)]  # the ids 8 to 12 are one range
    assert arena.children(ids.TYPES)[:6] == [4, 5, 6, 7, 13, 18]
    assert analyst.check(arena) == []


def test_the_hole_head_is_the_lowest_hole() -> None:
    arena = bare()
    at = {id: arena.locate(id) for id in (9, 20, 31)}
    arena.release(31)
    assert arena.hole_head == at[31]
    arena.release(9)
    assert arena.hole_head == at[9]
    arena.release(20)
    assert arena.hole_head == at[9]
    assert arena.hole_count == 3
    assert analyst.check(arena) == []


def test_holes_that_touch_are_one_hole() -> None:
    arena = bare()
    first, second = (
        arena.locate(30),
        arena.locate(31),
    )  # struct and method stand side by side
    assert first is not None and second == first + 88
    arena.release(31)
    arena.release(30)
    assert arena.hole_count == 1 and arena.hole_head == first
    assert arena.at(first).size == 176
    assert analyst.check(arena) == []


def test_a_hole_at_the_end_is_room_again() -> None:
    arena = bare()
    arena.release(
        ids.U8
    )  # the first release makes the register, at the end: that is not the room asked about
    end = arena.frontier
    first = arena.make(
        parent=ids.UINT, type=ids.TYPE, name="x", payload=bytes(200)
    )  # too big for the hole
    second = arena.make(parent=ids.UINT, type=ids.TYPE, name="y", payload=bytes(200))
    first_at, second_at = arena.locate(first), arena.locate(second)
    assert first_at == end
    assert first_at is not None and second_at is not None and second_at > first_at
    arena.release(second)  # the last object: its room is room again
    assert (arena.frontier, arena.hole_count) == (
        second_at,
        1,
    )  # (the hole that is left is the one of u8)
    arena.release(first)  # the one before it is the last now
    assert (arena.frontier, arena.hole_count) == (end, 1)
    assert analyst.check(arena) == []


def test_a_hole_that_fits_is_used_before_the_frontier_is() -> None:
    arena = bare()
    where = arena.locate(28)  # none and ref (29) stand side by side: two objects of 88
    assert where is not None
    arena.release(28)
    arena.release(29)
    end = arena.frontier  # (the first release made the register at the end)
    assert (arena.hole_count, arena.hole_head) == (1, where)
    first = arena.make(
        parent=ids.TYPES, **SMALL, name="aaaaaaaaa"
    )  # 88 bytes (a name of 9): the front of the hole
    assert arena.locate(first) == where
    assert (arena.hole_count, arena.hole_head) == (
        1,
        where + 88,
    )  # what is left is the hole
    second = arena.make(parent=ids.TYPES, **SMALL, name="bbbbbbbbb")
    assert arena.locate(second) == where + 88
    assert (arena.hole_count, arena.hole_head) == (0, 0)  # the hole is filled up
    assert arena.frontier == end  # nothing was taken at the frontier
    assert analyst.check(arena) == []


def test_an_object_that_does_not_fit_any_hole_goes_to_the_frontier() -> None:
    arena = bare()
    arena.release(ids.U8)  # a hole of 80
    end = arena.frontier  # (the release made the register at the end)
    big = arena.make(parent=ids.UINT, type=ids.TYPE, name="big", payload=bytes(200))
    assert arena.locate(big) == end  # too big for the hole
    assert arena.hole_count == 1
    assert analyst.check(arena) == []


def test_a_hole_is_not_split_into_something_smaller_than_an_object() -> None:
    """A hole of 88 and an object of 80 leave 8: a hole is at least 8 bytes, so that is a hole."""
    arena = bare()
    where = arena.locate(ids.U8)
    assert where is not None
    arena.release(ids.U8)
    small = arena.make(
        parent=ids.UINT, type=ids.TYPE, name="12345678901234567"
    )  # 80: a name of 17 bytes
    assert arena.locate(small) == where
    made = arena.object(small)
    assert made is not None and made.size == 80
    rest = arena.at(where + 80)
    assert (rest.size, rest.id) == (8, None)  # what is left is a hole of 8
    assert (arena.hole_count, arena.hole_head) == (1, where + 80)
    assert analyst.check(arena) == []


def test_ids_are_given_again_lowest_first() -> None:
    arena = fresh()
    arena.release(ids.REF)
    arena.release(ids.NONE)
    arena.release(ids.METHOD)
    mint = arena.mint  # (the first release made the register, which took the id 42)
    assert arena.free_ids == [(28, 2), (31, 1)]  # none and ref are one range
    made = [arena.make(parent=ids.TYPES, **SMALL, name=f"n{i}") for i in range(4)]
    assert made == [28, 29, 31, mint]  # the free ids first, lowest first; then the mint
    assert arena.free_ids == []
    assert analyst.check(arena) == []


def test_a_released_type_gives_its_length_up() -> None:
    arena = fresh()
    assert arena.fixed_length(ids.U64) == 8
    arena.release(ids.U64)
    assert arena.fixed_length(ids.U64) is None
    again = arena.make(parent=ids.UINT, **SMALL, name="u64")
    assert again == ids.U64  # its id is back
    assert (
        arena.fixed_length(again) is None
    )  # but not its length: this is another object
    assert analyst.check(arena) == []


def test_a_released_room_is_cleaned_up_at_once() -> None:
    arena = fresh()
    where = arena.locate(ids.F64)
    assert where is not None
    arena.release(ids.F64)
    raw = arena.bytes()
    hole = arena.at(where)
    # the old bytes (its name, its words) are zeros: only the header of the hole is set
    header = 3 + (1 if hole.size < 256 + 4 else 2)
    assert not any(raw[where + header : where + hole.size])


def test_a_hole_is_a_valid_object_of_every_size() -> None:
    """From 8 bytes up past 64 KiB, the length of a hole takes 1, 2 and 4 bytes: each is whole and walked over."""
    for payload in (
        0,
        1,
        7,
        8,
        150,
        190,
        191,
        192,
        200,
        201,
        202,
        203,
        204,
        300,
        1000,
        4000,
        70000,
    ):
        arena = bootstrap.new_arena(1 << 18, with_schema=False, reserve=False)
        # the first release makes the register, and may grow its section: positions are only read after it
        arena.release(ids.REF)
        victim = arena.make(
            parent=ids.IMAGE, type=ids.MODULE, name="v", payload=bytes(payload)
        )
        arena.make(
            parent=ids.IMAGE, type=ids.MODULE, name="z"
        )  # behind it: its hole is no room at the end
        at = arena.locate(victim)
        made = arena.object(victim)
        assert at is not None and made is not None
        size = made.size
        arena.release(victim)
        hole = arena.at(at)
        assert (hole.size, hole.id) == (size, None), payload
        assert hole.payload is not None and not any(hole.payload)
        assert analyst.check(arena) == [], payload
        again = Arena.from_bytes(
            arena.bytes(), arena.capacity
        )  # and the arena that is opened accepts it
        holes = [(v.at, v.size) for v in arena.objects() if v.id is None]
        assert (
            at,
            size,
        ) in holes  # the victim's room, whole, among the holes of the band
        assert (again.hole_count, again.hole_head) == (len(holes), holes[0][0])


def test_the_register_grows_and_knows_every_released_id() -> None:
    """Releasing every second leaf makes ranges that are not next to each other: the register is made larger."""
    arena = fresh()
    holder = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="many", hold=True)
    leaves = [arena.make(parent=holder, type=ids.TYPE, name=f"l{i}") for i in range(40)]
    registers = set()
    for leaf in leaves[::2]:
        arena.release(leaf)
        registers.add(register_id(arena))
    assert (
        len(registers) > 1
    )  # it was made larger, more than once: each time a new object
    covered = {
        i for start, number in arena.free_ids for i in range(start, start + number)
    }
    live = {view.id for view in arena.objects() if view.id is not None}
    # every released id is in the register, unless the register itself took it (a larger one is a new object)
    assert set(leaves[::2]) - live <= covered
    assert covered.isdisjoint(live)  # and nothing in it is in use
    # the register knows everything the doors released: the check of the ids finds nothing it does not know
    assert gaps.find(arena) == arena.free_ids
    assert analyst.check(arena) == []
    # and the ids are given again, lowest first
    taken = [arena.make(parent=holder, type=ids.TYPE, name="t") for _ in range(5)]
    assert taken == sorted(covered)[:5]
    assert analyst.check(arena) == []


def test_no_ids_are_set_aside() -> None:
    arena = plain()
    assert gaps.find(arena) == []  # every id below the mint is an object
    # the image took the ids behind the base types, no jump
    assert (ids.FIELD, ids.IMAGE, ids.TEMP, arena.mint) == (33, 34, 41, 42)
    assert gaps.refill(arena) == 0 and arena.free_ids == []
    assert arena.make(parent=ids.IMAGE, type=ids.MODULE, name="next", hold=True) == 42


def test_a_register_that_is_not_well_formed_is_refused() -> None:
    arena = fresh()
    mint = arena.mint
    before = arena.bytes()
    for bad in (
        [(0, 1)],
        [(5, 0)],
        [(mint, 1)],
        [(5, mint)],
        [(9, 1), (3, 1)],
        [(3, 2), (5, 1)],
        [(3, 1)] * 2,
    ):
        with refused("invalid"):
            arena.set_free_ids(bad)
    # an id that an object has is not free: the arena would give it twice
    with refused("invalid"):
        arena.set_free_ids([(3, 1)])
    with refused("invalid"):
        arena.set_free_ids([(ids.U8, 1)])
    assert (
        arena.bytes() == before and register_id(arena) == 0
    )  # nothing was written, no register was made


def test_the_register_of_the_free_ids_is_no_type() -> None:
    arena = fresh()
    arena.release(ids.U8)
    register = register_id(arena)
    assert register != 0
    before = arena.bytes()
    with refused("invalid"):
        arena.make(
            parent=ids.IMAGE, type=register, name="thing"
        )  # an object of the register: nonsense
    assert arena.bytes() == before


def test_the_register_is_made_larger_whatever_the_objects_say() -> None:
    """Only the bootstrap names a type that does not exist yet. Even then an object that has the id of the
    register as its type cannot stop the register from being replaced by a larger one."""
    arena = fresh()
    holder = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="many", hold=True)
    leaves = [arena.make(parent=holder, type=ids.TYPE, name=f"l{i}") for i in range(30)]
    arena.release(leaves[0])  # makes the register
    arena.make(parent=holder, type=register_id(arena), name="odd", forward_type=True)
    first = register_id(arena)
    for leaf in leaves[
        2:24:2
    ]:  # ranges that are not next to each other: the register is replaced
        arena.release(leaf)
    assert register_id(arena) != first  # it was replaced
    live = [view.id for view in arena.objects() if view.id is not None]
    assert len(live) == len(set(live))  # no id twice
    registers = [view for view in arena.objects() if view.name == b"free ids"]
    assert [view.id for view in registers] == [
        register_id(arena)
    ]  # exactly one register: no orphan
    # (the object that names the old register as its type has a type that is gone: the analyst says so, nothing else)
    assert {f.law for f in analyst.check(arena)} == {"types"}


def test_the_register_can_be_written_again_from_the_check_of_the_ids() -> None:
    arena = fresh()
    for id in (9, 12, 15, 19):
        arena.release(id)
    known = arena.free_ids
    assert known == [(9, 1), (12, 1), (15, 1), (19, 1)]
    arena.set_free_ids(known)  # the same again: nothing changes
    assert arena.free_ids == known
    arena.set_free_ids(known[:1])  # a register that has forgotten three of them
    assert gaps.find(arena) == known != arena.free_ids
    assert gaps.refill(arena) == 4  # the check finds them, and writes them again
    assert arena.free_ids == known
    assert analyst.check(arena) == []


def test_an_arena_that_is_opened_keeps_its_holes_and_free_ids() -> None:
    arena = bare()
    for id in (9, 12, 30):
        arena.release(id)
    again = Arena.from_bytes(arena.bytes(), arena.capacity)
    assert (again.hole_count, again.hole_head, again.free_ids) == (
        3,
        arena.hole_head,
        [(9, 1), (12, 1), (30, 1)],
    )
    assert analyst.check(again) == []
    assert again.make(parent=ids.UINT, **SMALL, name="back") == 9


def test_the_analyst_names_a_hole_that_is_not_empty() -> None:
    arena = fresh()
    at = arena.locate(ids.U8)
    assert at is not None
    arena.release(ids.U8)
    arena.poke(at + 40, b"\x07")  # a byte of what was there, back in the hole
    assert {f.law for f in analyst.check(arena)} == {"holes"}


def test_the_analyst_names_a_world_that_miscounts_the_holes() -> None:
    arena = fresh()
    arena.release(ids.U8)
    arena.poke(world_at(arena, HOLE_COUNT), (5).to_bytes(8, "little"))
    # the world and the band disagree: the analyst says so (and open refuses the bytes)
    assert "holes" in {f.law for f in analyst.check(arena)}
    with pytest.raises(ObjectError):
        Arena.from_bytes(arena.bytes(), arena.capacity)


def test_the_analyst_names_a_free_id_that_is_in_use() -> None:
    arena = fresh()
    arena.release(ids.U8)  # makes the register, which holds the range (9, 1)
    register = arena.object(register_id(arena))
    assert register is not None
    where: dict[str, Any] = register.describe()
    # behind the doors: the first range now starts at u16, which is an object
    arena.poke(where["at"] + where["offsets"]["payload"], ids.U16.to_bytes(8, "little"))
    assert {f.law for f in analyst.check(arena)} == {"free ids"}


def test_the_analyst_names_holes_that_were_not_merged() -> None:
    arena = fresh()
    arena.release(30)
    arena.release(31)
    raw = bytearray(arena.bytes())
    # put two holes of 80 where the merged hole of 160 stands: the header of the second at +80
    first = arena.locate(30) or arena.hole_head
    raw[first : first + 160] = bytes(160)
    for at in (first, first + 80):
        raw[at : at + 8] = bytes([0x23, 0x10, 0x01, 76, 0, 0, 0, 0])
    with pytest.raises(ObjectError):
        # (the world counts one hole, the band has two: open refuses, which is what it is for)
        Arena.from_bytes(bytes(raw), arena.capacity)


def test_a_count_no_band_could_hold_is_broken_not_a_long_walk() -> None:
    """The count of a ring is a word of the band, so it is not trusted as the length of a walk."""
    arena = fresh()
    types = arena.object(ids.TYPES)
    assert types is not None
    types.set_word("hold_count", 2**60)
    with refused("broken"):
        arena.find(ids.TYPES, "nothing")
    with refused("broken"):
        arena.children(ids.TYPES)


def test_a_ring_that_runs_in_a_circle_of_its_own_ends_the_search() -> None:
    arena = fresh()
    view = arena.object(6)
    assert view is not None
    view.set_word("ring_next", 5)  # 5 and 6 now lead to each other and never to 7
    assert arena.find(ids.TYPES, "nothing") is None  # the count ends the walk
    assert arena.find(ids.TYPES, "module") == 5


# ---- move -------------------------------------------------------------------------------------


def test_move_hangs_an_object_under_another_holder() -> None:
    arena = fresh()
    at = arena.locate(ids.BOOL)
    arena.move(ids.BOOL, ids.UINT)
    assert arena.locate(ids.BOOL) == at  # the same id at the same place
    assert arena.children(ids.UINT) == [9, 10, 11, 12, 21]
    assert arena.children(ids.TYPES) == [4, 5, 6, 7, 8, 13, 18, *range(22, 34)]
    bool_ = arena.object(ids.BOOL)
    assert bool_ is not None
    assert bool_.word("ring_parent") == ids.UINT
    assert arena.find(ids.UINT, "bool") == ids.BOOL
    assert arena.find(ids.TYPES, "bool") is None
    assert analyst.check(arena) == []


def test_moving_to_the_same_holder_puts_the_object_last() -> None:
    arena = fresh()
    arena.move(9, ids.UINT)
    assert arena.children(ids.UINT) == [10, 11, 12, 9]
    assert analyst.check(arena) == []


def test_an_object_can_hang_under_the_root() -> None:
    """Only the root itself cannot move; anything can be hung under it."""
    arena = fresh()
    arena.move(ids.UINT, 0)
    assert arena.children(0) == [ids.PYMERGETIC, ids.UINT]
    assert arena.children(ids.TYPES)[:6] == [4, 5, 6, 7, 13, 18]
    uint = arena.object(ids.UINT)
    assert uint is not None
    assert uint.word("ring_parent") == 0
    root = arena.object(0)
    assert root is not None
    assert root.word("hold_count") == 2
    assert analyst.check(arena) == []


def test_a_holder_can_move_with_its_children() -> None:
    arena = fresh()
    arena.move(ids.UINT, ids.IMAGE)
    assert arena.children(ids.IMAGE) == [35, 36, 37, 38, 39, 40, 41, ids.UINT]
    assert arena.children(ids.UINT) == [9, 10, 11, 12]
    assert analyst.check(arena) == []


def test_move_into_the_last_place_of_an_empty_holder() -> None:
    arena = fresh()
    leaf = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="leaf", hold=True)
    arena.move(ids.INT, leaf)
    assert arena.children(leaf) == [ids.INT]
    assert analyst.check(arena) == []


@pytest.mark.parametrize(
    ("child", "holder", "reason"),
    [
        (0, ids.TYPES, "invalid"),  # the root hangs under nothing
        (ids.TYPES, ids.TYPES, "invalid"),  # under itself
        (ids.TYPES, ids.UINT, "invalid"),  # under its own child
        (ids.RXF, ids.IMAGE, "invalid"),  # under its own grandchild
        (ids.PYMERGETIC, ids.U8, "invalid"),  # a type holds nothing, and it is below
        (ids.UINT, ids.U8, "invalid"),  # a type holds nothing
        (ids.UINT, 99999, "missing"),
        (99999, ids.TYPES, "missing"),
    ],
)
def test_move_refuses_what_would_break_the_tree_and_writes_nothing(
    child: int, holder: int, reason: str
) -> None:
    arena = fresh()
    before = arena.bytes()
    with refused(reason):
        arena.move(child, holder)
    assert arena.bytes() == before


def test_a_released_object_cannot_move() -> None:
    arena = fresh()
    arena.release(ids.U8)
    with refused("missing"):
        arena.move(ids.U8, ids.TYPES)


# ---- the place in the ring ------------------------------------------------------------------


def test_make_hangs_an_object_in_front_of_a_child() -> None:
    arena = fresh()
    before = arena.children(ids.TYPES)
    middle = arena.make(parent=ids.TYPES, type=ids.TYPE, name="m", before=before[2])
    assert arena.children(ids.TYPES) == [*before[:2], middle, *before[2:]]
    first = arena.make(parent=ids.TYPES, type=ids.TYPE, name="f", before=before[0])
    assert arena.children(ids.TYPES)[:2] == [first, before[0]]
    types = arena.object(ids.TYPES)
    assert types is not None
    assert (
        types.word("hold_head") == first
    )  # in front of the first one: it is the first
    assert types.word("hold_count") == len(before) + 2
    last = arena.make(
        parent=ids.TYPES, type=ids.TYPE, name="l"
    )  # without `before`: last
    assert arena.children(ids.TYPES)[-1] == last
    assert analyst.check(arena) == []


def test_make_in_front_of_the_only_child() -> None:
    arena = fresh()
    leaf = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="leaf", hold=True)
    only = arena.make(parent=leaf, type=ids.TYPE, name="only")
    ahead = arena.make(parent=leaf, type=ids.TYPE, name="ahead", before=only)
    assert arena.children(leaf) == [ahead, only]
    assert arena.object(leaf).word("hold_head") == ahead  # type: ignore[union-attr]
    assert analyst.check(arena) == []


def test_move_hangs_an_object_in_front_of_a_child() -> None:
    arena = fresh()
    arena.move(ids.BOOL, ids.UINT, before=ids.U16)
    assert arena.children(ids.UINT) == [ids.U8, ids.BOOL, ids.U16, ids.U32, ids.U64]
    arena.move(ids.I8, ids.UINT, before=ids.U8)  # in front of the first one
    assert arena.children(ids.UINT) == [
        ids.I8,
        ids.U8,
        ids.BOOL,
        ids.U16,
        ids.U32,
        ids.U64,
    ]
    assert arena.object(ids.UINT).word("hold_head") == ids.I8  # type: ignore[union-attr]
    arena.move(ids.U8, ids.UINT, before=ids.U64)  # inside the ring it is in
    assert arena.children(ids.UINT) == [
        ids.I8,
        ids.BOOL,
        ids.U16,
        ids.U32,
        ids.U8,
        ids.U64,
    ]
    assert analyst.check(arena) == []


def test_before_has_to_be_a_child_of_that_holder_and_nothing_is_written_when_it_is_not() -> (
    None
):
    arena = fresh()
    before = arena.bytes()
    with refused("invalid"):
        arena.make(
            parent=ids.UINT, type=ids.TYPE, name="x", before=ids.I8
        )  # a child of int, not of uint
    with refused("missing"):
        arena.make(parent=ids.UINT, type=ids.TYPE, name="x", before=99999)
    with refused("invalid"):
        arena.move(ids.BOOL, ids.UINT, before=ids.I8)
    with refused("invalid"):
        arena.move(ids.U8, ids.UINT, before=ids.U8)  # in front of itself
    with refused("missing"):
        arena.move(ids.BOOL, ids.UINT, before=99999)
    assert arena.bytes() == before


# ---- random operations against a model --------------------------------------------------------


class Tree:
    """The tree as lists: who holds whom, in the order of the rings (the register of the free ids is no part of it)."""

    def __init__(self, arena: Arena) -> None:
        self.children: dict[int, list[int]] = {}
        self.parent: dict[int, int] = {}
        self.names: dict[int, bytes | None] = {}
        for view in arena.objects():
            id = view.id
            assert id is not None
            self.names[id] = view.name
            if view.word("hold_head") is not None:
                self.children[id] = arena.children(id)
        for holder, kids in self.children.items():
            for kid in kids:
                self.parent[kid] = holder

    def below(self, id: int, ancestor: int) -> bool:
        """Is `id` the ancestor, or somewhere below it."""
        while True:
            if id == ancestor:
                return True
            if id == 0:
                return False
            id = self.parent[id]

    def find(self, holder: int, name: bytes) -> int | None:
        for kid in self.children[holder]:
            if self.names[kid] == name:
                return kid
        return None

    def put(self, holder: int, id: int, before: int | None) -> None:
        kids = self.children[holder]
        kids.insert(len(kids) if before is None else kids.index(before), id)
        self.parent[id] = holder


def shown(arena: Arena, holder: int) -> list[int]:
    """The children of a holder as the model knows them: without the register of the free ids."""
    register = register_id(arena)
    return [child for child in arena.children(holder) if child != register]


@pytest.mark.parametrize("seed", seeds(20))
def test_random_operations_keep_every_law_and_agree_with_the_model(seed: int) -> None:
    rng = random.Random(seed)
    arena = fresh()
    tree = Tree(arena)
    # a field of the schema is not moved: it describes the type it hangs under, so moving it changes the schema
    # (the analyst finds that, as it should)
    alive = [
        i
        for i in tree.names
        if i != 0
        and not any(v.id == i and v.type == ids.FIELD for v in arena.objects())
    ]
    made_here: list[
        int
    ] = []  # only these are released: the types of the start are in use
    pool = [b"a", b"b", b"c", b"", None]

    for step in range(250):
        operation = rng.choice(
            ["make", "make", "make", "release", "release", "move", "move", "find"]
        )
        holders = [h for h in tree.children if h in tree.names]
        if operation == "make":
            holder = rng.choice(holders)
            name = rng.choice(pool)
            hold = rng.random() < 0.5
            before = rng.choice([None, None, *tree.children[holder]])
            id = arena.make(
                parent=holder,
                type=ids.MODULE if hold else ids.TYPE,
                name=name,
                hold=hold,
                before=before,
            )
            tree.names[id] = name
            tree.put(holder, id, before)
            if hold:
                tree.children[id] = []
            alive.append(id)
            made_here.append(id)
        elif operation == "release" and made_here:
            id = rng.choice(made_here)
            if tree.children.get(id):
                with refused("invalid"):
                    arena.release(id)
            else:
                arena.release(id)
                tree.children[tree.parent[id]].remove(id)
                del tree.parent[id], tree.names[id]
                tree.children.pop(id, None)
                alive.remove(id)
                made_here.remove(id)
        elif operation == "move":
            id = rng.choice(alive)
            holder = rng.choice(holders)
            before = rng.choice(
                [None, None, *[kid for kid in tree.children[holder] if kid != id]]
            )
            if tree.below(holder, id):
                with refused("invalid"):
                    arena.move(id, holder, before=before)
            else:
                arena.move(id, holder, before=before)
                tree.children[tree.parent[id]].remove(id)
                tree.put(holder, id, before)
        else:
            holder = rng.choice(holders)
            name = rng.choice([b"a", b"b", b"c", b"", b"d"])
            assert arena.find(holder, name) == tree.find(holder, name)
        if step % 25 == 0:
            assert analyst.check(arena) == [], (seed, step, operation)

    assert analyst.check(arena) == []
    for holder, kids in tree.children.items():
        assert shown(arena, holder) == kids
    assert arena.hole_count == sum(1 for view in arena.objects() if view.id is None)
    # what the model has is what the arena has (and the register of the free ids), by walking the band
    live = {view.id for view in arena.objects() if view.id is not None}
    assert live == set(tree.names) | {0} | ({register_id(arena)} - {0})
    # the register knows every id the doors released
    assert gaps.find(arena) == arena.free_ids
    again = Arena.from_bytes(arena.bytes(), arena.capacity)
    assert analyst.check(again) == []
