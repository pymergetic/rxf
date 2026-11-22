"""The gaps in the ids: ids that were given, are in use by nothing, and the register may not know.

The arena keeps a register of free ids, an object of the band (a child of the root): ranges of
(start, number), lowest first. `make` takes the lowest free id before it takes the mint, and every
release writes its id into the register, which is made larger when it is full. So the register knows
every id that was released through the doors. This check is for the rest: a band that was damaged, or
written by hand, or an arena that was filled by another program. `find` walks the band and says every
gap; `refill` writes them into the register.
"""

from __future__ import annotations

from ..arena import Arena


def find(arena: Arena) -> list[tuple[int, int]]:
    """Every range of ids below the mint that no object has, lowest first."""
    live = {view.id for view in arena.objects() if view.id is not None}
    ranges: list[tuple[int, int]] = []
    start: int | None = None
    for id in range(1, arena.mint):
        if id in live:
            if start is not None:
                ranges.append((start, id - start))
                start = None
        elif start is None:
            start = id
    if start is not None:
        ranges.append((start, arena.mint - start))
    return ranges


def refill(arena: Arena) -> int:
    """Write every gap into the register of the free ids; how many ranges were written."""
    ranges = find(arena)
    arena.set_free_ids(ranges)
    return len(ranges)
