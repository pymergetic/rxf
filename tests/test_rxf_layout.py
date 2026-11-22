"""One object: the form gives its size, the layout reads it back, one law.

The core (through the extension) is held to a model of the format written down
a second time (tests/rxf_model.py, from the documentation alone):

- the kinds the documentation lists have the header bytes and the size it says
- for random objects of every shape the caps can say, the core writes the very
  bytes the model writes, and reads them back
- what is not an object is refused for the reason that makes it none, and an
  object that is cut is never read
"""

from __future__ import annotations

import random
from typing import Any

import build_ext
import pytest

build_ext.build()

from pymergetic.rxf import (
    ObjectError,
    decode,
    encode,
    form_size,
    ids,
    words,
)
from tests import rxf_model as model
from tests.rxf_seeds import seeds


def refused(raw: bytes, fixed_length: int | None = None) -> str:
    """The reason decode gives for bytes that are no object."""
    with pytest.raises(ObjectError) as caught:
        decode(raw, fixed_length=fixed_length)
    return str(caught.value).removeprefix("refused: ")


# ---- the kinds of "Kinds" ------------------------------------------------------------------

IDENTITY_AND_RING = {name: 0 for name in model.WORD_NAMES[:6]}
HOLD = {"hold_head": 0, "hold_count": 0}
# the root has an identity, hold, alloc and magic, and no ring
ROOT_WORDS = {
    name: 0
    for name in (
        "identity_me",
        "identity_prev",
        "identity_next",
        "hold_head",
        "hold_count",
        "alloc_weight",
        "alloc_span",
        "alloc_prev",
        "alloc_next",
        "magic",
    )
}

KINDS = [
    # (what it is, shape, header bytes, size)
    (
        "list element, value",
        {"type": ids.U64, "payload": bytes(8), "words": IDENTITY_AND_RING},
        "07 F1 07",
        64,
    ),
    (
        "list element, string",
        {"type": ids.STRING, "payload": b"rxf", "words": IDENTITY_AND_RING},
        "27 F1 07 01",
        64,
    ),
    (
        "module",
        {
            "type": ids.MODULE,
            "name": b"pymergetic",
            "words": {**IDENTITY_AND_RING, **HOLD},
        },
        "07 E1 3F",
        88,
    ),
    (
        "type",
        {
            "type": ids.TYPE,
            "name": b"module",
            "context": [1, ids.TYPE],
            "words": IDENTITY_AND_RING,
        },
        "0F E1 0F 20",
        80,
    ),
    (
        "border",
        {
            "type": ids.BORDER,
            "name": b"original",
            "context": [0, 0],
            "words": {
                **IDENTITY_AND_RING,
                "alloc_weight": 4000,
                "alloc_prev": 0,
                "alloc_next": 0,
                "alloc_reserve": 5,
            },
        },
        "0F E1 0F AD",
        112,
    ),
    (
        # the root: the world in its context, the lengths of the types and the free ids in its payload
        "root",
        {
            "type": ids.ROOT_TYPE,
            "context": [0] * 6,
            "payload": bytes(512),
            "words": ROOT_WORDS,
        },
        "2F 11 37 3F 02",
        656,
    ),
    # "Values inline": [10, 20, 30] of u64 in the payload of one object
    (
        "list with its values inline",
        {
            "type": ids.LIST,
            "name": b"items",
            "payload": bytes(24),
            "words": IDENTITY_AND_RING,
        },
        "27 F1 0F 01",
        88,
    ),
]


def header_of(raw: bytes) -> str:
    """The caps bytes of an object, as the documentation writes them: byte 0 and the caps it names."""
    return raw[: raw[0].bit_count()].hex(" ").upper()


