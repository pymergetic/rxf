"""
one object without an arena: its words, its form, the refusals of the core
"""

from collections.abc import Mapping, Sequence


class ObjectError(ValueError):
    pass

class BusyError(ObjectError):
    pass

class StaleViewError(ObjectError):
    pass

def words() -> list[tuple[str, int, int]]:
    """the words: name, caps byte and bit of each, in the order of the bits"""

def status_name(status: int) -> str:
    """the name of a status the core answers"""

ROLE_EXT_FIRST: int = 20

ROLE_LIMIT: int = 62

EXT_MAX: int = 7

GATE_LOCK: int = 64

GATE_EXT: int = 128

def form_size(*, type: int | None = None, name_len: int | None = None, context_len: int | None = None, payload_len: int | None = None, fixed_length: int | None = None, words: Sequence[str] = []) -> int:
    """
    the exact size of the object with these words, lengths and type; fixed_length is the payload length the type gives (a value of a type that gives one has no length of its own)
    """

def encode(*, type: int | None = None, name: bytes | str | None = None, payload: bytes | str | None = None, context: Sequence[int] | None = None, words: Mapping[str, int] | None = None, fixed_length: int | None = None) -> bytes:
    """
    the bytes of one object: every word may be set, no arena gives any; fixed_length is the payload length the type gives (a value of a type that gives one has no length of its own)
    """

def decode(raw: bytes, fixed_length: int | None = None) -> dict[str, object]:
    """
    what the object at the start of the bytes says; fixed_length is the payload length the type of the object gives, which only a value of such a type needs
    """
