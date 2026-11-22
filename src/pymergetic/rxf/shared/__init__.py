"""An arena in shared memory: a file that processes map, and use where it is.

The band is the same bytes in every process that maps the file, so a second process opens an arena without
copying it, and what the writer makes is seen by the readers as it is written. The format has no lock: there is
one writer, and a reader reads when the writer is between two doors (a `make` is not one step for a reader that
looks while it runs). A file in `/dev/shm` is shared memory on Linux; any other file works the same, backed
by the disk.

    writer                                     reader
    shared = shared.create(path, capacity)     seen = shared.attach(path)
    shared.arena.make(...)                     seen.arena.find(...)      # the object is there, nothing was copied
"""

from __future__ import annotations

import mmap
import os
from pathlib import Path
from typing import Self

from ..arena import Arena


class Shared:
    """An arena over a mapped file, and the mapping that keeps it alive."""

    def __init__(self, path: Path, mapping: mmap.mmap, arena: Arena | None) -> None:
        self.path = path
        self._mapping = mapping
        self._arena = arena

    @property
    def arena(self) -> Arena:
        if self._arena is None:
            raise ValueError("the shared arena is closed")
        return self._arena

    def close(self) -> None:
        """Let go of the mapping. Views of the arena that are still held keep it open: drop them first."""
        self._arena = None
        self._mapping.close()

    def unlink(self) -> None:
        """Remove the file: processes that have it mapped keep their bytes, a new attach finds nothing."""
        self.path.unlink()

    def __enter__(self) -> Self:
        return self

    def __exit__(self, *_: object) -> None:
        self.close()


def create(path: str | Path, capacity: int) -> Shared:
    """Make the file with room for `capacity` bytes, zeroed, and the root of an arena in it."""
    where = Path(path)
    descriptor = os.open(where, os.O_RDWR | os.O_CREAT | os.O_EXCL, 0o600)
    try:
        os.ftruncate(descriptor, capacity)
        mapping = mmap.mmap(descriptor, capacity)
    except BaseException:
        os.close(descriptor)
        where.unlink()
        raise
    os.close(descriptor)  # the mapping holds the file
    try:
        arena = Arena.attach(mapping, True, True)
    except BaseException:
        mapping.close()
        where.unlink()
        raise
    return Shared(where, mapping, arena)


def attach(
    path: str | Path, *, writable: bool = False, as_it_lies: bool = False
) -> Shared:
    """Map a file that holds an arena. Read-only unless told otherwise: a reader changes nothing.

    The check of the band waits for a quiet structure when others write it (`BusyError` when it never comes).
    `as_it_lies` takes the band as it is: for whoever recovers a band that a writer died in."""
    where = Path(path)
    descriptor = os.open(where, os.O_RDWR if writable else os.O_RDONLY)
    try:
        size = os.fstat(descriptor).st_size
        mapping = mmap.mmap(
            descriptor, size, access=mmap.ACCESS_WRITE if writable else mmap.ACCESS_READ
        )
    finally:
        os.close(descriptor)
    try:
        arena = Arena.attach(mapping, writable, False, as_it_lies)
    except BaseException:
        mapping.close()
        raise
    return Shared(where, mapping, arena)
