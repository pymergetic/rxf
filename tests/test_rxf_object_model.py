"""The byte band's object model, held to itself.

What goes in through a setter has to come out of a getter, and what the
laws of the band promise has to hold on every band that is made, so the
tests build objects and bands (some from a seeded random generator) and
read them back through the same doors the language will use. The few
goldens pin the format, because a stored image would have to be read again.
"""

from __future__ import annotations

import random
import shutil
import subprocess
from pathlib import Path
from typing import Any

import pytest

pytest.importorskip("pymergetic.rxf.rxf", reason="the extension is built from packages/rxf/bind")

from pymergetic.rxf import (  # noqa: E402
    Arena,
    ObjectError,
    analyst,
    caps,
    decode,
    encode,
    fill,
    hold,
    identity,
    ids,
    ring,
)

# what a type of the start gives as the length of its payload
FIXED = {
    ids.NONE: 0,
    ids.U8: 1, ids.I8: 1, ids.BOOL: 1,
    ids.U16: 2, ids.I16: 2,
    ids.U32: 4, ids.I32: 4, ids.F32: 4,
    ids.U64: 8, ids.I64: 8, ids.F64: 8, ids.REF: 8,
}

WORD_NAMES = [name for name, _byte, _bit in caps.words()]
MANAGED = {
    "identity_me", "identity_prev", "identity_next",
    "ring_parent", "ring_prev", "ring_next", "hold_head", "hold_count",
}

TYPE_VALUES = [0, 1, 255, 256, 65535, 65536, 2**32 - 1, 2**32, 2**64 - 1]


def random_spec(rng: random.Random) -> dict[str, Any]:
    """Anything the format can say about one object."""
    spec: dict[str, Any] = {}
    if rng.random() < 0.7:
        spec["type"] = rng.choice(TYPE_VALUES + list(range(0, 40)))
    if rng.random() < 0.5:
        spec["name"] = bytes(rng.randrange(256) for _ in range(rng.choice([0, 1, 3, 8, 9, 40, 255])))
    if rng.random() < 0.6:
        by_type = "type" in spec and spec["type"] in FIXED and rng.random() < 0.5
        if by_type:
            spec["payload"] = bytes(rng.randrange(256) for _ in range(FIXED[spec["type"]]))
            spec["payload_by_type"] = True
        else:
            size = rng.choice([0, 1, 7, 8, 9, 255, 256, 300, 70000])
            spec["payload"] = bytes(rng.randrange(256) for _ in range(size))
    if rng.random() < 0.4:
        spec["context"] = [rng.getrandbits(64) for _ in range(rng.choice([0, 1, 2, 5, 40, 255]))]
    if rng.random() < 0.8:
        chosen = [name for name in WORD_NAMES if rng.random() < rng.choice([0.1, 0.4, 0.9])]
        if chosen:
            spec["words"] = {name: rng.getrandbits(64) for name in chosen}
    return spec


# ---- one object: the spec goes in through encode, the head comes out of decode -------------

@pytest.mark.parametrize("seed", range(6))
def test_what_encode_puts_in_decode_gives_back(seed: int) -> None:
    rng = random.Random(seed)
    for _ in range(400):
        spec = random_spec(rng)
        raw = encode(**spec)
        got = decode(raw)
        assert got["size"] == len(raw)
        assert len(raw) % 8 == 0
        assert got["padding_clean"]
        assert got["type"] == spec.get("type")
        assert got["name"] == spec.get("name")
        assert got["payload"] == spec.get("payload")
        assert got["payload_by_type"] == spec.get("payload_by_type", False)
        assert got["context"] == spec.get("context")
        assert got["words"] == spec.get("words", {})
        assert got["caps"] == raw[: len(got["caps"])]
        assert got["caps"][0] & 0x01  # the anchor
        # the gate names exactly the caps bytes that follow, in order
        assert bin(got["caps"][0]).count("1") == len(got["caps"])
        assert all(byte != 0 for byte in got["caps"][1:])


