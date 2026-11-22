"""Read an arena while others write it.

A door of the arena that reads is stable by itself: it never returns a half-written answer (it starts again, or says
`BusyError`). A read that takes many doors (a walk over all objects, the analyst, a view of the whole band) is stable only
as a whole, and this is the helper for that: it reads the epoch, runs the read, and reads the epoch again. The epoch is
odd while a door writes and at least two higher after every write; when it was odd or moved, the read may have seen the band
in two states, and it runs again. Nothing here takes a lock, so a reader never keeps a writer from writing.

A band without a valid root has no epoch: its reads run once, as they are (the analyst is the one who says what is wrong).
"""

from __future__ import annotations

import time
from collections.abc import Callable, Iterator
from contextlib import contextmanager

from ..arena import Arena
from ..object import BusyError, ObjectError


def epoch_of(arena: Arena) -> int | None:
    """The epoch of the arena, or None when the band has none (no valid root)."""
    try:
        return arena.epoch
    except ObjectError:
        return None


def stable[T](
    arena: Arena, read: Callable[[], T], tries: int = 200, pause: float = 0.0005
) -> T:
    """Run `read` until the structure held still while it ran: its result. `BusyError` after `tries` runs.

    `read` has to be a pure reading (it runs again). A refusal that `read` raises while the structure moved is
    not believed (the band was torn when it looked): the read starts again; one that comes with the structure
    standing still is real, and goes on to the caller.
    """
    for _ in range(tries):
        before = epoch_of(arena)
        if before is None:
            return read()
        if before % 2:
            time.sleep(pause)
            continue
        try:
            result = read()
        except BusyError:
            time.sleep(pause)
            continue
        except ObjectError:
            if epoch_of(arena) == before:
                raise
            continue
        if epoch_of(arena) == before:
            return result
        time.sleep(pause)
    raise BusyError("refused: busy")


@contextmanager
def frozen(arena: Arena) -> Iterator[None]:
    """Hold the structure still for a block: readers go on, writers get `BusyError` until it is over."""
    arena.freeze()
    try:
        yield
    finally:
        arena.thaw()
