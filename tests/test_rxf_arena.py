"""The arena and the band in it, held to the documentation and to its own laws.

- the fill of an empty arena makes the 42 objects of "Bootstrap objects" at the
  positions and with the sizes the documentation lists, and the band ends at 6784
- the laws of the band (rxf.analyst) hold on the fill and on random bands, and
  the analyst names a law when something breaks it behind the doors
- a door that refuses leaves no trace; room is reserved and then committed
- an arena that is opened from its bytes is the same arena
"""

from __future__ import annotations

import gc
import random
from typing import Any

import build_ext
import pytest

build_ext.build()

from pymergetic.rxf import Arena, ObjectError, analyst, bootstrap, ids
from tests import rxf_model as model
from tests.rxf_doc import END, GAPS, HELD, PLACES, TREE
from tests.rxf_seeds import seeds


# Where the root keeps what it holds: read from the root of a filled arena, so that the damage below
# lands on the words it means to damage.
def _describe_the_root() -> dict[str, Any]:
    root = bootstrap.new_arena(1 << 14, with_schema=False, reserve=False).object(0)
    assert root is not None
    return root.describe()


_ROOT = _describe_the_root()
_ROOT_WORDS = list(_ROOT["words"])
CONTEXT = _ROOT["offsets"][
    "context"
]  # the world: limit, frontier, mint, hole head, hole count, free ranges
PAYLOAD = _ROOT["offsets"][
    "payload"
]  # the lengths of the types, then the register of the free ids
FRONTIER, MINT, HOLE_HEAD, HOLE_COUNT, FREE_IDS = (
    CONTEXT + 8 * i for i in (1, 2, 3, 4, 5)
)


def root_word_at(name: str) -> int:
    return _ROOT["offsets"]["words"] + 8 * _ROOT_WORDS.index(name)


def poke_word(arena: Arena, id: int, name: str, value: int) -> None:
    """Overwrite a word of an object behind the doors of the arena."""
    view = arena.object(id)
    assert view is not None
    where: dict[str, Any] = view.describe()
    index = list(where["words"]).index(name)
    arena.poke(
        where["at"] + where["offsets"]["words"] + 8 * index, value.to_bytes(8, "little")
    )


@pytest.fixture(scope="module")
def filled() -> Arena:
    return bootstrap.new_arena(1 << 14, with_schema=False)


# ---- the fill --------------------------------------------------------------------------------


def test_the_fill_places_the_objects_where_the_documentation_says(
    filled: Arena,
) -> None:
    got = [(v.id, v.at, v.size) for v in filled.objects() if v.id is not None]
    assert got == [(id, at, size) for id, _name, at, size in PLACES]
    # and in front of each border the room that is its section's reserve: a hole
    assert [(v.at, v.size) for v in filled.objects() if v.id is None] == GAPS
    assert filled.frontier == END
    assert len(got) == 42


def test_the_fill_names_the_objects_as_the_documentation_does(filled: Arena) -> None:
    for id, name, _at, _size in PLACES:
        view = filled.object(id)
        assert view is not None
        assert view.name == (name.encode() if name else None), id


def test_the_fill_builds_the_tree_of_the_documentation(filled: Arena) -> None:
    for id, (parent, type_, bases) in TREE.items():
        view = filled.object(id)
        assert view is not None, id
        assert view.type == type_, id
        assert view.word("ring_parent") == parent, id
        if id == 0:
            continue  # the context of the root is the world, checked below
        expected = (
            [0, 0]
            if id in range(35, 42)
            else None
            if bases is None
            else [len(bases), *bases]
        )
        assert view.context == expected, (
            id
        )  # a border: the words of equipment and build
    for holder, count in HELD.items():
        view = filled.object(holder)
        assert view is not None
        assert view.word("hold_count") == count, holder


def test_the_rings_run_in_the_order_the_objects_were_made(filled: Arena) -> None:
    first = filled.object(3)
    assert first is not None
    ring: list[int] = []
    at = first.word("hold_head")
    while at not in ring:
        assert at is not None
        ring.append(at)
        view = filled.object(at)
        assert view is not None
        at = view.word("ring_next")
    assert ring == [4, 5, 6, 7, 8, 13, 18, *range(21, 34)]