@pytest.mark.parametrize("seed", range(3))
def test_a_cut_object_is_never_read(seed: int) -> None:
    rng = random.Random(100 + seed)
    for _ in range(60):
        raw = encode(**random_spec(rng))
        for cut in range(len(raw)):
            with pytest.raises(ObjectError):
                decode(raw[:cut])
        assert decode(raw + b"\xff" * 5) == decode(raw)  # what follows is not the object's


@pytest.mark.parametrize(
    ("type_value", "width"),
    [(0, 1), (255, 1), (256, 2), (65535, 2), (65536, 4), (2**32 - 1, 4), (2**32, 8), (2**64 - 1, 8)],
)
def test_the_type_takes_the_smallest_width(type_value: int, width: int) -> None:
    got = decode(encode(type=type_value))
    assert got["type_width"] == width
    assert got["type"] == type_value


def test_no_type_is_width_zero() -> None:
    got = decode(encode(name="x"))
    assert got["type_width"] == 0
    assert got["type"] is None


def test_the_payload_length_takes_the_smallest_width() -> None:
    sizes = (0, 255, 256, 65535, 65536)
    for size in sizes:
        assert decode(encode(payload=b"x" * size))["payload"] == b"x" * size
    # the gate names byte 1 and byte 5, so byte 5 is the third byte of the object:
    # its bit is the width of the length
    assert encode(payload=b"")[0] == 0x23
    assert [encode(payload=b"x" * size)[2] for size in sizes] == [1, 1, 2, 2, 4]


def test_a_length_the_type_gives_is_not_stored() -> None:
    with_length = encode(payload=b"\x2a")
    by_type = encode(type=ids.U8, payload=b"\x2a", payload_by_type=True)
    assert decode(by_type)["payload"] == b"\x2a"
    assert decode(by_type)["payload_by_type"]
    assert len(by_type) <= len(with_length) + 8
    assert by_type[:4] == bytes([0x03, 0x11, ids.U8, 0x2A])  # gate, type and payload bits, type, value
    assert by_type[4:] == bytes(4)  # padded to a multiple of 8


def test_the_type_must_give_the_length_it_is_asked_for() -> None:
    with pytest.raises(ObjectError, match="invalid"):
        encode(type=ids.U32, payload=b"abc", payload_by_type=True)
    with pytest.raises(ObjectError, match="length_unknown"):
        encode(type=ids.LIST, payload=b"abc", payload_by_type=True)
    with pytest.raises(ObjectError, match="length_unknown"):
        encode(payload=b"abc", payload_by_type=True)
    with pytest.raises(ValueError):
        encode(payload_by_type=True)


def test_the_limits_of_a_name_and_a_context() -> None:
    assert decode(encode(name=b"n" * 255))["name"] == b"n" * 255
    assert decode(encode(name=b""))["name"] == b""  # an empty name is not no name
    assert decode(encode())["name"] is None
    with pytest.raises(ObjectError, match="invalid"):
        encode(name=b"n" * 256)
    assert len(decode(encode(context=[7] * 255))["context"]) == 255
    with pytest.raises(ObjectError, match="invalid"):
        encode(context=[7] * 256)


def test_a_small_object_is_one_word() -> None:
    # gate with the anchor and byte 1, byte 1 with a 1-byte type and a payload, the type, the value
    assert encode(type=ids.U8, payload=b"\x07", payload_by_type=True) == bytes(
        [0x03, 0x11, ids.U8, 0x07, 0, 0, 0, 0]
    )
    # an object that only has a name: the gate and byte 2, the name bit, the length, the bytes
    assert encode(name="rxf") == bytes([0x05, 0x08, 3, ord("r"), ord("x"), ord("f"), 0, 0])