@pytest.mark.parametrize(
    ("what", "shape", "header", "size"), KINDS, ids=[k[0] for k in KINDS]
)
def test_the_kinds_of_the_documentation(
    what: str, shape: dict[str, Any], header: str, size: int
) -> None:
    raw = encode(**shape, fixed_length=model.fixed_for(shape))
    assert len(raw) == size, what
    assert header_of(raw) == header, what
    assert (
        form_size(
            type=shape.get("type"),
            name_len=len(shape["name"]) if "name" in shape else None,
            context_len=len(shape["context"]) if "context" in shape else None,
            payload_len=len(shape["payload"]) if "payload" in shape else None,
            fixed_length=model.fixed_for(shape),
            words=list(shape["words"]),
        )
        == size
    )
    assert raw == model.encode(shape)


def test_a_u8_value_is_eight_bytes() -> None:
    # "A u8 value is 8 bytes": the type gives the length, the object says none
    assert len(encode(type=ids.U8, payload=b"\x07", fixed_length=1)) == 8


# ---- the model --------------------------------------------------------------------------------


@pytest.mark.parametrize("seed", seeds(8))
def test_the_core_writes_the_bytes_the_model_writes(seed: int) -> None:
    rng = random.Random(seed)
    for _ in range(150):
        shape = model.random_shape(rng)
        assert encode(**shape, fixed_length=model.fixed_for(shape)) == model.encode(
            shape
        ), shape


@pytest.mark.parametrize("seed", seeds(8))
def test_what_encode_puts_in_decode_gives_back(seed: int) -> None:
    rng = random.Random(1000 + seed)
    for _ in range(150):
        shape = model.random_shape(rng)
        raw = encode(**shape, fixed_length=model.fixed_for(shape))
        got = decode(raw, fixed_length=model.fixed_for(shape))
        assert got["size"] == len(raw)
        assert got["type"] == shape.get("type")
        assert got["name"] == shape.get("name")
        assert got["payload"] == shape.get("payload")
        assert got["context"] == shape.get("context")
        assert got["words"] == shape.get("words", {})
        assert got["padding_clean"] is True
        # trailing bytes behind the object are not part of it
        assert decode(raw + b"\xff" * 5, fixed_length=model.fixed_for(shape))[
            "size"
        ] == len(raw)


@pytest.mark.parametrize("seed", seeds(4))
def test_the_form_size_is_the_size_of_what_is_made(seed: int) -> None:
    rng = random.Random(2000 + seed)
    for _ in range(150):
        shape = model.random_shape(rng)
        size = form_size(
            type=shape.get("type"),
            name_len=len(shape["name"]) if "name" in shape else None,
            context_len=len(shape["context"]) if "context" in shape else None,
            payload_len=len(shape["payload"]) if "payload" in shape else None,
            fixed_length=model.fixed_for(shape),
            words=list(shape.get("words", {})),
        )
        assert size == len(encode(**shape, fixed_length=model.fixed_for(shape)))


def test_the_words_are_the_bits_of_every_bit() -> None:
    assert words() == model.WORD_BITS


def test_the_length_a_type_gives_comes_from_outside_the_object() -> None:
    """A value of such a type says no length; the reader of its bytes is told, or refuses."""
    raw = encode(type=ids.U32, payload=bytes(4), fixed_length=4)
    assert decode(raw, fixed_length=4)["payload"] == bytes(4)
    assert refused(raw) == "length"  # nobody said what a u32 measures
    assert (
        len(raw) == 8
    )  # a prefix of 2 bytes and the 4 of the value: the length is not in there


def test_the_type_takes_the_narrowest_width() -> None:
    for value, width in [
        (0, 1),
        (255, 1),
        (256, 2),
        (65535, 2),
        (65536, 4),
        (2**32 - 1, 4),
        (2**32, 8),
    ]:
        got = decode(encode(type=value))
        assert (got["type"], got["type_width"]) == (value, width)


def test_a_payload_the_type_measures_has_no_length_of_its_own() -> None:
    raw = encode(type=ids.U32, payload=bytes(4), fixed_length=4)
    assert decode(raw, fixed_length=4)["payload_width"] == 0
    longer = encode(type=ids.U32, payload=bytes(5), fixed_length=4)
    # not the length the type gives: the object says it
    assert decode(longer, fixed_length=4)["payload_width"] == 1
    assert decode(encode(type=ids.STRING, payload=b""))["payload_width"] == 1