def test_the_root_carries_the_world(filled: Arena) -> None:
    root = filled.object(0)
    assert root is not None
    # limit, frontier, mint, hole head, hole count, free ranges, epoch (even: no door is writing)
    world = root.context
    assert world is not None
    assert world[:6] == [1 << 14, END, 42, GAPS[0][0], len(GAPS), 0]
    assert world[6] == filled.epoch and filled.epoch % 2 == 0
    assert (filled.limit, filled.frontier, filled.mint) == (1 << 14, END, 42)
    assert root.size == 424  # the weight is a byte of the prefix, no word
    assert root.word("alloc_weight") == 255  # pinned
    assert root.word("alloc_span") == 424
    assert root.word("alloc_next") == 424  # the anchor: the first object placed
    assert root.word("identity_prev") == 41  # the newest
    assert root.word("identity_next") == 1  # the oldest
    assert root.word("ring_parent") is None  # the root is in no ring
    assert root.name is None
    # "rxf0bj!" and a zero
    at = root_word_at("magic")
    assert filled.bytes()[at : at + 8] == b"rxf0bj!\x00"


def test_the_root_holds_the_lengths_the_types_give(filled: Arena) -> None:
    """One byte for every type id below 256: its payload length, or 0xFF when it gives none."""
    root = filled.object(0)
    assert root is not None
    payload = root.payload
    assert payload is not None and len(payload) == 256
    assert payload[:256] == bytes(model.FIXED.get(id, 0xFF) for id in range(256))
    for type_, length in model.FIXED.items():
        assert filled.fixed_length(type_) == length
    assert filled.fixed_length(ids.MODULE) is None
    assert filled.fixed_length(300) is None  # types from 256 up give none


def test_a_type_gives_its_length_before_it_has_instances(filled: Arena) -> None:
    arena = bootstrap.new_arena(1 << 14, with_schema=False, reserve=False)
    arena.set_fixed_length(ids.U8, 1)  # the length it already has: nothing changes
    arena.set_fixed_length(ids.BYTES, 12)  # no instances yet
    assert arena.fixed_length(ids.BYTES) == 12
    value = arena.make(parent=ids.IMAGE, type=ids.BYTES, payload=bytes(12))
    twelve = arena.object(value)
    assert twelve is not None
    assert (
        twelve.describe()["payload_width"] == 0
    )  # the root says 12: the object does not
    with pytest.raises(ObjectError, match="invalid"):
        arena.set_fixed_length(ids.BYTES, 13)  # its instance would change its size
    arena.make(parent=ids.IMAGE, type=ids.U8, payload=b"\x01")  # now u8 has an instance
    with pytest.raises(ObjectError, match="invalid"):
        arena.set_fixed_length(ids.U8, 2)
    with pytest.raises(ObjectError, match="invalid"):
        arena.set_fixed_length(ids.MODULE, 255)  # 255 is how the root says "none"
    with pytest.raises(ObjectError, match="invalid"):
        arena.set_fixed_length(300, 1)  # only the ids below 256 can give one
    with pytest.raises(ObjectError, match="missing"):
        arena.set_fixed_length(200, 1)  # an object that is not there
    assert analyst.check(arena) == []
    again = Arena.from_bytes(arena.bytes(), arena.capacity)
    assert again.fixed_length(ids.BYTES) == 12
    assert analyst.check(again) == []


def test_a_value_of_a_type_that_gives_its_length_has_none_of_its_own(
    filled: Arena,
) -> None:
    arena = bootstrap.new_arena(1 << 14, with_schema=False, reserve=False)
    value = arena.make(parent=ids.IMAGE, type=ids.U8, payload=b"\x07")
    view = arena.object(value)
    assert view is not None
    assert (
        view.size == 64 and view.payload == b"\x07"
    )  # "list element, value" of the kinds
    assert view.describe()["payload_width"] == 0
    other = arena.make(
        parent=ids.IMAGE, type=ids.U8, payload=b"\x07\x08"
    )  # not the length it gives: it says it
    assert arena.object(other).describe()["payload_width"] == 1  # type: ignore[union-attr]
    assert analyst.check(arena) == []
    again = Arena.from_bytes(arena.bytes(), arena.capacity)
    assert [v.payload for v in again.objects() if v.id in (value, other)] == [
        b"\x07",
        b"\x07\x08",
    ]