def test_the_words_follow_the_prefix_in_the_order_of_the_roles() -> None:
    raw = encode(type=5, words={"ring_next": 3, "ring_parent": 1, "identity_me": 9})
    got = decode(raw)
    assert got["words"] == {"ring_parent": 1, "ring_next": 3, "identity_me": 9}
    # prefix: gate, byte 1, byte 2, the type: 4 bytes, padded to 8; then the words in the order
    assert len(raw) == 8 + 3 * 8
    assert [int.from_bytes(raw[at : at + 8], "little") for at in (8, 16, 24)] == [1, 3, 9]


def test_a_word_that_does_not_exist_is_refused() -> None:
    with pytest.raises(ValueError):
        encode(words={"no_such_word": 1})


@pytest.mark.parametrize(
    ("raw", "status"),
    [
        (b"", "truncated"),
        (bytes(8), "anchor"),
        (bytes([0x02, 0, 0, 0, 0, 0, 0, 0]), "anchor"),
        (bytes([0x05, 0x40, 0, 0, 0, 0, 0, 0]), "reserved"),  # byte 2 bit 6 names nothing
        (bytes([0x03, 0x03, 1, 0, 0, 0, 0, 0]), "type"),  # two type widths
        (bytes([0x21, 0x01, 0, 0, 0, 0, 0, 0]), "payload_width"),  # a width and no payload
        (bytes([0x03, 0x11, ids.LIST, 0, 0, 0, 0, 0]), "length_unknown"),
        (bytes([0x41, 0x01, 0, 0, 0, 0, 0, 0]), "reserved"),  # caps byte 6 has no bits
    ],
)
def test_the_reader_refuses_what_is_not_an_object(raw: bytes, status: str) -> None:
    with pytest.raises(ObjectError, match=status):
        decode(raw)


def test_the_caps_map_is_in_order_and_whole() -> None:
    words = caps.words()
    assert len(words) == 21
    assert len({name for name, _, _ in words}) == len(words)
    seen: set[tuple[int, int]] = set()
    previous = (0, 0)
    for name, byte, bit in words:
        assert 1 <= byte <= 5, name
        assert bit and bit & (bit - 1) == 0, name  # one bit
        assert bit & caps.known_bits(byte), name
        assert (byte, bit) not in seen, name
        assert (byte, bit) > previous, name  # the order of the words
        seen.add((byte, bit))
        previous = (byte, bit)
    assert caps.known_bits(5) == 0x0F
    assert caps.known_bits(6) == caps.known_bits(7) == 0


# ---- an arena: the model against itself --------------------------------------------------------


def band(arena: Arena) -> list[dict[str, Any]]:
    """Every object of the band, read by position."""
    return [arena.read_at(at) for at, _size in arena.walk()]


def obj_of(arena: Arena, id: int) -> dict[str, Any]:
    """An object that has to be there."""
    found = arena.object(id)
    assert found is not None, f"no object with id {id}"
    return found


