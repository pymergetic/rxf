"""The fill of an arena: the objects that exist from the start, and the first step behind them.

An arena is made with its root. `fill` places the modules and the base types
(attic/docs/../attic/docs/specs/proposed/architecture/arena-bytes.md — OLD FORMAT, "Bootstrap objects"); `fill_image` is the
first step behind the bootstrap: it places the image and its borders, which take the
next ids; `fill_schema` is the second, the fields of the base types. The tables are data:
every row is one `make`, and the id each one gets is checked against the id the row
expects, so a change of the order cannot go unnoticed.
"""

from __future__ import annotations

from dataclasses import dataclass, field

from .. import ids, schema
from ..arena import INDEX_WEIGHT, REGISTER_WEIGHT, Arena

# the borders: the weight of each, and the reserve in percent of the section.
# A first guess, a convention of the build and not part of the format.
BORDER_WEIGHTS = {
    # the type library: the objects of the bootstrap (the modules, the base types, the image) have this weight
    ids.CORE: (255, 10),
    ids.ORIGINAL: (192, 5),
    ids.CHANGED: (160, 10),
    ids.STATE: (128, 20),
    # the bookkeeping that has to stay in the image (the register of the free ids: it cannot be built again, because
    # `set_mint` skips ids that are no free ids), and the index of the ids (it can: it is optional in a saved image)
    ids.REGISTERS: (
        REGISTER_WEIGHT,
        20,
    ),  # the arena makes the register, so the arena says its weight
    ids.INDEX: (INDEX_WEIGHT, 20),
    ids.TEMP: (64, 20),
}

# The weight of the objects of the bootstrap: the weight of the border that ends their section, as for every section.
# They stand in front of it, and an object of the type library that is made again takes the room in front of it.
CORE_WEIGHT = BORDER_WEIGHTS[ids.CORE][0]

# The room of the section `original` is the room of the fields of the base types (`fill_schema`): 16 fields of 96
# bytes, and a little more. The room of the other sections is a percent of what they hold.
ORIGINAL_ROOM = 1664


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
    fixed: int | None = (
        None  # the payload length the instances of this type have, when the type gives one
    )


def _module(id: int, name: str, parent: int) -> Row:
    return Row(
        id,
        name,
        parent,
        type=ids.MODULE,
        hold=True,
        words={"alloc_weight": CORE_WEIGHT},
    )


def _type(
    id: int,
    name: str,
    parent: int,
    *bases: int,
    fixed: int | None = None,
    hold: bool = False,
) -> Row:
    """A type: an instance of `type`, its bases are the first words of its context.

    `fixed` is the payload length of its instances, for the types whose values have no length of their own.
    `hold` is for a type that has fields: they are its children.
    """
    return Row(
        id,
        name,
        parent,
        type=ids.TYPE,
        hold=hold,
        context=[len(bases), *bases],
        words={"alloc_weight": CORE_WEIGHT},
        fixed=fixed,
    )


def _border(id: int) -> Row:
    weight, reserve = BORDER_WEIGHTS[id]
    names = {
        ids.CORE: "core",
        ids.ORIGINAL: "original",
        ids.CHANGED: "changed",
        ids.STATE: "state",
        ids.REGISTERS: "registers",
        ids.INDEX: "index",
        ids.TEMP: "temp",
    }
    return Row(
        id,
        names[id],
        ids.IMAGE,
        type=ids.BORDER,
        # equipment and build: not known yet, the words are there to be filled
        context=[0, 0],
        words={
            "alloc_weight": weight,
            "alloc_prev": 0,
            "alloc_next": 0,
            "alloc_reserve": reserve,
        },
    )