def test_an_object_cannot_have_a_type_that_does_not_exist() -> None:
    arena = bootstrap.new_arena(1 << 14, with_schema=False, reserve=False)
    before = arena.bytes()
    with pytest.raises(ObjectError, match="missing"):
        arena.make(parent=ids.IMAGE, type=999)
    assert arena.bytes() == before
    assert arena.make(
        parent=ids.IMAGE, type=ids.MODULE, name="ok"
    )  # a type that exists is fine


def test_the_image_takes_the_next_ids(filled: Arena) -> None:
    """No id is set aside: what is made behind the base types takes the next id."""
    ids_ = [v.id for v in filled.objects() if v.id is not None]
    assert ids_[31:42] == [31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41]
    assert ids_[34] == ids.IMAGE == 34


def test_the_bootstrap_is_the_base_types_and_nothing_else() -> None:
    arena = bootstrap.new_arena(1 << 14, image=False, with_schema=False, reserve=False)
    got = [(v.id, v.at, v.size) for v in arena.objects()]
    assert [id for id, _at, _size in got] == list(range(34))  # ids 0 to 33
    assert (arena.frontier, arena.mint) == (3240, 34)  # where the image would start
    assert got == [(id, at, size) for id, _name, at, size in PLACES[:34]]
    assert arena.find(ids.RXF, "image") is None
    assert analyst.check(arena) == []


def test_the_image_is_a_step_behind_the_bootstrap() -> None:
    arena = bootstrap.new_arena(1 << 14, image=False, with_schema=False)
    bootstrap.fill_image(arena)
    assert [(v.id, v.at, v.size) for v in arena.objects() if v.id is not None] == [
        (id, at, size) for id, _name, at, size in PLACES
    ]
    assert arena.frontier == END
    assert analyst.check(arena) == []


def test_the_fill_keeps_every_law(filled: Arena) -> None:
    assert analyst.check(filled) == []


def test_the_borders_say_their_weight_and_reserve(filled: Arena) -> None:
    for id, (weight, reserve) in bootstrap.BORDER_WEIGHTS.items():
        view = filled.object(id)
        assert view is not None
        assert (view.word("alloc_weight"), view.word("alloc_reserve")) == (
            weight,
            reserve,
        )
        assert view.context == [0, 0]
        assert view.word("alloc_span") is None  # a border carries no span in its caps


# ---- one object in the arena --------------------------------------------------------------------


def test_an_object_is_what_make_was_told() -> None:
    arena = bootstrap.new_arena(1 << 13, with_schema=False, reserve=False)
    id = arena.make(
        parent=ids.TYPES,
        type=ids.TYPE,
        name="thing",
        payload=b"abc",
        context=[7, 8],
        words={"alloc_weight": 99, "magic": 5},
    )
    view = arena.object(id)
    assert view is not None
    assert (view.type, view.name, view.payload, view.context) == (
        ids.TYPE,
        b"thing",
        b"abc",
        [7, 8],
    )
    assert (
        view.word("alloc_weight"),
        view.word("magic"),
        view.word("alloc_reserve"),
    ) == (
        99,
        5,
        None,
    )
    assert view.word("ring_parent") == ids.TYPES
    assert view.word("alloc_span") is None
    with pytest.raises(ObjectError, match="missing"):
        view.set_word("alloc_reserve", 1)  # the object has not switched the word on
    view.set_word("magic", 6)
    assert view.word("magic") == 6
    assert analyst.check(arena) == []


def test_a_span_that_is_zero_becomes_the_size() -> None:
    arena = bootstrap.new_arena(1 << 13, with_schema=False, reserve=False)
    id = arena.make(parent=ids.TYPES, type=ids.TYPE, name="t", words={"alloc_span": 0})
    view = arena.object(id)
    assert view is not None
    assert view.word("alloc_span") == view.size