def assert_band_is_sound(arena: Arena) -> None:
    """The laws of the band, on whatever has been made: the analyst and the doors agree."""
    assert analyst.check(arena) == []
    objects = band(arena)
    frontier = arena.frontier()
    assert frontier <= arena.limit() <= arena.capacity()

    # the walk covers the band exactly: no gap, no overlap, nothing past the frontier
    expected = 0
    for obj in objects:
        assert obj["at"] == expected
        assert obj["at"] % 8 == 0 and obj["size"] % 8 == 0
        assert obj["padding_clean"]
        expected += obj["size"]
    assert expected == frontier

    # every object has an identity, ids are found where they live, and are made once
    ids_seen: dict[int, dict[str, Any]] = {}
    for obj in objects:
        me = obj["words"]["identity_me"]
        assert me not in ids_seen
        ids_seen[me] = obj
        assert arena.place(me) == obj["at"]
        assert identity.place(arena, me) == obj["at"]
        assert obj_of(arena, me)["size"] == obj["size"]
    assert ids_seen[0]["at"] == 0

    # the circle visits every object but the root once, in the order they were made
    circle = arena.circle()
    assert circle == [obj["words"]["identity_me"] for obj in objects[1:]]
    assert arena.mint() > max(ids_seen)
    ring_of = [0, *circle]
    for position, me in enumerate(ring_of):
        after = ring_of[(position + 1) % len(ring_of)]
        before = ring_of[position - 1]
        assert ids_seen[me]["words"]["identity_next"] == after
        assert identity.next(arena, me) == after
        assert ids_seen[me]["words"]["identity_prev"] == before

    # the rings: the children a holder counts are the children that stand in its ring
    members = 0
    for obj in objects:
        words = obj["words"]
        if "hold_head" in words:
            children = arena.children(words["identity_me"])
            assert len(children) == words["hold_count"] == hold.count(arena, words["identity_me"])
            assert hold.first(arena, words["identity_me"]) == (children[0] if children else 0)
            assert len(set(children)) == len(children)
            for index, child in enumerate(children):
                cw = ids_seen[child]["words"]
                assert cw["ring_parent"] == words["identity_me"]
                assert cw["ring_next"] == children[(index + 1) % len(children)]
                assert cw["ring_prev"] == children[index - 1]
                assert ring.next(arena, child) == cw["ring_next"]
            members += len(children)
    assert members == len(objects) - 1  # every object but the root is somebody's child

    # nothing is an orphan: every object reaches the root through its parents
    for obj in objects[1:]:
        walker = obj
        for _ in range(len(objects)):
            if walker["words"]["identity_me"] == 0:
                break
            walker = ids_seen[walker["words"]["ring_parent"]]
        assert walker["words"]["identity_me"] == 0


def test_an_empty_arena_has_nothing_in_it() -> None:
    arena = Arena(4096)
    assert arena.capacity() == 4096
    assert arena.bytes() == bytes(4096)
    with pytest.raises(ObjectError, match="anchor"):
        arena.frontier()
    with pytest.raises(ObjectError, match="anchor"):
        arena.make(type=ids.MODULE, name="x", parent=0, hold=True)
    with pytest.raises(ObjectError, match="invalid"):  # nothing but the root has no parent
        arena.make(type=ids.MODULE, name="x", hold=True)


def test_the_root_is_the_first_thing_and_carries_the_world() -> None:
    arena = Arena(4096)
    assert arena.make_root(type=ids.ROOT_TYPE) == 0
    root = obj_of(arena, 0)
    assert root["at"] == 0
    assert root["type"] == ids.ROOT_TYPE
    assert root["name"] is None
    assert root["words"]["alloc_span"] == root["size"] == arena.frontier()
    assert len(root["context"]) == 5
    assert arena.limit() == 4096
    assert arena.mint() == 1
    assert_band_is_sound(arena)


def test_an_arena_too_small_for_the_root_is_refused() -> None:
    with pytest.raises(ObjectError, match="no_space"):
        Arena(64).make_root(type=ids.ROOT_TYPE)


def test_the_fill_makes_a_sound_band() -> None:
    arena = Arena(1 << 16)
    fill(arena)
    assert_band_is_sound(arena)
    assert arena.mint() == ids.TEMP + 1
    # the start keeps the small ids for the types: what is not needed for them comes late
    late = [obj["words"]["identity_me"] for obj in band(arena) if obj["words"]["identity_me"] >= ids.FIRST_LATE]
    assert late == [ids.IMAGE, ids.ORIGINAL, ids.CHANGED, ids.STATE, ids.TEMP]
    for obj in band(arena):
        me = obj["words"]["identity_me"]
        if obj["type"] == ids.TYPE:
            assert me <= ids.LAST_EARLY  # every type of the start has a small id


