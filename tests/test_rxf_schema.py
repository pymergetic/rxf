"""The schema of a type: its fields as objects, the context words by name, and what a release may not leave behind.

A type says what the context words of its instances mean. The tests hold the type library to itself (the base
types are described by fields too), to the model of the format for the bytes of every object of the fill, and to
the one law that the schema is there for: a context word that is an id is not left pointing at nothing.
"""

from __future__ import annotations

import random
from typing import Any

import build_ext
import pytest

build_ext.build()

from pymergetic.rxf import Arena, Object, ObjectError, analyst, bootstrap, ids, schema
from tests import rxf_model as model
from tests.rxf_seeds import seeds


def fresh() -> Arena:
    return bootstrap.new_arena(1 << 15, reserve=False)


def obj(arena: Arena, id: int) -> Object:
    view = arena.object(id)
    assert view is not None, id
    return view


def refused(reason: str) -> pytest.RaisesExc[ObjectError]:
    return pytest.raises(ObjectError, match=reason)


# the fields of the base types as the design says them: name, kind, position, run
NUMBER, ID, NO_RUN = schema.FIELD_NUMBER, schema.FIELD_ID, None
BASE_FIELDS: dict[int, list[tuple[str, int, int, int | None]]] = {
    ids.TYPE: [("count", NUMBER, 0, NO_RUN), ("bases", ID, 1, 0)],
    ids.BORDER: [("equipment", NUMBER, 0, NO_RUN), ("build", NUMBER, 1, NO_RUN)],
    ids.ROOT_TYPE: [
        ("limit", NUMBER, 0, NO_RUN),
        ("frontier", NUMBER, 1, NO_RUN),
        ("mint", NUMBER, 2, NO_RUN),
        ("hole_head", NUMBER, 3, NO_RUN),
        ("hole_count", NUMBER, 4, NO_RUN),
        ("free_ids", ID, 5, NO_RUN),
        ("epoch", NUMBER, 6, NO_RUN),
        ("tight", NUMBER, 7, NO_RUN),
        ("index", NUMBER, 8, NO_RUN),  # a position
    ],
    ids.FIELD: [
        ("kind", NUMBER, 0, NO_RUN),
        ("position", NUMBER, 1, NO_RUN),
        ("run", NUMBER, 2, NO_RUN),
    ],
}


# ---- the type library describes its own types ------------------------------------------------------------


def test_the_base_types_that_have_context_words_have_fields() -> None:
    arena = fresh()
    for type_id, expected in BASE_FIELDS.items():
        got = [
            (f.name, f.kind, f.position, f.run) for f in schema.fields(arena, type_id)
        ]
        assert got == expected, type_id


def test_a_type_that_holds_nothing_has_no_fields() -> None:
    arena = fresh()
    assert schema.fields(arena, ids.MODULE) == []  # a module has no context
    assert schema.fields(arena, ids.U8) == []  # a type that holds nothing
    assert schema.fields(arena, 99999) == []


def test_the_types_that_have_fields_hold_them() -> None:
    arena = fresh()
    for type_id, expected in BASE_FIELDS.items():
        assert obj(arena, type_id).word("hold_count") == len(expected), type_id
        assert [obj(arena, child).type for child in arena.children(type_id)] == [
            ids.FIELD
        ] * len(expected)


def test_a_field_is_an_object_with_a_name_and_three_words() -> None:
    arena = fresh()
    bases = arena.find(ids.TYPE, "bases")
    assert bases is not None
    view = obj(arena, bases)
    assert (view.type, view.name, view.context) == (ids.FIELD, b"bases", [ID, 1, 0])
    assert view.word("ring_parent") == ids.TYPE


def test_the_objects_of_the_fill_are_what_the_model_says() -> None:
    """The bytes of every object of the fill, base types, image and fields, are the ones the second reading writes."""
    arena = fresh()
    raw = arena.bytes()
    for view in arena.objects():
        d: dict[str, Any] = view.describe()
        shape: dict[str, Any] = {"words": d["words"]}
        for key in ("type", "name", "payload", "context"):
            if d[key] is not None:
                shape[key] = d[key]
        assert raw[view.at : view.at + view.size] == model.encode(shape), (
            view.id,
            view.at,
        )


def test_the_holders_among_the_base_types_are_bigger_by_their_hold_words() -> None:
    arena = fresh()
    wanted = (ids.TYPE, ids.ROOT_TYPE, ids.BORDER, ids.FIELD, ids.MODULE, ids.U8)
    # 24 bytes more than the same type without hold words (88 for a short name and a context of two words, the
    # weight of the type library included): the hold head and count, and the version of the ring
    expected = {
        ids.TYPE: 104,
        ids.ROOT_TYPE: 112,
        ids.BORDER: 112,
        ids.FIELD: 112,
        ids.MODULE: 88,
        ids.U8: 88,
    }
    assert {id: obj(arena, id).size for id in wanted} == expected


# ---- the context words by name -----------------------------------------------------------------------------


