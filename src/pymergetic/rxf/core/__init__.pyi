"""the object model of the byte band: arena, objects, forms"""

from collections.abc import Mapping, Sequence

from pymergetic.rxf.core import ids as ids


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

REGISTER_WEIGHT: int = 1750

INDEX_WEIGHT: int = 1500

EXT_MAX: int = 7

GATE_LOCK: int = 64

GATE_EXT: int = 128

FIXED_IDS: int = 256

FIELD_NUMBER: int = 0

FIELD_ID: int = 1

FIELD_NO_RUN: int = 18446744073709551615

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

class Object:
    """the object at a position of an arena"""

    @property
    def at(self) -> int:
        """where it stands, in bytes from arena byte 0"""

    @property
    def size(self) -> int: ...

    @property
    def gate(self) -> int:
        """byte 0"""

    @property
    def locked(self) -> bool:
        """is the lock of the object taken (bit 6 of its gate)"""

    def try_lock(self) -> bool:
        """
        take the lock in one atomic step: True when this caller holds it now, False when somebody did already
        """

    def unlock(self) -> None:
        """give the lock back (only the holder may)"""

    def describe(self) -> dict[str, object]:
        """everything the object says, as a dict"""

    @property
    def type(self) -> int | None: ...

    @property
    def name(self) -> bytes | None: ...

    @property
    def payload(self) -> bytes | None: ...

    @property
    def context(self) -> list[int] | None: ...

    def word(self, name: str) -> int | None:
        """
        a word by the name of its role, None when the object has not switched it on
        """

    def set_word(self, name: str, value: int) -> None:
        """set a word the object has; refused (missing) when it has not"""

    def set_type(self, value: int) -> None:
        """set the type; the value has to fit the width the caps chose"""

    @property
    def id(self) -> int | None: ...

