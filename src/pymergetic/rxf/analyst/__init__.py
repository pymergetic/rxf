"""The laws of the band, checked on a whole arena.

Every door of the core keeps these laws, so an arena that was only made through
them holds them all. The analyst reads the band back through the views, from the
outside, and names what is broken: that is what the tests hold the core to, and
what an image can be asked before it is trusted.

    walk       the objects follow each other from byte 0 to the frontier
    padding    every object is a multiple of 8 and its padding bytes are zero
    identity   every id lives once; the circle of the ids runs from the root
               through all of them in the order they were made and closes at
               the root; prev is the reverse of next
    rings      the children of a holder are its ring; the ring closes, the
               count is true, and every member names its parent
    orphans    every object but the root is reachable from the root
    span       a span word is the size of its object
    types      every type value is the id of an object
    holes      the room of a released object is a hole: no identity, no type, no
               name, no context, only zeros; two holes never touch and none ends
               at the frontier; the world counts them and says where the lowest
               one stands
    free ids   the register of free ids is well formed, and no id in it is in use
    fields     a field has a kind, a position and a run, and a kind that exists
    weights    the borders stand in the order of falling weight; an object that has a
               weight stands in the section that its weight says (it ends at the first
               border whose weight is not above it), and is not the child of an object
               with a lower weight
    names      a name has no dot: a path is written the way a python module is (`pymergetic.rxf.types.u8`),
               so a dot inside a name would make a path ambiguous
    references every context word that a field of its type says is an id holds the
               id of an object
    index      the index of the ids, when the band has one: it stands where the world says, and its table has the place
               of every object and nothing for an id that is not there
    locks      no object but the root is locked: the lock of an object (bit 6 of its gate) is held by whoever
               works on that object, so a band that nobody works on has none; one that is found belongs to
               somebody who is working right now, or who died. (The lock of the root is the lock of the
               structure: the doors that write take it for their time, and `freeze` holds it.)
    epoch      the epoch of the structure is even: odd means a door is writing, or died while it did
    world      the frontier is inside the limit, and the mint is ahead of all ids
"""

from __future__ import annotations

import itertools
from dataclasses import dataclass
from typing import Any

from .. import ids
from ..arena import FIELD_ID, FIELD_NO_RUN, FIELD_NUMBER, Arena
from ..object import BusyError, ObjectError
from ..stable import epoch_of, stable


@dataclass(frozen=True)
class Finding:
    """One law that is broken, and where."""

    law: str
    detail: str


def check(arena: Arena) -> list[Finding]:
    """Every law that is broken in the arena; an empty list means they all hold.

    The band is read as one piece that held still (`stable`): where somebody writes it meanwhile, the check starts
    again. A structure that never holds still (a writer at work for the whole time, or one that died holding it) is
    checked as it lies, and the `epoch` law says so."""
    try:
        return stable(arena, lambda: _check_once(arena))
    except BusyError:
        try:
            found = _check_once(arena)
        except (
            BusyError
        ):  # a door told it so in the middle: what is left to say is the epoch
            found = []
        found.insert(
            0,
            Finding(
                "epoch",
                f"the structure did not hold still (epoch {epoch_of(arena)}): a writer is at work, or died with the lock",
            ),
        )
        return found


def _check_once(arena: Arena) -> list[Finding]:
    found: list[Finding] = []
    try:
        objects = arena.objects()
    except ObjectError as refused:
        return [Finding("walk", str(refused))]

    described: list[dict[str, Any]] = [view.describe() for view in objects]
    by_id: dict[int, dict[str, Any]] = {}
    holes: list[dict[str, Any]] = []
    expected = 0
    for item in described:
        if item["at"] != expected:
            found.append(
                Finding("walk", f"object at {item['at']} where {expected} was expected")
            )
        expected = item["at"] + item["size"]
        if item["size"] % 8 or item["at"] % 8 or not item["padding_clean"]:
            found.append(
                Finding("padding", f"object at {item['at']} is not padded clean")
            )
        me = item["words"].get("identity_me")
        if me is None:
            holes.append(item)  # an object that has no id is a hole
            found += _hole(item)
        elif me in by_id:
            found.append(Finding("identity", f"id {me} lives twice"))
        else:
            by_id[me] = item
        if item.get("gate", 0) & 0x40 and me != 0:
            found.append(
                Finding("locks", f"id {me} (at {item['at']}) is locked")
                if me is not None
                else Finding("locks", f"the hole at {item['at']} is locked")
            )
        if me is not None and b"." in (item["name"] or b""):
            found.append(Finding("names", f"id {me} has a dot in its name"))
        span = item["words"].get("alloc_span")
        if span is not None and span != item["size"]:
            found.append(Finding("span", f"id {me}: span {span}, size {item['size']}"))
    if expected != arena.frontier:
        found.append(
            Finding(
                "walk", f"the walk ends at {expected}, the frontier is {arena.frontier}"
            )
        )

    found += _holes_of_the_world(arena, holes)
    found += _free_ids(arena, by_id)
    found += _index(arena, described, by_id)
    found += _schema(described, by_id)
    found += _weights(described, by_id)
    found += _circle(by_id)
    found += _rings(by_id)
    found += _types(by_id)
    if arena.frontier > arena.limit:
        found.append(Finding("world", "the frontier is beyond the limit"))
    if by_id and arena.mint <= max(by_id):
        found.append(
            Finding("world", f"the mint {arena.mint} is not ahead of id {max(by_id)}")
        )
    return found


