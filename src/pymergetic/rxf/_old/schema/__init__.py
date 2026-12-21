"""The schema of a type: its fields, as objects.

A type says what the context words of its instances mean. A field is an object of the type `field`, a child of
the type whose instances it describes; its name is the name of the field, and its context is three words:

    kind      `FIELD_NUMBER`, a number, or `FIELD_ID`, the id of an object
    position  the index of the context word of an instance that it describes
    run       `FIELD_NO_RUN` for one word, or the index of the context word of the instance that says how many
              words, from the position on, the field describes (the bases of a type: a count, then that many ids)

The arena reads the fields of the kind id when an object is released: a context word that is an id must not be left
pointing at nothing. Here the same fields give the context words their names.
"""

from __future__ import annotations

from dataclasses import dataclass

from .. import ids
from ..arena import FIELD_ID, FIELD_NO_RUN, FIELD_NUMBER, Arena, Object
from ..object import ObjectError

__all__ = [
    "FIELD_ID",
    "FIELD_NO_RUN",
    "FIELD_NUMBER",
    "Field",
    "context_of",
    "define",
    "fields",
]


@dataclass(frozen=True)
class Field:
    """One field of a type."""

    name: str
    kind: int
    position: int
    run: (
        int | None
    )  # the index of the context word that counts the words of the field, None for one word


def define(
    arena: Arena,
    type_id: int,
    name: str,
    kind: int,
    position: int,
    run: int | None = None,
    *,
    before: int | None = None,
    weight: int | None = None,
) -> int:
    """Make a field of a type (which has to hold): the id of the field. A `weight` puts it into the section of that
    weight (the fields of the base types are in `original`)."""
    return arena.make(
        words={"alloc_weight": weight} if weight else None,
        parent=type_id,
        type=ids.FIELD,
        name=name,
        context=[kind, position, FIELD_NO_RUN if run is None else run],
        before=before,
    )


def fields(arena: Arena, type_id: int) -> list[Field]:
    """The fields of a type, in the order of its ring; none for a type that holds nothing."""
    holder = arena.object(type_id)
    if holder is None or holder.word("hold_head") is None:
        return []
    found: list[Field] = []
    for child in arena.children(type_id):
        view = arena.object(child)
        if view is None or view.type != ids.FIELD or view.name is None:
            continue
        context = view.context
        if context is None or len(context) != 3:
            raise ObjectError(
                f"refused: the field {view.name!r} has no kind, position and run"
            )
        kind, position, run = context
        found.append(
            Field(
                view.name.decode(), kind, position, None if run == FIELD_NO_RUN else run
            )
        )
    return found


def context_of(arena: Arena, view: Object) -> dict[str, int | list[int]]:
    """The context words of an object by the names its type gives them (a run is a list)."""
    words = view.context
    if words is None or view.type is None:
        return {}
    named: dict[str, int | list[int]] = {}
    for field in fields(arena, view.type):
        if field.run is None:
            if field.position < len(words):
                named[field.name] = words[field.position]
        else:
            # a run of no words is the empty list, also when its position is behind the last word
            count = words[field.run] if field.run < len(words) else 0
            named[field.name] = words[field.position : field.position + count]
    return named
