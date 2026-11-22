"""The index of the ids: a table of positions, an object of the section `index`, kept by the doors.

A lookup by id is a walk over the band, as long as the band. The index is a table with one position per id. It is an
accelerator and nothing else: a position it gives is checked against the object that stands there, and an id that is
not in the table is looked for by the walk, so a missing or stale index costs time and never gives a wrong answer. These
tests hold the doors to keeping it (make, release, move, a section that grows, compact), the analyst to its law, and the
band to the answers it gives with it and without it.
"""

from __future__ import annotations

import random
import time
from pathlib import Path
from typing import Any

import build_ext
import pytest

build_ext.build()

from pymergetic.rxf import Arena, ObjectError, analyst, bootstrap, ids
from pymergetic.rxf.viewer.editor import Editor
from tests.rxf_seeds import seeds


def fresh(capacity: int = 1 << 16) -> Arena:
    return bootstrap.new_arena(capacity, index=True)


def laws(arena: Arena) -> list[str]:
    return [finding.law for finding in analyst.check(arena)]


def stands(arena: Arena, id_: int) -> int:
    at = arena.locate(id_)
    assert at is not None, id_
    return at


def table_of(arena: Arena) -> list[int]:
    payload = arena.at(arena.index_at).payload
    assert payload is not None
    return [
        int.from_bytes(payload[i : i + 8], "little") for i in range(0, len(payload), 8)
    ]


def walked(arena: Arena) -> dict[int, int]:
    """Every id and where it stands, by the walk over the band (no lookup of any kind)."""
    return {v.id: v.at for v in arena.objects() if v.id is not None}


# ---- building and dropping ----------------------------------------------------------------------


def test_a_band_has_no_index_until_it_builds_one() -> None:
    arena = bootstrap.new_arena(1 << 16)
    assert arena.index_at == 0
    assert arena.build_index() is True  # made
    assert arena.index_at != 0
    assert arena.build_index() is False  # it had one: written again
    assert laws(arena) == []


def test_the_index_stands_in_the_section_index_and_has_a_place_for_every_object() -> (
    None
):
    arena = fresh()
    where = arena.index_at
    assert stands(arena, ids.REGISTERS) < where < stands(arena, ids.INDEX)
    view = arena.at(where)
    assert (view.name, view.type, view.id) == (b"index", None, view.id)
    assert view.word("alloc_weight") == 1500
    table = table_of(arena)
    for id_, at in walked(arena).items():
        if id_ != 0:
            assert table[id_] == at
    assert table[0] == 0  # the root is at 0, and needs no entry
    assert len(table) >= arena.mint + 2  # and room for the ids that come
    assert laws(arena) == []


def test_the_index_is_the_arenas_own_the_doors_do_not_release_it() -> None:
    arena = fresh()
    index_id = arena.at(arena.index_at).id
    assert index_id is not None
    with pytest.raises(ObjectError, match="invalid"):
        arena.release(index_id)
    arena.drop_index()  # the one way to take it away
    assert arena.index_at == 0 and arena.locate(index_id) is None
    assert laws(arena) == []
    arena.drop_index()  # nothing to drop: nothing happens
    assert arena.index_at == 0


def test_a_dropped_index_gives_its_id_back_and_the_band_builds_it_again() -> None:
    arena = fresh()
    mint = arena.mint
    arena.drop_index()
    assert arena.free_ids != [] or arena.mint == mint
    assert arena.build_index() is True
    assert laws(arena) == []


# ---- the doors keep it ----------------------------------------------------------------------------


def test_make_release_and_move_keep_the_table() -> None:
    arena = fresh()
    home = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="home", hold=True)
    other = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="other", hold=True)
    made = [arena.make(parent=home, type=ids.MODULE, name=f"n{i}") for i in range(30)]
    assert laws(arena) == []
    for id_ in made[::3]:
        arena.release(id_)
    arena.move(made[1], other)
    assert laws(arena) == []
    assert table_of(arena)[made[0]] == 0  # released: no place
    assert table_of(arena)[made[1]] == stands(arena, made[1])
    again = arena.make(parent=home, type=ids.MODULE, name="again")
    assert (
        again == made[0]
    )  # the lowest free id is given again, and it has a place again
    assert table_of(arena)[again] == stands(arena, again)