def test_the_type_is_set_inside_the_width_the_caps_chose() -> None:
    arena = bootstrap.new_arena(1 << 13, with_schema=False, reserve=False)
    view = arena.object(ids.U8)
    assert view is not None
    view.set_type(ids.TYPE)
    assert view.type == ids.TYPE
    with pytest.raises(ObjectError, match="invalid"):
        view.set_type(256)  # one byte wide
    root = arena.object(ids.TYPE)
    assert root is not None
    with pytest.raises(ObjectError, match="invalid"):
        root.set_type(1)  # the origin of the types has no type at all


def test_a_view_keeps_its_arena_alive() -> None:
    arena = bootstrap.new_arena(1 << 13, with_schema=False, reserve=False)
    view = arena.object(ids.MODULE)
    assert view is not None
    del arena
    gc.collect()
    assert view.name == b"module"


def test_the_arena_refuses_what_is_not_made_of_it() -> None:
    with pytest.raises(ValueError, match="at least the root"):
        Arena(100)
    arena = Arena(1024)
    with pytest.raises(ValueError, match="at most 255"):
        arena.make(parent=0, name=b"x" * 256)
    with pytest.raises(ValueError, match="at most 255"):
        arena.make(parent=0, context=[0] * 256)
    with pytest.raises(ValueError, match="gives this word"):
        arena.make(parent=0, words={"identity_me": 5})
    with pytest.raises(ValueError, match="gives this word"):
        arena.make(parent=0, words={"hold_head": 5})
    with pytest.raises(ValueError, match="no such word"):
        arena.make(parent=0, words={"nothing": 5})
    with pytest.raises(ValueError, match="forward"):
        arena.set_mint(0)
    with pytest.raises(ObjectError, match="missing"):
        arena.at(arena.frontier)
    with pytest.raises(ObjectError, match="missing"):
        arena.at(3)  # not on the grid


def test_a_refusal_leaves_no_trace() -> None:
    arena = bootstrap.new_arena(1 << 13, with_schema=False, reserve=False)
    before = arena.bytes()
    mint = arena.mint
    with pytest.raises(ObjectError, match="missing"):
        arena.make(parent=9999, type=ids.U8, payload=b"\x01")  # no such parent
    with pytest.raises(ObjectError, match="invalid"):
        arena.make(parent=ids.U8, type=ids.U8, payload=b"\x01")  # a u8 holds nothing
    with pytest.raises(ObjectError, match="no_space"):
        arena.make(parent=ids.TYPES, type=ids.TYPE, name="big", payload=bytes(1 << 13))
    assert arena.bytes() == before
    assert arena.mint == mint
    assert analyst.check(arena) == []


def test_the_room_is_reserved_and_then_committed() -> None:
    arena = Arena(1024)
    at = arena.reserve(64)
    assert at == arena.frontier == 424  # nothing was taken
    assert arena.reserve(64) == at
    arena.commit(at, 48)
    assert arena.frontier == 424 + 48
    with pytest.raises(ObjectError, match="invalid"):
        arena.commit(at, 8)  # the room is taken: the frontier moved on
    with pytest.raises(ObjectError, match="invalid"):
        arena.commit(arena.frontier, 5)  # not a multiple of 8
    with pytest.raises(ObjectError, match="no_space"):
        arena.reserve(1024)
    with pytest.raises(ObjectError, match="invalid"):
        arena.commit(arena.frontier, 4096)


def test_the_arena_runs_out_of_room_and_stays_whole() -> None:
    arena = bootstrap.new_arena(
        END, with_schema=False
    )  # exactly the room the fill needs
    assert arena.frontier == arena.limit
    before = arena.bytes()
    with pytest.raises(ObjectError, match="no_space"):
        arena.make(parent=ids.TYPES, type=ids.TYPE, name="no")
    assert arena.bytes() == before
    assert analyst.check(arena) == []


