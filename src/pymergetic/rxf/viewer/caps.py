"""What the bits of the gate, of a caps byte and of an extension byte switch on (no Qt: the viewer shows the text).

The tables are "Every bit" of `attic/docs/../attic/docs/specs/proposed/architecture/arena-bytes.md`
(OLD FORMAT the running core still implements; live target is
`docs/specs/architecture/object/`), bit by bit. A bit says what it adds to the
object when it is set; a free bit must be 0, a reader refuses an object that sets one.
"""

from __future__ import annotations

from dataclasses import dataclass

FREE = "free (must be 0)"

# caps byte n (1 to 5): what bit 0 to bit 7 of it switches on
CAPS_BITS: dict[int, tuple[str, ...]] = {
    1: (
        "type: 1 byte",
        "type: 2 bytes",
        "type: 4 bytes",
        "type: 8 bytes",
        "payload (its bytes stand at the end)",
        "ring.parent (word)",
        "ring.prev (word)",
        "ring.next (word)",
    ),
    2: (
        "identity.me (word)",
        "identity.prev (word)",
        "identity.next (word)",
        "identity.name_len (1 byte, name at the end)",
        "hold.head (word)",
        "hold.count (word)",
        FREE,
        FREE,
    ),
    3: (
        "alloc.weight (1 byte: the weight class)",
        "alloc.span (word)",
        "alloc.prev (word)",
        "alloc.next (word)",
        "magic (word)",
        "context (1 byte: the count, then the words)",
        FREE,
        "alloc.reserve (word)",
    ),
    4: (
        "version.current (word)",
        "version.back (word)",
        "version.prev (word)",
        "version.next (word)",
        "acl.allow (word)",
        "acl.deny (word)",
        FREE,
        FREE,
    ),
    5: (
        "payload length: 1 byte",
        "payload length: 2 bytes",
        "payload length: 4 bytes",
        "payload length: 8 bytes",
        FREE,
        FREE,
        FREE,
        FREE,
    ),
}

# the first role that an extension byte switches on, and how many it switches
EXTENSION_FIRST_ROLE = 20
EXTENSION_ROLES = 6


@dataclass(frozen=True)
class Bit:
    """One bit of a byte: its place, whether it is set, and what it does."""

    number: int
    is_set: bool
    text: str


@dataclass(frozen=True)
class Explanation:
    """A byte of the caps, bit by bit."""

    title: str
    bits: list[Bit]


def _bits(value: int, texts: list[tuple[str, str]]) -> list[Bit]:
    """The bits of a byte; each bit has the text that says what it does set and what it does not."""
    return [
        Bit(
            number,
            bool(value >> number & 1),
            texts[number][0 if value >> number & 1 else 1],
        )
        for number in range(8)
    ]


def gate(value: int) -> Explanation:
    """Byte 0: which caps bytes exist, the lock and the extension."""
    texts = [
        (
            "this byte exists (always 1)",
            "this byte exists (always 1): it is missing here",
        )
    ]
    texts += [(f"caps byte {n} follows", f"no caps byte {n}") for n in range(1, 6)]
    texts += [("LOCK: somebody holds the object", "not locked")]
    texts += [("extension bytes follow the caps bytes", "no extension bytes")]
    return Explanation(f"gate (byte 0) = {value:08b}", _bits(value, texts))


def caps(number: int, value: int) -> Explanation:
    """Caps byte `number` (1 to 5): what each of its bits adds to the object."""
    names = CAPS_BITS[number]
    texts = [
        (name, name) for name in names
    ]  # a bit that is not set shows the same text, dimmed
    return Explanation(f"caps byte {number} = {value:08b}", _bits(value, texts))


def extension(number: int, value: int) -> Explanation:
    """Extension byte `number` (1 for the first): six roles without a name, the anchor and the chain."""
    first = EXTENSION_FIRST_ROLE + EXTENSION_ROLES * (number - 1)
    texts = [
        (
            "anchor: this byte exists (always 1)",
            "anchor missing: this is no extension byte",
        )
    ]
    texts += [
        (f"role {first + n} (word)", f"no role {first + n}")
        for n in range(EXTENSION_ROLES)
    ]
    texts += [("another extension byte follows", "the last extension byte")]
    return Explanation(f"extension byte {number} = {value:08b}", _bits(value, texts))


def explain(part: str, number: int | None, value: int) -> Explanation | None:
    """The explanation of a run of the bytes that is the gate, a caps byte or an extension byte; None for any other."""
    if part == "gate":
        return gate(value)
    if part == "caps" and number in CAPS_BITS:
        return caps(number, value)
    if part == "ext" and number is not None and number >= 1:
        return extension(number, value)
    return None