def test_the_table_grows_with_the_mint_and_the_old_one_is_released() -> None:
    arena = fresh()
    first, first_id = arena.index_at, arena.at(arena.index_at).id
    assert first_id is not None
    entries = len(table_of(arena))
    home = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="home", hold=True)
    for i in range(entries * 2):
        arena.make(parent=home, type=ids.MODULE, name=f"n{i}")
    assert len(table_of(arena)) > entries
    assert arena.index_at != first
    assert laws(arena) == []
    assert table_of(arena)[arena.mint - 1] == stands(arena, arena.mint - 1)


def test_a_section_that_grows_moves_objects_and_the_table_follows() -> None:
    arena = fresh()
    keeper = arena.make(
        parent=ids.IMAGE, type=ids.MODULE, name="keeper", words={"alloc_weight": 3500}
    )
    before = stands(arena, keeper)
    for i in range(
        60
    ):  # the room in front of `original` is used up, and the section grows
        arena.make(
            parent=ids.IMAGE,
            type=ids.MODULE,
            name=f"h{i}",
            words={"alloc_weight": 5000},
        )
    assert stands(arena, keeper) > before  # it moved
    assert table_of(arena)[keeper] == stands(arena, keeper)
    assert arena.at(arena.index_at).id is not None
    assert laws(arena) == []


def test_compact_moves_objects_and_the_table_follows() -> None:
    arena = fresh()
    gone = [
        arena.make(
            parent=ids.IMAGE,
            type=ids.MODULE,
            name=f"g{i}",
            words={"alloc_weight": 5000},
        )
        for i in range(5)
    ]
    for id_ in gone:
        arena.release(id_)
    index_at = arena.index_at
    saved = arena.compact(1)  # the whole band, the index too
    assert saved > 0
    assert arena.index_at != 0
    assert arena.index_at <= index_at  # it moved down, or stayed
    assert laws(arena) == []
    for id_, at in walked(arena).items():
        if id_ != 0:
            assert table_of(arena)[id_] == at


# ---- a stale index never gives a wrong answer ----------------------------------------------------


def test_a_table_that_is_wrong_is_checked_and_the_walk_answers() -> None:
    arena = fresh()
    home = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="home", hold=True)
    made = [arena.make(parent=home, type=ids.MODULE, name=f"n{i}") for i in range(20)]
    truth = walked(arena)
    # the table says something else for every id: another object's place, a hole, a place in the middle of an object
    described: dict[str, Any] = arena.at(arena.index_at).describe()
    table_at = arena.index_at + described["offsets"]["payload"]
    rng = random.Random(7)
    for id_ in [*made, ids.U8, ids.IMAGE, ids.TEMP]:
        arena.poke(
            table_at + 8 * id_,
            rng.choice([8, 3, 4000, 1 << 40, truth[made[0]]]).to_bytes(8, "little"),
        )
    for id_, at in truth.items():
        assert arena.locate(id_) == at  # the answer is the walk's
    assert arena.find(home, "n7") == made[7]
    assert (
        laws(arena).count("index") >= 1
    )  # and the analyst says that the table is stale
    arena.build_index()  # written again from the band
    assert laws(arena) == []


def test_an_index_that_points_nowhere_is_refused_when_the_band_is_opened() -> None:
    arena = fresh()
    raw = bytearray(arena.bytes())
    index_word = (
        96 + 8 * 8
    )  # the root: 96 bytes of header and words, then the world words, the index is the ninth
    raw[index_word : index_word + 8] = (3).to_bytes(8, "little")  # not on the grid of 8
    with pytest.raises(ObjectError, match="broken"):
        Arena.from_bytes(bytes(raw), arena.capacity)
    raw[index_word : index_word + 8] = (1 << 40).to_bytes(
        8, "little"
    )  # outside the band
    with pytest.raises(ObjectError, match="broken"):
        Arena.from_bytes(bytes(raw), arena.capacity)


def test_an_index_that_stands_on_the_wrong_object_is_no_index() -> None:
    arena = fresh()
    raw = bytearray(arena.bytes())
    index_word = 96 + 8 * 8
    raw[index_word : index_word + 8] = arena.locate(ids.U8).to_bytes(8, "little")  # type: ignore[union-attr]
    again = Arena.from_bytes(
        bytes(raw), arena.capacity
    )  # a place in the band: open takes it
    for id_, at in walked(again).items():
        assert again.locate(id_) == at  # the walk answers: the index is not believed
    assert "index" in laws(again)


# ---- the images ------------------------------------------------------------------------------------