def test_the_context_of_an_object_is_told_by_the_names_of_its_type() -> None:
    arena = fresh()
    assert schema.context_of(arena, obj(arena, ids.MODULE)) == {
        "count": 1,
        "bases": [ids.TYPE],
    }
    assert schema.context_of(arena, obj(arena, ids.STRING)) == {
        "count": 1,
        "bases": [ids.BYTES],
    }
    assert schema.context_of(arena, obj(arena, ids.ORIGINAL)) == {
        "equipment": 0,
        "build": 0,
    }
    assert schema.context_of(arena, obj(arena, ids.IMAGE)) == {}  # a module: no context
    # the origin of the types has no type: nothing says what its context means
    assert schema.context_of(arena, obj(arena, ids.TYPE)) == {}


def test_the_world_is_told_by_name() -> None:
    arena = fresh()
    arena.release(ids.U8)  # makes the register
    world = schema.context_of(arena, obj(arena, 0))
    assert world == {
        "limit": arena.limit,
        "frontier": arena.frontier,
        "mint": arena.mint,
        "hole_head": arena.hole_head,
        "hole_count": arena.hole_count,
        "free_ids": world["free_ids"],
        "epoch": arena.epoch,
        "tight": arena.tight,
        "index": 0,
    }
    assert world["free_ids"] != 0  # the register's id


def test_a_field_of_your_own() -> None:
    arena = fresh()
    pair = arena.make(
        parent=ids.TYPES, type=ids.TYPE, name="pair", hold=True, context=[0]
    )
    schema.define(arena, pair, "left", ID, 0)
    schema.define(arena, pair, "right", ID, 1)
    schema.define(
        arena, pair, "label", NUMBER, 2, before=arena.children(pair)[1]
    )  # in front of 'right'
    assert [f.name for f in schema.fields(arena, pair)] == ["left", "label", "right"]
    one = arena.make(
        parent=ids.IMAGE, type=pair, name="one", context=[ids.U8, ids.U16, 7]
    )  # left, right, label
    assert schema.context_of(arena, obj(arena, one)) == {
        "left": ids.U8,
        "label": 7,
        "right": ids.U16,
    }
    assert analyst.check(arena) == []


def test_a_field_hangs_under_a_type_that_holds() -> None:
    arena = fresh()
    flat = arena.make(
        parent=ids.TYPES, type=ids.TYPE, name="flat", context=[0]
    )  # a type that holds nothing
    with refused("invalid"):
        schema.define(arena, flat, "x", NUMBER, 0)


# ---- what a release may not leave behind ------------------------------------------------------------------


def test_an_object_that_a_context_word_names_as_an_id_is_not_released() -> None:
    arena = fresh()
    base = arena.make(parent=ids.TYPES, type=ids.TYPE, name="base", context=[0])
    derived = arena.make(
        parent=ids.TYPES, type=ids.TYPE, name="derived", context=[1, base]
    )
    before = arena.bytes()
    with refused("invalid"):
        arena.release(base)  # the bases of `derived` name it
    assert arena.bytes() == before
    arena.release(derived)
    arena.release(base)  # nothing names it any more
    assert arena.locate(base) is None
    assert analyst.check(arena) == []


def test_every_id_of_a_run_is_looked_at() -> None:
    arena = fresh()
    first, second, third = (
        arena.make(parent=ids.TYPES, type=ids.TYPE, name=name, context=[0])
        for name in ("a", "b", "c")
    )
    mixed = arena.make(
        parent=ids.TYPES, type=ids.TYPE, name="mixed", context=[3, first, second, third]
    )
    for named in (
        first,
        second,
        third,
    ):  # the first, the middle and the last of the run
        with refused("invalid"):
            arena.release(named)
    arena.release(mixed)
    for named in (first, second, third):
        arena.release(named)
    assert analyst.check(arena) == []


def test_a_number_that_looks_like_the_id_is_no_reason_to_keep_it() -> None:
    """The schema tells numbers from ids: a border that has the number 9 in its equipment does not hold u8."""
    arena = fresh()
    border = arena.make(
        parent=ids.IMAGE, type=ids.BORDER, name="mine", context=[ids.U8, ids.U16]
    )
    arena.release(
        ids.U8
    )  # nothing names it as an id: the borders have numbers in these words
    arena.release(ids.U16)
    assert arena.locate(ids.U8) is None
    assert obj(arena, border).context == [ids.U8, ids.U16]
    assert analyst.check(arena) == []


def test_a_run_is_as_long_as_its_count_says_and_no_longer() -> None:
    arena = fresh()
    base = arena.make(parent=ids.TYPES, type=ids.TYPE, name="base", context=[0])
    # a word behind the run holds the id, but the count says there is one base only: it is not a base
    other = arena.make(
        parent=ids.TYPES, type=ids.TYPE, name="other", context=[1, ids.TYPE, base]
    )
    arena.release(base)  # not named by the run: released
    assert arena.locate(base) is None
    assert obj(arena, other).context == [1, ids.TYPE, base]