def test_an_arena_too_small_for_the_fill_runs_out_in_the_middle() -> None:
    arena = Arena(END - 8)
    bootstrap.fill(arena)  # the base types fit
    with pytest.raises(ObjectError, match="no_space"):
        bootstrap.fill_image(arena)
    assert arena.frontier <= arena.limit
    assert [f.law for f in analyst.check(arena) if f.law != "types"] == []


# ---- opened from bytes ------------------------------------------------------------------------------


def test_an_arena_opened_from_its_bytes_is_the_same_arena() -> None:
    arena = bootstrap.new_arena(1 << 14, with_schema=False, reserve=False)
    again = Arena.from_bytes(arena.bytes(), 1 << 14)
    assert again.bytes() == arena.bytes()
    assert analyst.check(again) == []
    again.make(parent=ids.TYPES, type=ids.TYPE, name="more")
    assert analyst.check(again) == []
    assert again.frontier > arena.frontier


def test_an_arena_can_be_opened_in_more_room() -> None:
    arena = bootstrap.new_arena(1 << 13, with_schema=False, reserve=False)
    bigger = Arena.from_bytes(arena.bytes(), 1 << 16)
    assert (bigger.capacity, bigger.limit) == (1 << 16, 1 << 16)
    with pytest.raises(ValueError, match="more room than there is"):
        Arena.from_bytes(arena.bytes(), arena.frontier)
    with pytest.raises(ValueError, match="smaller than the bytes"):
        Arena.from_bytes(arena.bytes(), 100)
    with pytest.raises(ObjectError):
        Arena.from_bytes(b"\x00" * 256)  # no root


def opened(
    damage: dict[int, bytes] | None = None,
    *,
    size: int | None = None,
    cut: int | None = None,
) -> Arena:
    """Bytes of the filled arena, damaged at the given places, opened as bytes from elsewhere."""
    raw = bytearray(
        bootstrap.new_arena(1 << 14, with_schema=False, reserve=False).bytes()
    )
    for at, data in (damage or {}).items():
        raw[at : at + len(data)] = data
    return Arena.from_bytes(
        bytes(raw[:cut]) if cut is not None else bytes(raw), size or 1 << 14
    )


def le(value: int) -> bytes:
    return value.to_bytes(8, "little")


@pytest.mark.parametrize(
    ("what", "damage"),
    [
        ("the magic", {root_word_at("magic"): b"nonsense"}),
        (
            "the type of the root",
            {5: b"\x07"},
        ),  # byte 0, four caps bytes, then the type
        ("the id of the root", {root_word_at("identity_me"): le(3)}),
        ("the span of the root", {root_word_at("alloc_span"): le(64)}),
        ("a word the root has not", {0: b"\x0b"}),  # the gate names other caps bytes
        ("the size of the payload of the root", {7: b"\x00\x02"}),
        ("the frontier beyond the limit", {FRONTIER: le((1 << 14) + 8)}),
        ("a frontier that is not on the grid", {FRONTIER: le(3753)}),
        ("a frontier inside the root", {FRONTIER: le(64)}),
        ("a mint of 0", {MINT: le(0)}),
        ("more holes than the band has", {HOLE_COUNT: le(3)}),
        ("a lowest hole that is none", {HOLE_HEAD: le(424)}),
        ("a register that is not there", {FREE_IDS: le(999)}),
        ("a register that is no register (it has no context)", {FREE_IDS: le(1)}),
        ("the gate of an object", {424: b"\x00"}),
        ("the size of an object (its name length)", {430: b"\xc8"}),
        ("a free bit in an object", {425: b"\xe1", 426: b"\xff"}),
    ],
)
def test_bytes_from_elsewhere_are_checked_once_when_they_are_opened(
    what: str, damage: dict[int, bytes]
) -> None:
    with pytest.raises(ObjectError):
        opened(damage)