def test_the_fill_builds_the_tree_it_names() -> None:
    arena = Arena(1 << 16)
    fill(arena)
    assert arena.find(ids.ROOT, "pymergetic") == ids.PYMERGETIC
    assert arena.find(ids.PYMERGETIC, "rxf") == ids.RXF
    assert arena.find(ids.RXF, "types") == ids.TYPES
    assert arena.find(ids.TYPES, "uint") == ids.UINT
    assert arena.find(ids.UINT, "u8") == ids.U8
    assert ring.find(arena, ids.UINT, "u64") == ids.U64
    assert arena.find(ids.TYPES, "u8") is None  # u8 is one level down
    assert arena.find(ids.IMAGE, "temp") == ids.TEMP
    assert hold.count(arena, ids.TYPES) == len(arena.children(ids.TYPES))
    assert arena.children(ids.IMAGE) == [ids.ORIGINAL, ids.CHANGED, ids.STATE, ids.TEMP]
    # the modules of the start have the same caps, a module and a list would too: only the type differs
    assert obj_of(arena, ids.UINT)["caps"] == obj_of(arena, ids.TYPES)["caps"]
    assert obj_of(arena, ids.UINT)["type"] == ids.MODULE


def test_the_types_of_the_start_inherit_down_to_the_origin() -> None:
    arena = Arena(1 << 16)
    fill(arena)

    def bases(type_id: int) -> list[int]:
        context = obj_of(arena, type_id)["context"]
        return context[1 : 1 + context[0]]

    def chain(type_id: int) -> list[int]:
        out = [type_id]
        while bases(out[-1]):
            out.append(bases(out[-1])[0])
        return out

    assert obj_of(arena, ids.TYPE)["type"] is None
    assert chain(ids.ROOT_TYPE) == [ids.ROOT_TYPE, ids.MODULE, ids.TYPE]
    assert chain(ids.STRING) == [ids.STRING, ids.BYTES, ids.TYPE]
    assert chain(ids.METHOD) == [ids.METHOD, ids.FUNCTION, ids.TYPE]
    for type_id in (ids.U8, ids.I64, ids.F32, ids.BORDER, ids.INTRINSIC):
        assert chain(type_id) == [type_id, ids.TYPE]


def test_a_border_carries_its_weight_and_reserve() -> None:
    arena = Arena(1 << 16)
    fill(arena)
    weights = [arena.word(border, "alloc_weight") for border in (ids.ORIGINAL, ids.CHANGED, ids.STATE, ids.TEMP)]
    assert weights == sorted(weights, reverse=True)  # the order of the sections is the order of the weights
    arena.set_word(ids.ORIGINAL, "alloc_reserve", 7)
    assert arena.word(ids.ORIGINAL, "alloc_reserve") == 7
    assert obj_of(arena, ids.ORIGINAL)["words"]["alloc_reserve"] == 7
    with pytest.raises(ObjectError, match="missing"):
        arena.word(ids.ORIGINAL, "version_current")
    with pytest.raises(ObjectError, match="missing"):
        arena.set_word(ids.ORIGINAL, "acl_allow", 1)
    assert_band_is_sound(arena)


def test_what_the_arena_gives_is_not_the_spec_to_give() -> None:
    arena = Arena(4096)
    arena.make_root(type=ids.ROOT_TYPE)
    with pytest.raises(ValueError, match="the arena gives"):
        arena.make(type=ids.MODULE, words={"identity_me": 5})
    holder = arena.make(type=ids.MODULE, name="holder", parent=0, hold=True)
    with pytest.raises(ObjectError, match="invalid"):  # a parent that holds nothing
        arena.make(type=ids.MODULE, name="child", parent=arena.make(type=ids.MODULE, name="leaf", parent=holder))
    with pytest.raises(ObjectError, match="missing"):  # a parent that is not there
        arena.make(type=ids.MODULE, name="lost", parent=999)
    assert_band_is_sound(arena)


def test_a_full_arena_refuses_and_stays_sound() -> None:
    arena = Arena(1024)
    arena.make_root(type=ids.ROOT_TYPE)
    made = 0
    with pytest.raises(ObjectError, match="no_space"):
        for number in range(100):
            arena.make(type=ids.MODULE, name=f"m{number}", parent=0, hold=True)
            made += 1
    assert made > 3
    assert arena.mint() == made + 1  # the refused object took no id
    assert_band_is_sound(arena)
    assert len(arena.children(0)) == made


