"""The fill of an empty arena: the objects that exist from the start.

An arena is plain space. This script places the root, then the modules and the
types of the minimal start, then sets the mint to the first late id and places
the image and its borders (docs/specs/proposed/architecture/arena-bytes.md, "Bootstrap
objects"). The script is the first description of a fill: every object is one
`make`, and the id each one gets is checked against the id the model gives it,
so a change of the order cannot go unnoticed.
"""

from __future__ import annotations

from dataclasses import dataclass, field

from .rxf import Arena, ids

# the borders: the weight of each, and the reserve in percent of the section
BORDER_WEIGHTS = {
    ids.ORIGINAL: (4000, 5),
    ids.CHANGED: (3000, 10),
    ids.STATE: (2000, 20),
    ids.TEMP: (1000, 20),
}


@dataclass(frozen=True)
class Row:
    """One object of the fill."""

    id: int
    name: str
    parent: int
    type: int | None = None
    hold: bool = False
    context: list[int] | None = None
    words: dict[str, int] = field(default_factory=dict)


def _module(id: int, name: str, parent: int) -> Row:
    return Row(id, name, parent, type=ids.MODULE, hold=True)


def _type(id: int, name: str, parent: int, *bases: int) -> Row:
    """A type: an instance of `type`, its bases are the first words of its context."""
    return Row(id, name, parent, type=ids.TYPE, context=[len(bases), *bases])


def _border(id: int) -> Row:
    weight, reserve = BORDER_WEIGHTS[id]
    names = {ids.ORIGINAL: "original", ids.CHANGED: "changed", ids.STATE: "state", ids.TEMP: "temp"}
    return Row(
        id,
        names[id],
        ids.IMAGE,
        type=ids.BORDER,
        # equipment and build: not known yet, the words are there to be filled
        context=[0, 0],
        words={"alloc_weight": weight, "alloc_prev": 0, "alloc_next": 0, "alloc_reserve": reserve},
    )


# the minimal start: everything that makes types, in the order of the ids
EARLY = [
    _module(ids.PYMERGETIC, "pymergetic", ids.ROOT),
    _module(ids.RXF, "rxf", ids.PYMERGETIC),
    _module(ids.TYPES, "types", ids.RXF),
    # the origin of the types: it carries no type, and no base
    Row(ids.TYPE, "type", ids.TYPES, context=[0]),
    _type(ids.MODULE, "module", ids.TYPES, ids.TYPE),
    _type(ids.ROOT_TYPE, "root", ids.TYPES, ids.MODULE),
    _type(ids.BORDER, "border", ids.TYPES, ids.TYPE),
    _module(ids.UINT, "uint", ids.TYPES),
    _type(ids.U8, "u8", ids.UINT, ids.TYPE),
    _type(ids.U16, "u16", ids.UINT, ids.TYPE),
    _type(ids.U32, "u32", ids.UINT, ids.TYPE),
    _type(ids.U64, "u64", ids.UINT, ids.TYPE),
    _module(ids.INT, "int", ids.TYPES),
    _type(ids.I8, "i8", ids.INT, ids.TYPE),
    _type(ids.I16, "i16", ids.INT, ids.TYPE),
    _type(ids.I32, "i32", ids.INT, ids.TYPE),
    _type(ids.I64, "i64", ids.INT, ids.TYPE),
    _module(ids.FLOAT, "float", ids.TYPES),
    _type(ids.F32, "f32", ids.FLOAT, ids.TYPE),
    _type(ids.F64, "f64", ids.FLOAT, ids.TYPE),
    _type(ids.BOOL, "bool", ids.TYPES, ids.TYPE),
    _type(ids.BYTES, "bytes", ids.TYPES, ids.TYPE),
    _type(ids.STRING, "string", ids.TYPES, ids.BYTES),
    _type(ids.LIST, "list", ids.TYPES, ids.TYPE),
    _type(ids.MAP, "map", ids.TYPES, ids.TYPE),
    _type(ids.CLASS, "class", ids.TYPES, ids.TYPE),
    _type(ids.FUNCTION, "function", ids.TYPES, ids.TYPE),
    _type(ids.NONE, "none", ids.TYPES, ids.TYPE),
    _type(ids.REF, "ref", ids.TYPES, ids.TYPE),
    _type(ids.STRUCT, "struct", ids.TYPES, ids.TYPE),
    _type(ids.METHOD, "method", ids.TYPES, ids.FUNCTION),
    _type(ids.INTRINSIC, "intrinsic", ids.TYPES, ids.TYPE),
]

# what is not needed to make types: it is created behind the small ids
LATE = [
    _module(ids.IMAGE, "image", ids.RXF),
    _border(ids.ORIGINAL),
    _border(ids.CHANGED),
    _border(ids.STATE),
    _border(ids.TEMP),
]


def _place(arena: Arena, row: Row) -> None:
    made = arena.make(
        type=row.type,
        name=row.name,
        parent=row.parent,
        hold=row.hold,
        context=row.context,
        words=row.words or None,
    )
    assert made == row.id, f"{row.name}: the model gave id {made}, the fill expects {row.id}"


def fill(arena: Arena) -> None:
    """Place the root and every object that exists from the start."""
    assert arena.make_root(type=ids.ROOT_TYPE) == ids.ROOT
    for row in EARLY:
        _place(arena, row)
    # the ids up to 255 stay for the types: the rest is created behind them
    arena.set_mint(ids.FIRST_LATE)
    for row in LATE:
        _place(arena, row)
