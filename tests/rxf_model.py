"""The format of an object, written down a second time, from the documentation.

attic/docs/../attic/docs/specs/proposed/architecture/arena-bytes.md (OLD FORMAT the running core
still implements; live target is docs/specs/architecture/object/) says what each
bit adds and how the whole is laid out. This module follows that page and
nothing else: it shares no code with the C core, so when the core and this model
agree on the bytes of a random object, two readings of one specification have
met.

A "shape" is what an object is made of:

    type     an id, or None
    name     bytes, or None
    payload  bytes, or None
    context  a list of words, or None
    words    a dict of word names to values
"""

from __future__ import annotations

import random
from typing import Any

# "Every bit": the word bits, in the order of the bits: (name, caps byte, bit)
WORD_BITS = [
    ("ring_parent", 1, 5),
    ("ring_prev", 1, 6),
    ("ring_next", 1, 7),
    ("identity_me", 2, 0),
    ("identity_prev", 2, 1),
    ("identity_next", 2, 2),
    ("hold_head", 2, 4),
    ("hold_count", 2, 5),
    ("alloc_weight", 3, 0),
    ("alloc_span", 3, 1),
    ("alloc_prev", 3, 2),
    ("alloc_next", 3, 3),
    ("magic", 3, 4),
    ("alloc_reserve", 3, 7),
    ("version_current", 4, 0),
    ("version_back", 4, 1),
    ("version_prev", 4, 2),
    ("version_next", 4, 3),
    ("acl_allow", 4, 4),
    ("acl_deny", 4, 5),
]
WORD_NAMES = [name for name, _byte, _bit in WORD_BITS]

# "The extension": the roles from 20 up are switched by extension bytes, six to a byte (bits 1 to 6; bit 0 is the
# anchor of the byte, bit 7 says another follows). They have no name: `role_20` ... `role_61`.
EXT_FIRST = 20
ROLE_LIMIT = 62
EXT_NAMES = [f"role_{n}" for n in range(EXT_FIRST, ROLE_LIMIT)]
ALL_NAMES = WORD_NAMES + EXT_NAMES
GATE_LOCK = 0x40
GATE_EXT = 0x80

# "Payload": what a type of the start gives as the length of its payload
FIXED = {
    28: 0,
    9: 1,
    14: 1,
    21: 1,
    10: 2,
    15: 2,
    11: 4,
    16: 4,
    19: 4,
    12: 8,
    17: 8,
    20: 8,
    29: 8,
}

TYPE_VALUES = [
    0,
    1,
    4,
    5,
    9,
    255,
    256,
    65535,
    65536,
    2**32 - 1,
    2**32,
    2**64 - 1,
    *FIXED,
]


def fixed_for(shape: dict[str, Any]) -> int | None:
    """The payload length the type of a shape gives (what the root holds for it), None when it gives none."""
    type_ = shape.get("type")
    return None if type_ is None else FIXED.get(type_)


def width_of(value: int) -> int:
    """The narrowest of 1, 2, 4 and 8 bytes that holds the value."""
    for width in (1, 2, 4, 8):
        if value < 1 << (8 * width):
            return width
    raise ValueError(value)


def pad8(n: int) -> int:
    return (n + 7) // 8 * 8


def caps_bytes(shape: dict[str, Any]) -> bytes:
    """Byte 0, the caps bytes the shape needs, and the chain of extension bytes, as the format says them."""
    caps = [0] * 6
    type_ = shape.get("type")
    payload = shape.get("payload")
    if type_ is not None:
        caps[1] |= width_of(type_)
    if payload is not None:
        caps[1] |= 0x10
        if type_ is None or FIXED.get(type_) != len(payload):
            caps[5] |= width_of(len(payload))
    if shape.get("name") is not None:
        caps[2] |= 0x08
    if shape.get("context") is not None:
        caps[3] |= 0x20
    extension = [0] * 7
    for name in shape.get("words", {}):
        role = ALL_NAMES.index(name)
        if role < EXT_FIRST:
            _name, byte, bit = WORD_BITS[role]
            caps[byte] |= 1 << bit
        else:
            extension[(role - EXT_FIRST) // 6] |= 1 << (1 + (role - EXT_FIRST) % 6)
    gate = 1
    for n in range(1, 6):
        if caps[n]:
            gate |= 1 << n
    last = max((k + 1 for k in range(7) if extension[k]), default=0)
    if last:
        gate |= GATE_EXT
    chain = [extension[k] | 1 | (0x80 if k + 1 < last else 0) for k in range(last)]
    return bytes([gate] + [caps[n] for n in range(1, 6) if caps[n]] + chain)


def le(value: int, width: int) -> bytes:
    return value.to_bytes(width, "little")


def encode(shape: dict[str, Any]) -> bytes:
    """The bytes of an object: prefix, words, context, payload, name, padded."""
    type_ = shape.get("type")
    name = shape.get("name")
    payload = shape.get("payload")
    context = shape.get("context")
    words = shape.get("words", {})

    caps = caps_bytes(shape)
    prefix = bytearray(caps)
    if type_ is not None:
        prefix += le(type_, width_of(type_))
    if name is not None:
        prefix.append(len(name))
    if context is not None:
        prefix.append(len(context))
    if payload is not None and (type_ is None or FIXED.get(type_) != len(payload)):
        prefix += le(len(payload), width_of(len(payload)))
    if "alloc_weight" in words:
        prefix.append(
            words["alloc_weight"]
        )  # the weight is one byte of the prefix, behind the payload length

    # an object without words keeps no grid; the weight is no word
    grid = any(name_ != "alloc_weight" for name_ in words)
    body = bytearray()
    if grid:
        body += bytes(pad8(len(prefix)) - len(prefix))
    for name_ in ALL_NAMES:
        if name_ in words and name_ != "alloc_weight":
            body += le(words[name_], 8)
    for value in context or []:
        body += le(value, 8)
    body += payload or b""
    body += name or b""
    out = bytes(prefix) + bytes(body)
    return out + bytes(pad8(len(out)) - len(out))


def random_shape(rng: random.Random) -> dict[str, Any]:
    """Anything the format can say about one object."""
    shape: dict[str, Any] = {}
    if rng.random() < 0.7:
        shape["type"] = rng.choice(TYPE_VALUES + list(range(40)))
    if rng.random() < 0.5:
        shape["name"] = bytes(
            rng.randrange(256) for _ in range(rng.choice([0, 1, 3, 8, 9, 40, 255]))
        )
    if rng.random() < 0.6:
        fixed = FIXED.get(shape.get("type", -1))
        if fixed is not None and rng.random() < 0.5:
            size = fixed
        else:
            size = rng.choice([0, 1, 7, 8, 9, 255, 256, 300, 70000])
        shape["payload"] = bytes(rng.randrange(256) for _ in range(size))
    if rng.random() < 0.4:
        shape["context"] = [
            rng.getrandbits(64) for _ in range(rng.choice([0, 1, 2, 5, 40, 255]))
        ]
    if rng.random() < 0.8:
        chosen = [
            name for name in WORD_NAMES if rng.random() < rng.choice([0.1, 0.4, 0.9])
        ]
        if chosen:
            shape["words"] = {
                name: rng.getrandbits(8 if name == "alloc_weight" else 64)
                for name in chosen
            }
    if rng.random() < 0.25:
        # words of the extension: a few roles, near and far
        extra = rng.sample(EXT_NAMES, rng.choice([1, 1, 2, 5]))
        shape["words"] = {
            **shape.get("words", {}),
            **{name: rng.getrandbits(64) for name in extra},
        }
    return shape