def register_damage(damage: dict[str, bytes]) -> Arena:
    """An arena whose register of free ids holds three ranges, damaged in the register, opened as bytes."""
    arena = bootstrap.new_arena(1 << 14, with_schema=False, reserve=False)
    for id in (9, 12, 15):
        arena.release(id)
    register = arena.object(arena.object(0).context[5])  # type: ignore[union-attr]
    assert register is not None
    where: dict[str, Any] = register.describe()
    raw = bytearray(arena.bytes())
    base = where["at"]
    for place, data in damage.items():
        offset = (
            where["offsets"]["context"]
            if place == "n"
            else where["offsets"]["payload"] + int(place)
        )
        raw[base + offset : base + offset + len(data)] = data
    return Arena.from_bytes(bytes(raw), arena.capacity)


@pytest.mark.parametrize(
    ("what", "damage"),
    [
        ("more ranges than the register has room for", {"n": le(99)}),
        ("a range of nothing", {"0": le(9) + le(0)}),
        ("a range that starts at 0", {"0": le(0) + le(1)}),
        ("a range beyond the mint", {"0": le(5000) + le(2)}),
        ("ranges out of order", {"0": le(15) + le(1) + le(12) + le(1)}),
        ("ranges that touch", {"0": le(9) + le(2) + le(11) + le(1)}),
    ],
)
def test_a_register_that_is_not_well_formed_is_no_arena(
    what: str, damage: dict[str, bytes]
) -> None:
    with pytest.raises(ObjectError):
        register_damage(damage)


def test_a_register_that_is_well_formed_opens() -> None:
    assert register_damage({}).free_ids == [(9, 1), (12, 1), (15, 1)]


def test_bytes_that_are_cut_are_no_arena() -> None:
    with pytest.raises(ObjectError):
        opened(cut=64)  # not even the root
    with pytest.raises(ObjectError):
        opened(cut=3000)  # the root promises more band than there is


def test_a_limit_beyond_the_memory_is_said_so() -> None:
    with pytest.raises(ValueError, match="more room than there is"):
        opened({CONTEXT: le(1 << 20)})


def test_an_arena_may_have_more_room_than_its_band_uses() -> None:
    arena = opened(size=1 << 16)
    assert (arena.limit, arena.capacity) == (1 << 16, 1 << 16)
    assert analyst.check(arena) == []


# ---- random bands -------------------------------------------------------------------------------------

# (a weight has a meaning, the section the object stands in, and the objects of the type border are ordered
# by it: the random band has none, `tests/test_rxf_weight.py` has them)
MAKEABLE = [
    name
    for name in model.WORD_NAMES
    if not name.startswith(("identity_", "ring_", "hold_"))
    and name not in ("alloc_weight", "version_current")
]


def random_band(seed: int, count: int) -> Arena:
    """An arena after `count` random makes: every kind of object, under random holders."""
    rng = random.Random(seed)
    arena = bootstrap.new_arena(1 << 20, with_schema=False, reserve=False)
    holders = [0, ids.TYPES, ids.RXF, ids.IMAGE]
    made = [v.id for v in arena.objects()]
    for _ in range(count):
        kwargs: dict[str, Any] = {
            "parent": rng.choice(holders),
            "hold": rng.random() < 0.3,
        }
        if rng.random() < 0.7:
            kwargs["type"] = rng.choice(
                [m for m in made if m != ids.FIELD]
            )  # (a field has a context of its own shape)
        if rng.random() < 0.7:
            kwargs["name"] = bytes(
                rng.choice(NAME_BYTES) for _ in range(rng.choice([0, 1, 5, 9, 60, 255]))
            )
        if rng.random() < 0.4:
            kwargs["payload"] = bytes(
                rng.randrange(256) for _ in range(rng.choice([0, 1, 8, 9, 300, 5000]))
            )
        if rng.random() < 0.3:
            kwargs["context"] = [
                rng.getrandbits(64) for _ in range(rng.choice([0, 1, 4, 40]))
            ]
        if rng.random() < 0.5:
            # a span is the size of its object: 0 asks the arena to say it
            kwargs["words"] = {
                n: 0 if n == "alloc_span" else rng.getrandbits(64)
                for n in MAKEABLE
                if rng.random() < 0.3
            }
        id = arena.make(**kwargs)
        made.append(id)
        if kwargs["hold"]:
            holders.append(id)
    return arena