# the minimal start: everything that makes types, in the order of the ids
EARLY = [
    _module(ids.PYMERGETIC, "pymergetic", ids.ROOT),
    _module(ids.RXF, "rxf", ids.PYMERGETIC),
    _module(ids.TYPES, "types", ids.RXF),
    # the origin of the types: it carries no type, and no base
    Row(
        ids.TYPE,
        "type",
        ids.TYPES,
        hold=True,
        context=[0],
        words={"alloc_weight": CORE_WEIGHT},
    ),
    _type(ids.MODULE, "module", ids.TYPES, ids.TYPE),
    _type(ids.ROOT_TYPE, "root", ids.TYPES, ids.MODULE, hold=True),
    _type(ids.BORDER, "border", ids.TYPES, ids.TYPE, hold=True),
    _module(ids.UINT, "uint", ids.TYPES),
    _type(ids.U8, "u8", ids.UINT, ids.TYPE, fixed=1),
    _type(ids.U16, "u16", ids.UINT, ids.TYPE, fixed=2),
    _type(ids.U32, "u32", ids.UINT, ids.TYPE, fixed=4),
    _type(ids.U64, "u64", ids.UINT, ids.TYPE, fixed=8),
    _module(ids.INT, "int", ids.TYPES),
    _type(ids.I8, "i8", ids.INT, ids.TYPE, fixed=1),
    _type(ids.I16, "i16", ids.INT, ids.TYPE, fixed=2),
    _type(ids.I32, "i32", ids.INT, ids.TYPE, fixed=4),
    _type(ids.I64, "i64", ids.INT, ids.TYPE, fixed=8),
    _module(ids.FLOAT, "float", ids.TYPES),
    _type(ids.F32, "f32", ids.FLOAT, ids.TYPE, fixed=4),
    _type(ids.F64, "f64", ids.FLOAT, ids.TYPE, fixed=8),
    _type(ids.BOOL, "bool", ids.TYPES, ids.TYPE, fixed=1),
    _type(ids.BYTES, "bytes", ids.TYPES, ids.TYPE),
    _type(ids.STRING, "string", ids.TYPES, ids.BYTES),
    _type(ids.LIST, "list", ids.TYPES, ids.TYPE),
    _type(ids.MAP, "map", ids.TYPES, ids.TYPE),
    _type(ids.CLASS, "class", ids.TYPES, ids.TYPE),
    _type(ids.FUNCTION, "function", ids.TYPES, ids.TYPE),
    _type(ids.NONE, "none", ids.TYPES, ids.TYPE, fixed=0),
    _type(ids.REF, "ref", ids.TYPES, ids.TYPE, fixed=8),
    _type(ids.STRUCT, "struct", ids.TYPES, ids.TYPE),
    _type(ids.METHOD, "method", ids.TYPES, ids.FUNCTION),
    _type(ids.INTRINSIC, "intrinsic", ids.TYPES, ids.TYPE),
    _type(ids.FIELD, "field", ids.TYPES, ids.TYPE, hold=True),
]

# what is not needed to make types: it is created behind the small ids
LATE = [
    _module(ids.IMAGE, "image", ids.RXF),
    _border(ids.CORE),
    _border(ids.ORIGINAL),
    _border(ids.CHANGED),
    _border(ids.STATE),
    _border(ids.REGISTERS),
    _border(ids.INDEX),
    _border(ids.TEMP),
]


def _place(arena: Arena, row: Row, *, forward_type: bool = False, gap: int = 0) -> None:
    made = arena.make(
        forward_type=forward_type,
        gap=gap,
        parent=row.parent,
        type=row.type,
        name=row.name,
        hold=row.hold,
        context=row.context,
        words=row.words or None,
    )
    assert made == row.id, (
        f"{row.name}: the arena gave id {made}, the fill expects {row.id}"
    )
    if row.fixed is not None:
        # before any instance of the type is made: the lengths of the types are data of the root
        arena.set_fixed_length(made, row.fixed)


def fill(arena: Arena) -> None:
    """Place the base types behind the root of an empty arena: ids 0 to 33, and nothing else.

    This is all the bootstrap is. The image and its borders, the native code, and everything
    after them are made by steps of their own that run behind it (`fill_image` is the first).
    """
    for row in EARLY:
        # the bootstrap is circular: the module `types` has the type `module`, which `types` holds
        _place(arena, row, forward_type=True)


# the least room before a border, in bytes: a section that is empty still has room to grow
GAP_FLOOR = 256