def test_a_type_with_fields_is_released_when_its_fields_are_gone() -> None:
    arena = fresh()
    pair = arena.make(
        parent=ids.TYPES, type=ids.TYPE, name="pair", hold=True, context=[0]
    )
    left = schema.define(arena, pair, "left", ID, 0)
    with refused("invalid"):
        arena.release(pair)  # it still holds a field
    arena.release(left)
    arena.release(pair)
    assert schema.fields(arena, pair) == []
    assert analyst.check(arena) == []


def test_without_the_fields_the_arena_does_not_know_which_words_are_ids() -> None:
    """The schema is a step of its own: an arena without it lets go of an object that a context names."""
    arena = bootstrap.new_arena(1 << 15, with_schema=False, reserve=False)
    base = arena.make(parent=ids.TYPES, type=ids.TYPE, name="base", context=[0])
    arena.make(parent=ids.TYPES, type=ids.TYPE, name="derived", context=[1, base])
    arena.release(base)  # nothing says that this word of `derived` is an id
    assert arena.locate(base) is None


def test_the_schema_is_part_of_every_arena_unless_it_is_left_out() -> None:
    """The default arena is the 42 bootstrap objects, the 7 rooms before the borders (the second one holds the 16 fields)."""
    arena = bootstrap.new_arena(1 << 15)
    objects = [v for v in arena.objects() if v.id is not None]
    assert (len(objects), arena.frontier, arena.mint) == (58, 7680, 58)
    assert [f.name for f in schema.fields(arena, ids.FIELD)] == [
        "kind",
        "position",
        "run",
    ]
    bare = bootstrap.new_arena(1 << 15, with_schema=False, reserve=False)
    assert (len(list(bare.objects())), bare.frontier, bare.mint) == (42, 4376, 42)
    assert schema.fields(bare, ids.FIELD) == []


def test_the_register_and_the_world_stay_whole_with_the_schema() -> None:
    """The register of the free ids is named by the world as an id: replacing it must not trip over that."""
    arena = fresh()
    holder = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="many", hold=True)
    leaves = [arena.make(parent=holder, type=ids.TYPE, name=f"l{i}") for i in range(40)]
    registers = set()
    for leaf in leaves[::2]:
        arena.release(leaf)
        registers.add(schema.context_of(arena, obj(arena, 0))["free_ids"])
    assert len(registers) > 1  # replaced, more than once
    assert analyst.check(arena) == []
    again = Arena.from_bytes(arena.bytes(), arena.capacity)
    assert analyst.check(again) == []


@pytest.mark.parametrize("seed", seeds(12))
def test_random_types_are_released_exactly_when_no_type_has_them_as_a_base(
    seed: int,
) -> None:
    """A random set of types with random bases, released in random order, against a model that is a dict."""
    rng = random.Random(seed)
    arena = fresh()
    bases_of: dict[int, list[int]] = {}  # the types made here, and the bases of each
    for step in range(120):
        if rng.random() < 0.6 or not bases_of:
            population = [*bases_of, ids.TYPE, ids.BYTES]
            chosen = rng.sample(
                population, k=rng.randrange(0, min(3, len(population)) + 1)
            )
            made = arena.make(
                parent=ids.TYPES,
                type=ids.TYPE,
                name=f"t{step}",
                context=[len(chosen), *chosen],
            )
            bases_of[made] = chosen
        else:
            victim = rng.choice(list(bases_of))
            if any(victim in bases for bases in bases_of.values()):
                with refused("invalid"):
                    arena.release(victim)
            else:
                arena.release(victim)
                del bases_of[victim]
        if step % 20 == 0:
            assert analyst.check(arena) == [], (seed, step)
    assert analyst.check(arena) == []
    for made, bases in bases_of.items():
        assert schema.context_of(arena, obj(arena, made)) == {
            "count": len(bases),
            "bases": bases,
        }
    # and the types are released, all of them, once nothing names them: the ones that nobody has as a base first
    while bases_of:
        victim = next(t for t in bases_of if not any(t in b for b in bases_of.values()))
        arena.release(victim)
        del bases_of[victim]
    assert analyst.check(arena) == []


# ---- the analyst names what is broken ------------------------------------------------------------------------


def test_the_analyst_names_a_context_id_that_is_no_object() -> None:
    arena = fresh()
    base = arena.make(parent=ids.TYPES, type=ids.TYPE, name="base", context=[0])
    derived = arena.make(
        parent=ids.TYPES, type=ids.TYPE, name="derived", context=[1, base]
    )
    where: dict[str, Any] = obj(arena, derived).describe()
    arena.poke(
        where["at"] + where["offsets"]["context"] + 8, (9999).to_bytes(8, "little")
    )
    assert {f.law for f in analyst.check(arena)} == {"references"}


def test_the_analyst_names_a_field_that_has_no_kind_that_exists() -> None:
    arena = fresh()
    bases = arena.find(ids.TYPE, "bases")
    assert bases is not None
    where: dict[str, Any] = obj(arena, bases).describe()
    arena.poke(
        where["at"] + where["offsets"]["context"], (7).to_bytes(8, "little")
    )  # no such kind
    assert {f.law for f in analyst.check(arena)} == {"fields"}