@pytest.mark.parametrize("seed", seeds(6))
def test_random_bands_keep_every_law(seed: int) -> None:
    arena = random_band(seed, 150)
    assert analyst.check(arena) == []
    # the walk covers the band and every object reads back as made
    assert sum(v.size for v in arena.objects()) == arena.frontier
    reopened = Arena.from_bytes(arena.bytes(), arena.capacity)
    assert [v.describe() for v in reopened.objects()] == [
        v.describe() for v in arena.objects()
    ]


@pytest.mark.parametrize("seed", seeds(4))
def test_every_object_of_a_random_band_is_what_the_model_says(seed: int) -> None:
    arena = random_band(100 + seed, 80)
    raw = arena.bytes()
    for view in arena.objects():
        d = view.describe()
        shape: dict[str, Any] = {"words": d["words"]}
        for key in ("type", "name", "payload", "context"):
            if d[key] is not None:
                shape[key] = d[key]
        assert raw[view.at : view.at + view.size] == model.encode(shape), view.at


# ---- the analyst names what is broken -------------------------------------------------------------------


def broken(mutate: Any) -> list[str]:
    arena = bootstrap.new_arena(1 << 14, with_schema=False, reserve=False)
    mutate(arena)
    return sorted({finding.law for finding in analyst.check(arena)})


def test_the_analyst_names_a_count_that_is_not_true() -> None:
    assert broken(lambda a: poke_word(a, ids.TYPES, "hold_count", 99)) == ["rings"]


def test_the_analyst_names_a_ring_that_does_not_close() -> None:
    assert "rings" in broken(lambda a: poke_word(a, 11, "ring_next", 10))


def test_the_analyst_names_a_circle_that_does_not_close() -> None:
    assert "identity" in broken(lambda a: poke_word(a, 5, "identity_next", 5))
    assert "identity" in broken(lambda a: poke_word(a, 0, "identity_prev", 3))


def test_the_analyst_names_a_span_that_is_not_the_size() -> None:
    assert broken(lambda a: poke_word(a, 0, "alloc_span", 64)) == ["span"]


def test_the_analyst_names_an_orphan() -> None:
    def detach(a: Arena) -> None:
        poke_word(a, 8, "hold_head", 0)  # uint no longer holds its children
        poke_word(a, 8, "hold_count", 0)

    laws = broken(detach)
    assert "orphans" in laws


def test_the_analyst_names_a_type_that_is_no_object() -> None:
    def retype(a: Arena) -> None:
        view = a.object(ids.U8)
        assert view is not None
        view.set_type(200)

    assert broken(retype) == ["types"]


# every byte but the dot: a name has none
NAME_BYTES = [byte for byte in range(256) if byte != ord(".")]


def test_a_name_with_a_dot_is_refused_and_the_analyst_names_one_that_is_there() -> None:
    arena = bootstrap.new_arena(1 << 14, with_schema=False, reserve=False)
    before = arena.bytes()
    for name in ("a.b", ".", "x."):
        with pytest.raises(ObjectError, match="invalid"):
            arena.make(parent=ids.TYPES, type=ids.TYPE, name=name)
    assert arena.bytes() == before  # refused, nothing written

    def dotted(a: Arena) -> None:
        a.poke(424 + 80 + 2, b".")  # `py.ergetic`: the name of pymergetic

    assert broken(dotted) == ["names"]


def test_the_analyst_names_padding_that_is_not_clean() -> None:
    def dirty(a: Arena) -> None:
        a.poke(424 + 90, b"\xff")  # a padding byte of pymergetic

    assert broken(dirty) == ["padding"]


def test_the_analyst_names_a_frontier_that_breaks_the_walk() -> None:
    def shorten(a: Arena) -> None:
        a.poke(FRONTIER, (END - 8).to_bytes(8, "little"))

    assert "walk" in broken(shorten)


def test_the_analyst_names_a_mint_that_is_behind() -> None:
    def rewind(a: Arena) -> None:
        a.poke(MINT, (5).to_bytes(8, "little"))

    assert "world" in broken(rewind)
