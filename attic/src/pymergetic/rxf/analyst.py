"""The analyst of a band: read it object by object and hold it to its own laws.

Nothing here knows how the bytes are written. The analyst only asks the arena
what it says (the getters) and checks that the answers agree with each other:
the walk covers the band, the ids are found where they live, the circle and the
rings close, nothing is an orphan. A band that was made by the doors passes;
a band that was changed behind their back does not, and the answer names what
is wrong.
"""

from __future__ import annotations

from typing import Any

from .rxf import Arena, ObjectError, identity

WRECK = 2**64 - 1  # the identity words of a released object


def _objects(arena: Arena) -> list[dict[str, Any]]:
    return [arena.read_at(at) for at, _size in arena.walk()]


def check(arena: Arena) -> list[str]:
    """What is wrong with the band; an empty list when the laws hold."""
    problems: list[str] = []
    try:
        objects = _objects(arena)
    except ObjectError as error:
        return [f"the band does not walk: {error}"]

    # the walk covers the band exactly, every object is whole and padded with zeros
    expected = 0
    for obj in objects:
        if obj["at"] != expected:
            problems.append(f"object at {obj['at']}: expected at {expected}")
        if obj["at"] % 8 or obj["size"] % 8:
            problems.append(f"object at {obj['at']}: not on 8-byte boundaries")
        if not obj["padding_clean"]:
            problems.append(f"object at {obj['at']}: a padding byte is not zero")
        expected = obj["at"] + obj["size"]
    if expected != arena.frontier():
        problems.append(f"the walk ends at {expected}, the frontier says {arena.frontier()}")
    if not arena.frontier() <= arena.limit() <= arena.capacity():
        problems.append("the frontier, the limit and the capacity are not in order")

    # every object has an identity, ids are made once and found where they live
    live: dict[int, dict[str, Any]] = {}
    for obj in objects:
        me = obj["words"].get("identity_me")
        if me is None:
            problems.append(f"object at {obj['at']}: no identity")
            continue
        if me == WRECK:
            continue  # released
        if me in live:
            problems.append(f"id {me} is made twice")
        live[me] = obj
        try:
            found = identity.place(arena, me)
        except ObjectError as error:
            found = None
            problems.append(f"id {me}: the walk fails: {error}")
        if found != obj["at"]:
            problems.append(f"id {me}: the walk finds it elsewhere than at {obj['at']}")
    if 0 not in live or live[0]["at"] != 0:
        problems.append("the root is not at byte 0")
        return problems
    if live and arena.mint() <= max(live):
        problems.append(f"the mint ({arena.mint()}) is not above the highest id ({max(live)})")

    # the circle: the root, then everything that lives, in the order they were made
    try:
        circle = arena.circle()
    except ObjectError as error:
        problems.append(f"the circle does not walk: {error}")
        return problems
    in_order = [obj["words"]["identity_me"] for obj in objects[1:] if obj["words"]["identity_me"] != WRECK]
    if circle != in_order:
        problems.append(f"the circle {circle} is not the objects in the order they were made {in_order}")
    around = [0, *circle]
    for position, me in enumerate(around):
        if me not in live:
            problems.append(f"the circle names {me}, which does not live")
            continue
        words = live[me]["words"]
        after = around[(position + 1) % len(around)]
        before = around[position - 1]
        if words.get("identity_next") != after or words.get("identity_prev") != before:
            problems.append(f"id {me}: the circle says {before} < {me} < {after}, its words say "
                            f"{words['identity_prev']} and {words['identity_next']}")

    # the rings: what a holder counts is what stands in its ring
    children_of: dict[int, list[int]] = {}
    for me, obj in live.items():
        words = obj["words"]
        if "hold_head" not in words:
            continue
        try:
            children = arena.children(me)
        except ObjectError as error:
            problems.append(f"id {me}: its ring does not walk: {error}")
            continue
        children_of[me] = children
        if len(children) != words["hold_count"]:
            problems.append(f"id {me}: holds {len(children)} children, counts {words['hold_count']}")
        if len(set(children)) != len(children):
            problems.append(f"id {me}: a child stands twice in its ring")
        for index, child in enumerate(children):
            if child not in live:
                problems.append(f"id {me}: the child {child} does not live")
                continue
            cw = live[child]["words"]
            if cw.get("ring_parent") != me:
                problems.append(f"id {child}: stands in the ring of {me}, its parent word says {cw.get('ring_parent')}")
            if cw.get("ring_next") != children[(index + 1) % len(children)] or cw.get("ring_prev") != children[index - 1]:
                problems.append(f"id {child}: the ring words do not match its place in the ring of {me}")

    # nothing is an orphan: everything that lives stands in the ring of its parent and reaches the root
    for me, obj in live.items():
        if me == 0:
            continue
        parent = obj["words"].get("ring_parent")
        if parent is None or parent not in live or me not in children_of.get(parent, []):
            problems.append(f"id {me}: not in the ring of its parent {parent}")
            continue
        walker, steps = me, 0
        while walker != 0 and steps <= len(live):
            walker = live[walker]["words"]["ring_parent"]
            steps += 1
        if walker != 0:
            problems.append(f"id {me}: does not reach the root through its parents")
    return problems


def _name(raw: bytes | None) -> str:
    return "-" if raw is None else raw.decode("utf-8", errors="replace")


def table(arena: Arena) -> list[str]:
    """One line per object: id, name, position, size, the caps bytes."""
    lines = [f"{'id':>4}  {'name':<12} {'at':>6} {'size':>5}  caps"]
    for obj in _objects(arena):
        me = obj["words"].get("identity_me")
        shown = "wreck" if me == WRECK else me
        lines.append(f"{shown!s:>4}  {_name(obj['name']):<12} {obj['at']:>6} {obj['size']:>5}  {obj['caps'].hex(' ')}")
    lines.append(f"{'':>4}  {'end':<12} {arena.frontier():>6}")
    return lines


def dump(arena: Arena) -> list[str]:
    """Every object word by word: the word-wise eye on the band."""
    lines: list[str] = []
    for obj in _objects(arena):
        lines.append(f"object at {obj['at']}, {obj['size']} bytes, caps {obj['caps'].hex(' ')}")
        if obj["type"] is not None:
            lines.append(f"  type      {obj['type']}  ({obj['type_width']} byte(s))")
        if obj["name"] is not None:
            lines.append(f"  name      {_name(obj['name'])!r}")
        for role, value in obj["words"].items():
            lines.append(f"  {role:<16} {value}")
        if obj["context"] is not None:
            lines.append(f"  context   {obj['context']}")
        if obj["payload"] is not None:
            lines.append(f"  payload   {obj['payload'].hex()}")
    return lines
