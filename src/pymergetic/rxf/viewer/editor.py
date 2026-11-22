"""What can be done to a band from the viewer: make, move, release, undo, redo, open and save (no Qt in here).

Every change is one door of the arena. A door that refuses has written nothing, so a refusal is shown as it is,
with the reasons that can be found from the band. A change that works is remembered as the bytes before it, and
undo writes those bytes back: the same arena (and the same shared memory, when it is attached to some) stays.
"""

from __future__ import annotations

import gc
from collections.abc import Callable
from dataclasses import dataclass
from pathlib import Path

from .. import bootstrap, shared
from ..rxf import Arena, BusyError, ObjectError
from ..stable import stable
from .model import Band, Kind

ROOM = 1 << 20  # the room that a file opened for changes gets behind its bytes


@dataclass(frozen=True)
class Result:
    """What a change said: it worked (and the id it made), or why not."""

    ok: bool
    message: str
    id: int | None = None
    busy: bool = False  # refused because somebody holds the structure: try again, the arguments were not the reason


class Editor:
    """An arena, the view of it that the window draws, and the history of the changes made to it."""

    def __init__(
        self,
        arena: Arena,
        *,
        path: Path | None = None,
        mapped: shared.Shared | None = None,
    ) -> None:
        self.arena = arena
        self.band = Band(arena)
        self.path = path
        self.mapped = mapped
        self.stale = False  # true while the band is written so hard that the last read of it failed (busy)
        self._undo: list[bytes] = []
        self._redo: list[bytes] = []
        self._listeners: list[Callable[[], None]] = []

    # ---- where it comes from ------------------------------------------------------------------

    @classmethod
    def new(cls, capacity: int = ROOM) -> Editor:
        """The standard arena: the base types, the image with its borders, the schema, and the index of the ids."""
        return cls(bootstrap.new_arena(capacity, index=True))

    @classmethod
    def open(cls, path: str | Path, *, room: int = ROOM) -> Editor:
        """A file that holds a band, with room behind it to make more."""
        where = Path(path)
        raw = where.read_bytes()
        arena = Arena.from_bytes(raw, len(raw) + room)
        if arena.index_at == 0:
            arena.build_index()  # an image may leave the index out: the band builds it when it starts
        return cls(arena, path=where)

    @classmethod
    def attach(cls, path: str | Path, *, writable: bool = False) -> Editor:
        """A band in a mapped file, used where it is: read-only unless told otherwise."""
        mapped = shared.attach(path, writable=writable)
        if writable and mapped.arena.index_at == 0:
            mapped.arena.build_index()
        return cls(mapped.arena, path=Path(path), mapped=mapped)

    @property
    def writable(self) -> bool:
        return self.arena.writable

    def save(self, path: str | Path | None = None, *, index: bool = True) -> Path:
        """Write the band (up to its frontier) to a file. `index` off leaves the index of the ids out of the image
        (it is built again when the file is opened); the band here keeps its own."""
        where = Path(path) if path is not None else self.path
        if where is None:
            raise ValueError("there is no file to save to")
        raw = self.arena.bytes()
        if not index and self.arena.index_at != 0:
            copy = Arena.from_bytes(raw, self.arena.capacity)
            copy.drop_index()
            raw = copy.bytes()
        where.write_bytes(raw)
        self.path = where
        return where

    # ---- telling the window ----------------------------------------------------------------------

    def listen(self, listener: Callable[[], None]) -> None:
        """Call `listener` whenever the band changed (also by undo and redo, and by `refresh`)."""
        self._listeners.append(listener)

    def refresh(self) -> None:
        """Read the band again: it was changed by someone else, or by a change here. A band that others write
        so hard that it never holds still keeps the rows it had, and `stale` says so until a read succeeds."""
        try:
            self.band.refresh()
            self.stale = False
        except BusyError:
            self.stale = True
        for listener in self._listeners:
            listener()

    # ---- the changes ----------------------------------------------------------------------------

    def _run(self, what: str, door: Callable[[], int | None]) -> Result:
        if not self.writable:
            return Result(False, "the band is attached read-only")
        try:
            before = stable(self.arena, self.arena.bytes)
            made = door()
        except BusyError as refused:
            return Result(False, f"{what}: {refused}", busy=True)
        except ObjectError as refused:
            return Result(False, f"{what}: {refused}")
        self._undo.append(before)
        self._redo.clear()
        self.refresh()
        return Result(True, what, made)

    def make(
        self,
        *,
        parent: int,
        type: int | None,
        name: str,
        hold: bool = False,
        weight: int | None = None,
        payload: bytes | None = None,
        context: list[int] | None = None,
        before: int | None = None,
    ) -> Result:
        """Make an object under a holder."""
        words = {"alloc_weight": weight} if weight else None
        label = f"make {name or '(no name)'}"

        def door() -> int:
            return self.arena.make(
                parent=parent,
                type=type,
                name=name.encode() if name else None,
                hold=hold,
                payload=payload,
                context=context,
                words=words,
                before=before,
            )

        result = self._run(label, door)
        if not result.ok and not result.busy:
            return Result(
                False, f"{result.message}{self._why_not_make(parent, weight)}"
            )
        return result

    def move(self, id: int, holder: int, before: int | None = None) -> Result:
        """Hang an object under another holder."""
        label = f"move {self.band.title(id)} under {self.band.title(holder)}"

        def door() -> None:
            self.arena.move(id, holder, before=before)

        result = self._run(label, door)
        if not result.ok and not result.busy and self.writable:
            return Result(False, f"{result.message}{self._why_not_move(id, holder)}")
        return result

    def release(self, id: int) -> Result:
        """Release an object: its id is free again and its room is a hole."""
        label = f"release {self.band.title(id)}"

        def door() -> None:
            self.arena.release(id)

        result = self._run(label, door)
        if not result.ok and not result.busy and self.writable:
            return Result(False, f"{result.message}{self._why_not_release(id)}")
        return result

    # ---- the reasons for a refusal -----------------------------------------------------------

    def _why_not_release(self, id: int) -> str:
        row = self.band.by_id.get(id)
        if row is None:
            return " (there is no such object)"
        reasons: list[str] = []
        if id == 0:
            reasons.append("the root is never released")
        if row.kind is Kind.REGISTER:
            reasons.append("it is the register of the free ids")
        if row.kind is Kind.INDEX:
            reasons.append("it is the index of the ids (drop it to take it away)")
        children = self.arena.children(id) if self.holds(id) else []
        if children:
            reasons.append(f"it holds {len(children)} child(ren)")
        instances = sum(1 for other in self.band.rows if other.type_id == id)
        if instances:
            reasons.append(f"{instances} object(s) have it as their type")
        if not reasons:
            reasons.append(
                "an id of it stands in a context word that its schema says is an id"
            )
        return " (" + "; ".join(reasons) + ")"

    def _why_not_move(self, id: int, holder: int) -> str:
        reasons: list[str] = []
        if id == 0:
            reasons.append("the root is not moved")
        if id == holder:
            reasons.append("an object cannot hold itself")
        elif not self.holds(holder):
            reasons.append(f"{self.band.title(holder)} does not hold children")
        elif self._below(holder, id):
            reasons.append("the target is inside the object")
        if not reasons:
            reasons.append(
                "a weight or a position in front of a child that is not its own"
            )
        return " (" + "; ".join(reasons) + ")"

    def _why_not_make(self, parent: int, weight: int | None) -> str:
        if not self.holds(parent):
            return f" ({self.band.title(parent)} does not hold children)"
        if weight:
            return " (the band has no room left for its section to grow, or a heavier child under a lighter parent)"
        return ""

    def holds(self, id: int) -> bool:
        """Does the object hold children (can it be a parent)."""
        view = self.arena.object(id)
        return view is not None and view.word("hold_head") is not None

    def holders(self) -> list[int]:
        """The ids of the objects that hold children, in the order of the band."""
        return [
            row.id
            for row in self.band.rows
            if row.id is not None and self.holds(row.id)
        ]

    def _below(self, id: int, ancestor: int) -> bool:
        seen: set[int] = set()
        current: int | None = id
        while current is not None and current not in seen:
            if current == ancestor:
                return True
            seen.add(current)
            row = self.band.by_id.get(current)
            current = row.parent if row else None
        return False

    # ---- undo and redo ----------------------------------------------------------------------------

    @property
    def can_undo(self) -> bool:
        return bool(self._undo) and self.writable

    @property
    def can_redo(self) -> bool:
        return bool(self._redo) and self.writable

    def undo(self) -> bool:
        """Write back the bytes from before the last change."""
        if not self.can_undo:
            return False
        self._redo.append(self.arena.bytes())
        self._restore(self._undo.pop())
        return True

    def redo(self) -> bool:
        if not self.can_redo:
            return False
        self._undo.append(self.arena.bytes())
        self._restore(self._redo.pop())
        return True

    def _restore(self, data: bytes) -> None:
        now = self.arena.frontier
        self.arena.poke(0, data)
        if now > len(data):
            self.arena.poke(len(data), bytes(now - len(data)))
        self.refresh()

    def close(self) -> None:
        """Let go of a mapped file: the arena and the views of it are dropped first, the mapping stays while
        anything else still holds a view."""
        if self.mapped is not None:
            mapped, self.mapped = self.mapped, None
            scratch = Arena(1 << 12)
            self.arena = scratch
            self.band = Band(scratch)
            self._undo.clear()
            self._redo.clear()
            gc.collect()
            mapped.close()
