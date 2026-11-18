"""Types of the compiled seat (built from the __bind__.cpp files beside the C doors).

The submodules are shown as protocols: they are plain attributes of the module
at run time, and what a caller may do with them is the doors listed here.
"""

from typing import Any, Protocol

class ObjectError(ValueError):
    """A door answered a status other than ok; the text is the status name."""

class Arena:
    def __init__(self, capacity: int) -> None: ...
    def capacity(self) -> int: ...
    def make_root(self, type: int) -> int: ...
    def make(
        self,
        *,
        type: int | None = None,
        name: str | bytes | None = None,
        payload: str | bytes | None = None,
        payload_by_type: bool = False,
        context: list[int] | None = None,
        parent: int | None = None,
        hold: bool = False,
        words: dict[str, int] | None = None,
    ) -> int: ...
    def object(self, id: int) -> dict[str, Any] | None: ...
    def read_at(self, at: int) -> dict[str, Any]: ...
    def walk(self) -> list[tuple[int, int]]: ...
    def place(self, id: int) -> int | None: ...
    def limit(self) -> int: ...
    def frontier(self) -> int: ...
    def mint(self) -> int: ...
    def set_mint(self, mint: int) -> None: ...
    def children(self, holder: int) -> list[int]: ...
    def circle(self) -> list[int]: ...
    def find(self, holder: int, name: str | bytes) -> int | None: ...
    def word(self, id: int, name: str) -> int: ...
    def set_word(self, id: int, name: str, value: int) -> None: ...
    def bytes(self) -> bytes: ...

def encode(
    *,
    type: int | None = None,
    name: str | bytes | None = None,
    payload: str | bytes | None = None,
    payload_by_type: bool = False,
    context: list[int] | None = None,
    words: dict[str, int] | None = None,
) -> bytes: ...
def decode(raw: bytes) -> dict[str, Any]: ...

class _Caps(Protocol):
    BYTES: int
    def words(self) -> list[tuple[str, int, int]]: ...
    def known_bits(self, byte: int) -> int: ...

class _Hold(Protocol):
    def first(self, arena: Arena, holder: int) -> int: ...
    def count(self, arena: Arena, holder: int) -> int: ...

class _Identity(Protocol):
    def place(self, arena: Arena, id: int) -> int | None: ...
    def next(self, arena: Arena, id: int) -> int: ...
    def unlink(self, arena: Arena, id: int) -> None: ...

class _Ring(Protocol):
    def next(self, arena: Arena, member: int) -> int: ...
    def unhook(self, arena: Arena, child: int) -> None: ...
    def find(self, arena: Arena, holder: int, name: str) -> int | None: ...

class _Ids(Protocol):
    ROOT: int
    PYMERGETIC: int
    RXF: int
    TYPES: int
    TYPE: int
    MODULE: int
    ROOT_TYPE: int
    BORDER: int
    UINT: int
    U8: int
    U16: int
    U32: int
    U64: int
    INT: int
    I8: int
    I16: int
    I32: int
    I64: int
    FLOAT: int
    F32: int
    F64: int
    BOOL: int
    BYTES: int
    STRING: int
    LIST: int
    MAP: int
    CLASS: int
    FUNCTION: int
    NONE: int
    REF: int
    STRUCT: int
    METHOD: int
    INTRINSIC: int
    LAST_EARLY: int
    FIRST_LATE: int
    IMAGE: int
    ORIGINAL: int
    CHANGED: int
    STATE: int
    TEMP: int

caps: _Caps
hold: _Hold
identity: _Identity
ring: _Ring
ids: _Ids