def _hole(item: dict[str, Any]) -> list[Finding]:
    """What the room of a released object looks like: an empty object of zeros."""
    empty = (
        not item["words"]
        and item["type"] is None
        and item["name"] is None
        and item["context"] is None
        and item["payload"] is not None
        and not any(item["payload"])
    )
    return [] if empty else [Finding("holes", f"the hole at {item['at']} is not empty")]


def _holes_of_the_world(arena: Arena, holes: list[dict[str, Any]]) -> list[Finding]:
    found: list[Finding] = []
    if arena.hole_count != len(holes):
        found.append(
            Finding(
                "holes",
                f"the world counts {arena.hole_count} holes, the band holds {len(holes)}",
            )
        )
    lowest = min((item["at"] for item in holes), default=0)
    if arena.hole_head != lowest:
        found.append(
            Finding(
                "holes",
                f"the world says the lowest hole is at {arena.hole_head}, it is at {lowest}",
            )
        )
    for before, after in itertools.pairwise(holes):
        if before["at"] + before["size"] == after["at"]:
            found.append(
                Finding("holes", f"the holes at {before['at']} and {after['at']} touch")
            )
    if holes and holes[-1]["at"] + holes[-1]["size"] == arena.frontier:
        found.append(
            Finding(
                "holes",
                f"the hole at {holes[-1]['at']} ends at the frontier: that is room",
            )
        )
    return found


def _free_ids(arena: Arena, by_id: dict[int, dict[str, Any]]) -> list[Finding]:
    found: list[Finding] = []
    previous_end = 0
    for start, number in arena.free_ids:
        if start <= previous_end or number < 1 or start + number > arena.mint:
            found.append(
                Finding(
                    "free ids",
                    f"the range ({start}, {number}) is out of order or beyond the mint",
                )
            )
        for id in range(start, min(start + number, arena.mint)):
            if id in by_id:
                found.append(Finding("free ids", f"id {id} is free and in use"))
                break
        previous_end = start + number
    return found


def _index(
    arena: Arena, described: list[dict[str, Any]], by_id: dict[int, dict[str, Any]]
) -> list[Finding]:
    """The index of the ids, when the world names one: it stands where the world says, it is the object that it should
    be, and its table has the place of every object and nothing for an id that is not there."""
    root = arena.object(0)
    context = None if root is None else root.context
    if context is None or len(context) < 9 or context[8] == 0:
        return []  # no index: the band is slower and no less right
    where = context[8]
    try:
        view = arena.at(where)
        named = view.id is not None and view.name == b"index"
        payload = view.payload
    except ObjectError:
        named, payload = False, None
    if not named:
        return [
            Finding(
                "index",
                f"the world says the index stands at {where}, and no index is there",
            )
        ]
    if payload is None or len(payload) % 8:
        return [Finding("index", "the table of the index is no table of positions")]
    entries = [
        int.from_bytes(payload[i : i + 8], "little") for i in range(0, len(payload), 8)
    ]
    found: list[Finding] = []
    for id_, item in by_id.items():
        if id_ == 0:
            continue
        if id_ >= len(entries):
            found.append(
                Finding(
                    "index",
                    f"id {id_} is beyond the {len(entries)} entries of the table",
                )
            )
        elif entries[id_] != item["at"]:
            found.append(
                Finding(
                    "index",
                    f"id {id_} stands at {item['at']}, the index says {entries[id_]}",
                )
            )
    for id_, at in enumerate(entries):
        if at != 0 and id_ not in by_id:
            found.append(
                Finding(
                    "index", f"the index has a place for id {id_}, and nothing is there"
                )
            )
    return found[:20]


def _weights(
    described: list[dict[str, Any]], by_id: dict[int, dict[str, Any]]
) -> list[Finding]:
    """The band is sorted by weight, with the borders in between."""
    found: list[Finding] = []
    borders = [
        item
        for item in described
        if item["type"] == ids.BORDER and "alloc_weight" in item["words"]
    ]
    for earlier, later in itertools.pairwise(borders):
        if later["words"]["alloc_weight"] >= earlier["words"]["alloc_weight"]:
            found.append(
                Finding(
                    "weights",
                    f"the border at {later['at']} is not lighter than the one at {earlier['at']}",
                )
            )
    for item in described:
        me = item["words"].get("identity_me")
        weight = item["words"].get("alloc_weight")
        if me is None or me == 0 or not weight or item["type"] == ids.BORDER:
            continue
        start = 0
        end = None
        for border in borders:
            if border["words"]["alloc_weight"] <= weight:
                end = border["at"]
                break
            start = border["at"] + border["size"]
        if item["at"] < start or (end is not None and item["at"] >= end):
            where = "" if end is None else f" before {end}"
            found.append(
                Finding(
                    "weights",
                    f"id {me}, weight {weight}, stands at {item['at']}, its section is from {start}{where}",
                )
            )
        parent = by_id.get(item["words"].get("ring_parent", -1))
        parent_weight = parent["words"].get("alloc_weight") if parent else None
        if parent_weight and parent_weight < weight:
            found.append(
                Finding(
                    "weights",
                    f"id {me}, weight {weight}, is the child of a weight of {parent_weight}",
                )
            )
    return found