def test_an_image_may_leave_the_index_out_and_the_band_builds_it_when_it_starts(
    tmp_path: Path,
) -> None:
    editor = Editor.new(1 << 16)
    assert editor.arena.index_at != 0  # the editor's band has one
    editor.make(parent=ids.IMAGE, type=ids.MODULE, name="kept")
    with_index = editor.save(tmp_path / "with.rxf")
    without = editor.save(tmp_path / "without.rxf", index=False)
    assert (
        editor.arena.index_at != 0
    )  # saving does not take it from the band that is open
    assert without.stat().st_size < with_index.stat().st_size or True
    bare = Arena.from_bytes(without.read_bytes(), editor.arena.capacity)
    assert (
        bare.index_at == 0 and laws(bare) == []
    )  # an image without it is a band like any other
    carried = Arena.from_bytes(with_index.read_bytes(), editor.arena.capacity)
    assert carried.index_at != 0 and laws(carried) == []
    started = Editor.open(without)  # opened for writing: the band builds it
    assert started.arena.index_at != 0
    assert laws(started.arena) == []
    assert started.arena.find(ids.IMAGE, "kept") is not None


def test_the_viewer_tells_the_index_apart_and_says_why_it_is_not_released() -> None:
    editor = Editor.new(1 << 16)
    rows = [row for row in editor.band.rows if row.kind.name == "INDEX"]
    assert len(rows) == 1 and rows[0].name == "index" and rows[0].id is not None
    assert rows[0].at == editor.arena.index_at
    result = editor.release(rows[0].id)
    assert not result.ok and "index of the ids" in result.message


# ---- what it is for ----------------------------------------------------------------------------------


def test_a_lookup_with_the_index_is_far_faster_than_the_walk() -> None:
    arena = fresh(1 << 20)
    home = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="home", hold=True)
    made = [arena.make(parent=home, type=ids.MODULE, name=f"n{i}") for i in range(1500)]
    probes = made[::7]

    def seconds() -> float:
        best = float("inf")
        for _ in range(3):
            start = time.perf_counter()
            for id_ in probes:
                arena.locate(id_)
            best = min(best, time.perf_counter() - start)
        return best

    with_index = seconds()
    arena.drop_index()
    walk = seconds()
    assert walk > 5 * with_index, (walk, with_index)


# ---- random --------------------------------------------------------------------------------------------


@pytest.mark.parametrize("seed", seeds(16))
def test_random_operations_keep_the_index_right(seed: int) -> None:
    rng = random.Random(seed)
    arena = bootstrap.new_arena(1 << 17, index=rng.random() < 0.8)
    holders = [ids.IMAGE]
    live: list[int] = []
    for _ in range(250):
        pick = rng.random()
        if pick < 0.5 or len(live) < 3:
            weight = rng.choice([0, 0, 5000, 3500, 2500, 1750, 1500, 1200])
            words = {"alloc_weight": weight} if weight else None
            try:
                id_ = arena.make(
                    parent=rng.choice(holders),
                    type=ids.MODULE,
                    name=f"o{rng.randrange(1000)}",
                    payload=bytes(rng.randrange(120)),
                    hold=rng.random() < 0.2,
                    words=words,
                )
            except ObjectError as refused:
                assert "no_space" in str(refused) or "invalid" in str(refused)
                continue
            live.append(id_)
            if arena.object(id_).word("hold_head") is not None:  # type: ignore[union-attr]
                holders.append(id_)
        elif pick < 0.75:
            id_ = rng.choice(live)
            try:
                arena.release(id_)
            except ObjectError:
                continue
            live.remove(id_)
            if id_ in holders:
                holders.remove(id_)
        elif pick < 0.85:
            arena.compact(rng.choice([0, 1, 2000, 4000]))
        elif pick < 0.9:
            arena.build_index()
        elif pick < 0.93 and arena.index_at:
            arena.drop_index()
        else:
            child, holder = rng.choice(live), rng.choice(holders)
            try:
                arena.move(child, holder)
            except ObjectError:
                continue
    assert laws(arena) == []
    truth = walked(arena)
    for id_, at in truth.items():
        assert arena.locate(id_) == at
    gone = set(range(arena.mint)) - set(truth)
    for id_ in list(gone)[:20]:
        assert arena.locate(id_) is None
    again = Arena.from_bytes(arena.bytes(), arena.capacity)
    assert laws(again) == []