def test_the_mint_only_goes_forward() -> None:
    arena = Arena(4096)
    arena.make_root(type=ids.ROOT_TYPE)
    arena.set_mint(300)
    assert arena.make(type=ids.MODULE, name="late", parent=0, hold=True) == 300
    with pytest.raises(ObjectError, match="invalid"):
        arena.set_mint(5)
    assert arena.mint() == 301
    assert_band_is_sound(arena)


def random_arena(seed: int, count: int) -> Arena:
    """A band of random objects: random holders, random contents, random places in the tree."""
    rng = random.Random(seed)
    arena = Arena(1 << 20)
    arena.make_root(type=ids.ROOT_TYPE)
    holders = [0]
    for number in range(count):
        parent = rng.choice(holders)
        kwargs: dict[str, Any] = {"parent": parent}
        if rng.random() < 0.8:
            kwargs["type"] = rng.choice([ids.MODULE, ids.TYPE, ids.U8, ids.LIST, 300, 70000])
        if rng.random() < 0.8:
            kwargs["name"] = bytes(rng.randrange(256) for _ in range(rng.randrange(0, 20)))
        if rng.random() < 0.4:
            kwargs["context"] = [rng.getrandbits(64) for _ in range(rng.randrange(0, 6))]
        if rng.random() < 0.4:
            if kwargs.get("type") in FIXED and rng.random() < 0.5:
                kwargs["payload"] = bytes(FIXED[kwargs["type"]])
                kwargs["payload_by_type"] = True
            else:
                kwargs["payload"] = bytes(rng.randrange(256) for _ in range(rng.randrange(0, 40)))
        if rng.random() < 0.3:
            kwargs["words"] = {"alloc_weight": rng.getrandbits(64), "lock": rng.getrandbits(64)}
        kwargs["hold"] = rng.random() < 0.4
        made = arena.make(**kwargs)
        assert made == number + 1
        if kwargs["hold"]:
            holders.append(made)
    return arena


@pytest.mark.parametrize("seed", range(4))
def test_a_random_band_keeps_the_laws(seed: int) -> None:
    arena = random_arena(seed, 120)
    assert_band_is_sound(arena)
    for obj in band(arena):
        again = obj_of(arena, obj["words"]["identity_me"])
        # read twice, the same: no door changes what it reads
        assert {k: v for k, v in again.items() if k != "id"} == obj


@pytest.mark.parametrize("seed", range(3))
def test_what_a_setter_writes_a_getter_reads(seed: int) -> None:
    arena = random_arena(seed, 60)
    rng = random.Random(seed)
    for obj in band(arena):
        me = obj["words"]["identity_me"]
        for name in obj["words"]:
            if name in MANAGED or name == "magic":  # the root is recognised by its magic
                continue
            value = rng.getrandbits(64)
            arena.set_word(me, name, value)
            assert arena.word(me, name) == value
            assert obj_of(arena, me)["words"][name] == value
    assert_band_is_sound(arena)  # the words that were written did not move anything


@pytest.mark.parametrize("seed", range(3))
def test_unhooking_and_releasing_keep_the_laws(seed: int) -> None:
    arena = random_arena(seed, 80)
    rng = random.Random(500 + seed)
    # unhook some children of the holders: the ring closes over the gap, the count shrinks
    for obj in band(arena):
        words = obj["words"]
        if "hold_head" in words and words["hold_count"]:
            before = arena.children(words["identity_me"])
            gone = rng.choice(before)
            ring.unhook(arena, gone)
            after = arena.children(words["identity_me"])
            assert after == [c for c in before if c != gone]
            assert hold.count(arena, words["identity_me"]) == len(after)
            assert arena.word(gone, "ring_parent") == arena.word(gone, "ring_prev") == 0
            # a child that was cut out can be put back into a ring by nobody, but it still lives
            assert arena.place(gone) is not None
    # release some objects: they leave the circle and their ids are never found again
    victims = rng.sample(arena.circle(), 10)
    for victim in victims:
        at = arena.place(victim)
        assert at is not None
        identity.unlink(arena, victim)
        assert arena.place(victim) is None
        assert victim not in arena.circle()
        assert arena.read_at(at)["words"]["identity_me"] == 2**64 - 1  # the wreck mark
    with pytest.raises(ObjectError, match="invalid"):
        identity.unlink(arena, 0)  # the root is never released
    # the band still walks from end to end
    objects = band(arena)
    assert sum(obj["size"] for obj in objects) == arena.frontier()