def _schema(
    described: list[dict[str, Any]], by_id: dict[int, dict[str, Any]]
) -> list[Finding]:
    """The fields of the types, and the ids that the context words of their instances hold."""
    found: list[Finding] = []
    id_fields: dict[
        int, list[tuple[int, int | None]]
    ] = {}  # type -> (position, run) of its fields of the kind id
    for item in described:
        if item["type"] != ids.FIELD or "identity_me" not in item["words"]:
            continue
        context = item["context"]
        if (
            context is None
            or len(context) != 3
            or context[0] not in (FIELD_NUMBER, FIELD_ID)
        ):
            found.append(
                Finding(
                    "fields",
                    f"the field at {item['at']} has no kind, position and run that exist",
                )
            )
            continue
        if context[0] == FIELD_ID:
            run = None if context[2] == FIELD_NO_RUN else context[2]
            id_fields.setdefault(item["words"].get("ring_parent", 0), []).append(
                (context[1], run)
            )
    for item in described:
        context = item["context"]
        if (
            context is None
            or item["type"] not in id_fields
            or "identity_me" not in item["words"]
        ):
            continue
        for position, run in id_fields[item["type"]]:
            count = 1 if run is None else (context[run] if run < len(context) else 0)
            for word in context[position : position + count]:
                if word not in by_id:
                    found.append(
                        Finding(
                            "references",
                            f"id {item['words']['identity_me']} names id {word}, which is no object",
                        )
                    )
    return found


def _circle(by_id: dict[int, dict[str, Any]]) -> list[Finding]:
    found: list[Finding] = []
    if 0 not in by_id:
        return [Finding("identity", "the root is missing")]
    seen = [0]
    at = by_id[0]["words"]["identity_next"]
    while at != 0 and len(seen) <= len(by_id):
        node = by_id.get(at)
        if node is None:
            found.append(
                Finding("identity", f"the circle runs into id {at}, which is not there")
            )
            return found
        if node["words"]["identity_prev"] != seen[-1]:
            found.append(
                Finding(
                    "identity",
                    f"id {at}: prev is {node['words']['identity_prev']}, not {seen[-1]}",
                )
            )
        seen.append(at)
        at = node["words"]["identity_next"]
    if at != 0:
        found.append(Finding("identity", "the circle does not close at the root"))
    if by_id[0]["words"]["identity_prev"] != seen[-1]:
        found.append(Finding("identity", "the root's prev is not the newest id"))
    # the circle is in the order the objects were made, not in the order of the ids: ids are given again
    if set(seen) != set(by_id):
        found.append(
            Finding(
                "identity", f"ids outside the circle: {sorted(set(by_id) - set(seen))}"
            )
        )
    return found


def _rings(by_id: dict[int, dict[str, Any]]) -> list[Finding]:
    found: list[Finding] = []
    reached = {0}
    for holder_id, holder in by_id.items():
        words = holder["words"]
        if "hold_head" not in words:
            continue
        ring: list[int] = []
        at = words["hold_head"]
        while at != 0 and at not in ring and at in by_id:
            ring.append(at)
            node = by_id[at]["words"]
            if node.get("ring_parent") != holder_id:
                found.append(
                    Finding(
                        "rings",
                        f"id {at} sits in the ring of {holder_id} and names {node.get('ring_parent')}",
                    )
                )
            at = node.get("ring_next", 0)
        if ring and at != ring[0]:
            found.append(Finding("rings", f"the ring of {holder_id} does not close"))
        for index, member in enumerate(ring):
            node = by_id[member]["words"]
            if node.get("ring_prev") != ring[index - 1]:
                found.append(
                    Finding("rings", f"id {member}: ring prev is not {ring[index - 1]}")
                )
        if words["hold_count"] != len(ring):
            found.append(
                Finding(
                    "rings",
                    f"id {holder_id} counts {words['hold_count']}, its ring has {len(ring)}",
                )
            )
        reached.update(ring)
    for id, item in by_id.items():
        if id not in reached:
            found.append(
                Finding(
                    "orphans", f"id {id} (at {item['at']}) is reachable from no holder"
                )
            )
    return found


def _types(by_id: dict[int, dict[str, Any]]) -> list[Finding]:
    found: list[Finding] = []
    for id, item in by_id.items():
        if item["type"] is not None and item["type"] not in by_id:
            found.append(Finding("types", f"id {id}: type {item['type']} is no object"))
    return found