def test_an_empty_name_is_a_name_and_no_name_is_none() -> None:
    assert decode(encode(type=ids.MODULE, name=b""))["name"] == b""
    assert decode(encode(type=ids.MODULE))["name"] is None


# ---- what is refused -------------------------------------------------------------------------------


def test_no_anchor_is_no_object() -> None:
    assert refused(b"\x02\x00\x00\x00\x00\x00\x00\x00") == "gate"
    assert refused(b"\x00") == "gate"


@pytest.mark.parametrize(
    ("raw", "reason"),
    [
        (b"", "cut"),
        (bytes([0x03]), "cut"),  # names caps byte 1, which is not there
        (bytes([0x03, 0x03, 0, 0, 0, 0, 0, 0]), "width"),  # type: 1 and 2 bytes at once
        (bytes([0x03, 0x0C, 0, 0, 0, 0, 0, 0]), "width"),
        (
            bytes([0x23, 0x10, 0x03, 0, 0, 0, 0, 0]),
            "width",
        ),  # payload width of two bits
        (bytes([0x07, 0x00, 0x40, 0, 0, 0, 0, 0]), "reserved"),  # a free bit of byte 2
        (bytes([0x07, 0x00, 0x80, 0, 0, 0, 0, 0]), "reserved"),
        (bytes([0x13, 0x00, 0x40, 0, 0, 0, 0, 0]), "reserved"),  # a free bit of byte 4
        (bytes([0x13, 0x00, 0x80, 0, 0, 0, 0, 0]), "reserved"),
        (
            bytes([0x23, 0x00, 0x01, 0, 0, 0, 0, 0]),
            "reserved",
        ),  # a payload width without the payload bit
        (bytes([0x23, 0x10, 0x10, 0, 0, 0, 0, 0]), "reserved"),  # a free bit of byte 5
        # the extension: a byte of the chain has its anchor, the chain is not cut, and not longer than a reader knows
        (
            bytes([0x83, 0x00, 0x00, 0, 0, 0, 0, 0]),
            "gate",
        ),  # an extension byte without its anchor
        (
            bytes([0x83, 0x00]),
            "cut",
        ),  # the gate says an extension follows, and there is none
        (
            bytes([0x83, 0x00, 0x81]),
            "cut",
        ),  # it says another follows, and there is none
        (
            bytes([0x81, *([0x81] * 8), *([0] * 7)]),
            "reserved",
        ),  # a chain of more bytes than this reader knows
        (
            bytes([0x03, 0x11, 0x05, 0, 0, 0, 0, 0]),
            "length",
        ),  # a payload of a type that gives no length
    ],
)
def test_what_is_no_object_is_refused_for_its_reason(raw: bytes, reason: str) -> None:
    assert refused(raw) == reason


def test_the_lock_of_the_gate_changes_nothing_of_the_layout() -> None:
    rng = random.Random(11)
    for _ in range(300):
        shape = model.random_shape(rng)
        fixed = model.fixed_for(shape)
        raw = encode(**shape, fixed_length=fixed)
        assert raw[0] & 0x40 == 0  # an object made is not locked
        locked = bytes([raw[0] | 0x40]) + raw[1:]
        seen: dict[str, Any] = decode(raw, fixed_length=fixed)
        again: dict[str, Any] = decode(locked, fixed_length=fixed)
        for field, value in seen.items():
            if field not in ("gate", "caps"):
                assert again[field] == value, (
                    field
                )  # nothing of the layout depends on the lock
        assert (
            again["gate"] == seen["gate"] | 0x40
            and again["caps"][1:] == seen["caps"][1:]
        )