class Arena:
    def __init__(self, capacity: int) -> None:
        """plain space of that many bytes with the root in it, nothing else"""

    @staticmethod
    def from_bytes(raw: bytes, capacity: int | None = None) -> Arena:
        """open the bytes of an arena, optionally in more room than they had"""

    @staticmethod
    def attach(buffer: object, writable: bool = True, create: bool = False, as_it_lies: bool = False) -> Arena:
        """
        use memory as an arena without copying it: any buffer (shared memory, a mapped file); `create` zeroes it and writes the root, otherwise it is opened as it is. A read-only attach refuses every change. The arena keeps the buffer until it is gone. The check waits for a quiet structure when others write (BusyError); `as_it_lies` takes the band as it is, for whoever recovers a band that a writer died in
        """

    @property
    def writable(self) -> bool:
        """false when the memory was attached read-only"""

    @property
    def owns_memory(self) -> bool:
        """
        true when the bytes are the arena's own, false when they are memory it was attached to
        """

    @property
    def capacity(self) -> int:
        """the bytes of the arena"""

    @property
    def limit(self) -> int:
        """the capacity as the root says it"""

    @property
    def frontier(self) -> int:
        """the fill marker: where the next object stands"""

    @property
    def mint(self) -> int:
        """the next id to give"""

    def set_mint(self, mint: int) -> None:
        """move the mint forward: the ids in between are never given"""

    @property
    def index_at(self) -> int:
        """
        where the index of the ids stands in the band (a position, void after any write), 0 while the band has none
        """

    def build_index(self) -> bool:
        """
        make the index of the ids when the band has none, or write it again from the band; True when it was made. With it, `locate` and every lookup by id is no longer a walk over the band
        """

    def drop_index(self) -> None:
        """
        take the index away (an image may leave it out; the band builds it again when it is opened for writing)
        """

    @property
    def tight(self) -> int:
        """
        the weight from which the sections are tight (they grow by what they need and no slack, and `compact` has closed their holes); 0 when none is
        """

    def compact(self, weight: int) -> int:
        """
        close the holes in the sections whose border weighs `weight` or more: their objects move down, the room that is freed is one hole behind them. The weight is kept (`tight`): those sections grow by what they need and no slack from now on. 0 closes nothing and says that no section is tight. Returns the bytes freed; positions behind the first closed hole change, ids do not
        """

    def make(self, *, parent: int, type: int | None = None, name: bytes | str | None = None, payload: bytes | str | None = None, context: Sequence[int] | None = None, hold: bool = False, words: Mapping[str, int] | None = None, forward_type: bool = False, before: int | None = None, gap: int = 0) -> int:
        """
        make an object (in a hole of its section that fits, or at the frontier) and link it: its id. It gets an identity, a place in the ring of the parent, and hold words when asked. Its type has to be an object that exists; only the bootstrap names a type that is made later (forward_type). `gap` is room left as a hole in front of it (at the frontier only): the reserve of the section a border ends
        """

    def reserve(self, bound: int) -> int:
        """
        the position an object of at most `bound` bytes would stand at; takes nothing
        """

    def commit(self, at: int, actual: int) -> None:
        """take the room: the object at `at` is `actual` bytes"""

    @property
    def hole_head(self) -> int:
        """the position of the lowest hole, 0 when there is none"""

    @property
    def hole_count(self) -> int:
        """how many holes the band holds: the room of released objects"""

    def fixed_length(self, type: int) -> int | None:
        """
        the payload length the instances of a type have, None when the type gives none
        """

    def set_fixed_length(self, type: int, length: int) -> None:
        """
        say that the instances of a type (an object below 256) have a payload of this many bytes, 0 to 254; refused while objects have the type, unless it is the length it already has
        """

    @property
    def free_ids(self) -> list[tuple[int, int]]:
        """
        the register of the free ids: ranges (start, number), lowest first; none while it is not made
        """

    def set_free_ids(self, ranges: Sequence[tuple[int, int]]) -> None:
        """
        write the register of the free ids: ranges (start, number), sorted, apart from each other and below the mint; the register is made, or made larger, when it has not the room
        """

    def children(self, holder: int) -> list[int]:
        """
        the ids of the children of a holder, in the order of its ring, read as one stable piece (BusyError when the structure does not hold still; missing for an unknown holder; invalid for one that holds nothing)
        """

    @property
    def epoch(self) -> int:
        """
        the epoch of the structure: odd while a door writes it, at least two higher after every write door
        """

    def freeze(self) -> None:
        """
        hold the structure still: the lock of the root without a move of the epoch. Readers go on, writers get BusyError until thaw
        """

    def thaw(self) -> None:
        """give the lock of the root back (after freeze)"""

    def recover(self) -> bool:
        """
        after a writer died holding the lock: clear the lock and make the epoch even; true when it had to. Only for whoever knows that nobody holds the lock for real
        """

    def find(self, holder: int, name: bytes | str) -> int | None:
        """the child of a holder with that name, None when it has none"""

    def move(self, id: int, holder: int, before: int | None = None) -> None:
        """
        hang an object under another holder: last in its ring, or in front of its child `before`; same id
        """

    def release(self, id: int) -> None:
        """
        release an object: it leaves its ring and the circle, its id is free again, and its room is a hole
        """

    def locate(self, id: int) -> int | None:
        """where an id lives, None when there is no such id"""

    def object(self, id: int) -> Object | None:
        """the object with an id, None when there is none"""

    def at(self, at: int) -> Object:
        """the object at a position"""

    def objects(self) -> list[Object]:
        """every object of the band, from byte 0 to the frontier"""

    def bytes(self) -> bytes:
        """the band: the bytes from arena byte 0 to the frontier"""

    def read(self, at: int, size: int) -> bytes:
        """a copy of `size` bytes of the arena from a position"""

    def poke(self, at: int, data: bytes) -> None:
        """
        write bytes into the arena, unchecked by the format (for tests that break it)
        """