def test_the_analyst_names_what_was_broken_behind_the_doors() -> None:
    """A band changed with the setters, past the doors that keep it whole, is found out."""

    def broken(word: str, id: int, value: int, expect: str) -> None:
        arena = Arena(1 << 16)
        fill(arena)
        assert analyst.check(arena) == []
        arena.set_word(id, word, value)
        problems = analyst.check(arena)
        assert any(expect in problem for problem in problems), (word, problems)

    broken("hold_count", ids.TYPES, 99, "holds")
    broken("ring_next", ids.U8, ids.U64, "ring words")
    broken("ring_parent", ids.U8, ids.TYPES, "parent")
    broken("identity_next", ids.RXF, ids.TYPE, "circle")
    broken("identity_me", ids.RXF, ids.PYMERGETIC, "twice")
    broken("hold_head", ids.UINT, ids.I8, "ring")


def test_a_released_leaf_leaves_a_sound_band() -> None:
    arena = Arena(1 << 16)
    fill(arena)
    leaves = [ids.TEMP, ids.STATE, ids.F64, ids.INTRINSIC]
    for leaf in leaves:
        ring.unhook(arena, leaf)
        identity.unlink(arena, leaf)
    assert analyst.check(arena) == []
    assert [obj["words"]["identity_me"] for obj in band(arena)].count(2**64 - 1) == len(leaves)
    # a holder released with its children still in it is an orphan factory: the analyst says so
    identity.unlink(arena, ids.UINT)
    assert any("not in the ring of its parent" in problem for problem in analyst.check(arena))


def test_the_dump_and_the_table_say_what_the_band_holds() -> None:
    arena = Arena(1 << 16)
    fill(arena)
    table = analyst.table(arena)
    assert table[0].split() == ["id", "name", "at", "size", "caps"]
    assert len(table) == 1 + len(band(arena)) + 1  # a header, the objects, the end
    assert table[-1].split() == ["end", str(arena.frontier())]
    dump = analyst.dump(arena)
    assert dump[0].startswith("object at 0,")
    assert sum(line.startswith("object at") for line in dump) == len(band(arena))


@pytest.mark.parametrize("driver", ["fuzz_head.c", "fuzz_arena.c"])
def test_the_c_core_is_clean_under_the_sanitizers(driver: str, tmp_path: Path) -> None:
    gcc = shutil.which("gcc")
    if gcc is None:
        pytest.skip("no gcc")
    here = Path(__file__).resolve().parent
    src = here.parent / "src"
    sources = sorted((src / "pymergetic" / "rxf").rglob("*.c"))
    exe = tmp_path / driver.removesuffix(".c")
    build = subprocess.run(
        [gcc, "-std=c11", "-g", "-O1", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
         f"-I{src}", str(here / "rxf_c" / driver), *map(str, sources), "-o", str(exe)],
        capture_output=True, text=True, check=False,
    )
    assert build.returncode == 0, build.stderr
    run = subprocess.run([str(exe)], capture_output=True, text=True, timeout=300, check=False)
    assert run.returncode == 0 and run.stdout.strip() == "ok", run.stdout + run.stderr


def test_the_arena_does_not_depend_on_where_it_lies() -> None:
    first = Arena(1 << 16)
    second = Arena(1 << 16)
    fill(first)
    fill(second)
    assert first.bytes() == second.bytes()  # positions are relative: the same bytes at any address