@pytest.mark.parametrize(
    "roles", [[20], [25], [26], [20, 61], [39], list(range(20, 62))]
)
def test_words_of_the_extension_have_their_place_by_the_number_of_their_role(
    roles: list[int],
) -> None:
    words = {f"role_{role}": role * 1000 for role in roles}
    raw = encode(type=ids.U8, name=b"x", words=words, fixed_length=1)
    model_bytes = model.encode({"type": ids.U8, "name": b"x", "words": words})
    assert raw == model_bytes  # two readings of one page agree on the bytes
    seen = decode(raw, fixed_length=1)
    assert seen["words"] == words
    assert raw[0] & 0x80  # the gate says an extension follows
    last = (max(roles) - 20) // 6 + 1  # the chain is as long as the highest role needs
    chain = raw[
        3 : 3 + last
    ]  # byte 0, caps byte 1 (the type) and caps byte 2 (the name), then the chain
    assert len(chain) == last and all(
        byte & 1 for byte in chain
    )  # every byte has its anchor
    assert [bool(byte & 0x80) for byte in chain] == [True] * (last - 1) + [
        False
    ]  # "more" on all but the last


def test_an_object_without_extension_roles_has_no_chain() -> None:
    raw = encode(type=ids.U8, name=b"x", words={"ring_parent": 1}, fixed_length=1)
    assert raw[0] & 0x80 == 0 and decode(raw, fixed_length=1)["words"] == {
        "ring_parent": 1
    }


def test_an_empty_caps_byte_is_allowed_only_a_set_free_bit_is_not() -> None:
    assert decode(bytes([0x13, 0x00, 0x00, 0, 0, 0, 0, 0]))["size"] == 8


@pytest.mark.parametrize("seed", seeds(4))
def test_an_object_that_is_cut_is_never_read(seed: int) -> None:
    rng = random.Random(3000 + seed)
    for _ in range(40):
        shape = model.random_shape(rng)
        raw = encode(**shape, fixed_length=model.fixed_for(shape))
        # an object has no extent shorter than itself: a cut is refused whatever the cut is
        for cut in sorted(
            {
                0,
                1,
                len(raw) // 2,
                len(raw) - 1,
                *rng.sample(range(len(raw)), min(4, len(raw))),
            }
        ):
            if cut < len(raw):
                assert refused(raw[:cut], model.fixed_for(shape)) == "cut"
        assert decode(raw, fixed_length=model.fixed_for(shape))["size"] == len(raw)


def test_arbitrary_bytes_are_an_object_or_a_refusal() -> None:
    rng = random.Random(4)
    reasons: set[str] = set()
    for _ in range(20000):
        raw = bytes(rng.randrange(256) for _ in range(rng.randrange(0, 40)))
        try:
            got: dict[str, Any] = decode(raw)
        except ObjectError as why:
            reasons.add(str(why))
            continue
        assert 8 <= got["size"] <= len(raw) and got["size"] % 8 == 0
    # the fuzz meets every kind of refusal that bytes can earn
    assert {
        "refused: cut",
        "refused: gate",
        "refused: width",
        "refused: reserved",
    } <= reasons


def test_a_form_that_contradicts_itself_is_refused() -> None:
    with pytest.raises(ValueError, match="at most 255"):
        form_size(name_len=256)
    with pytest.raises(ValueError, match="at most 255"):
        form_size(context_len=256)
    with pytest.raises(ValueError, match="no such word"):
        form_size(words=["nothing"])
    with pytest.raises(ObjectError):
        form_size(payload_len=2**64 - 1)  # more than any arena can hold
    with pytest.raises(ValueError, match="no such word"):
        encode(words={"nothing": 1})
    # a payload that has no length of its own and a type that gives none: the form has no size
    assert form_size(type=ids.U8, payload_len=1) == form_size(
        type=ids.U8, payload_len=1, fixed_length=None
    )
    # (both are padded to 8; what differs is whether the object says its length)
    alone = decode(encode(type=ids.U8, payload=b"x"))
    measured = decode(encode(type=ids.U8, payload=b"x", fixed_length=1), fixed_length=1)
    assert (alone["payload_width"], measured["payload_width"]) == (1, 0)