def _gap(used: int, percent: int) -> int:
    """The room before a border: its reserve in percent of the used size of the section, at least the floor,
    on the grid of 8."""
    return max(GAP_FLOOR, (used * percent // 100 + 7) // 8 * 8)


def fill_image(arena: Arena, *, reserve: bool = True) -> None:
    """Place the image and its borders behind the base types: they take the next ids, 34 to 40.

    A border ends a section, and the room before it is the reserve of that section: the objects that
    have a weight of the section take it (the band is sorted by weight, see `make`). The room is left
    as a hole in front of each border, unless `reserve` is off.
    """
    section_start = (
        0  # the section that the first border ends: the bootstrap, and the image
    )
    for row in LATE:
        gap = 0
        if reserve and row.type == ids.BORDER:
            _weight, percent = BORDER_WEIGHTS[row.id]
            gap = _gap(arena.frontier - section_start, percent)
            if row.id == ids.ORIGINAL:
                gap = max(gap, ORIGINAL_ROOM)
        _place(arena, row, gap=gap)
        if row.type == ids.BORDER:
            section_start = arena.frontier


# The fields of the base types that have context words: type, name, kind, position, run (None: one word).
FIELDS: list[tuple[int, str, int, int, int | None]] = [
    (ids.TYPE, "count", schema.FIELD_NUMBER, 0, None),
    (ids.TYPE, "bases", schema.FIELD_ID, 1, 0),
    (ids.BORDER, "equipment", schema.FIELD_NUMBER, 0, None),
    (ids.BORDER, "build", schema.FIELD_NUMBER, 1, None),
    (ids.ROOT_TYPE, "limit", schema.FIELD_NUMBER, 0, None),
    (ids.ROOT_TYPE, "frontier", schema.FIELD_NUMBER, 1, None),
    (ids.ROOT_TYPE, "mint", schema.FIELD_NUMBER, 2, None),
    (ids.ROOT_TYPE, "hole_head", schema.FIELD_NUMBER, 3, None),
    (ids.ROOT_TYPE, "hole_count", schema.FIELD_NUMBER, 4, None),
    (ids.ROOT_TYPE, "free_ids", schema.FIELD_ID, 5, None),
    (ids.ROOT_TYPE, "epoch", schema.FIELD_NUMBER, 6, None),
    (ids.ROOT_TYPE, "tight", schema.FIELD_NUMBER, 7, None),
    (ids.ROOT_TYPE, "index", schema.FIELD_NUMBER, 8, None),  # a position, not an id
    (ids.FIELD, "kind", schema.FIELD_NUMBER, 0, None),
    (ids.FIELD, "position", schema.FIELD_NUMBER, 1, None),
    (ids.FIELD, "run", schema.FIELD_NUMBER, 2, None),
]


def fill_schema(arena: Arena, *, sectioned: bool = True) -> None:
    """Place the fields of the base types in the section `original`: the type library describes its own types, and
    stays together with the types. (`sectioned` off, for a band whose borders have no room, leaves them without a
    weight, behind the last border.)

    From here on the arena knows which context words are ids (the bases of a type, the register of the
    free ids), and refuses to release an object that one of them names.
    """
    weight = BORDER_WEIGHTS[ids.ORIGINAL][0] if sectioned else None
    for type_id, name, kind, position, run in FIELDS:
        schema.define(arena, type_id, name, kind, position, run, weight=weight)


def new_arena(
    capacity: int = 1 << 16,
    *,
    image: bool = True,
    with_schema: bool = True,
    reserve: bool = True,
    index: bool = False,
) -> Arena:
    """An arena with the root and the base types; with the image and its borders and with the fields of the
    base types (`fill_schema`) unless told not to. The schema is the default: without it the arena does not
    know which context words are ids and cannot refuse to release an object that a type names. `reserve`
    is the room before the borders (`fill_image`); the tests that count holes leave it out. `index` makes the index of
    the ids (an object in the section `index`: every lookup by id is no longer a walk over the band). A band
    without it works the same and is slower; it can build it at any time (`Arena.build_index`), and the editor
    does when it makes or opens a band."""
    arena = Arena(capacity)
    fill(arena)
    if image:
        fill_image(arena, reserve=reserve)
    if with_schema:
        fill_schema(arena, sectioned=image and reserve)
    if index:
        arena.build_index()
    return arena
