"""What the viewer shows of a band, as plain python objects (no Qt in here).

The band is read through the views of the arena. This module turns it into the things a person looks at:
one row per object in the order of the bytes, the sections that the borders make, the links of an object (its
ring, its type, its fields, the ids its context names), and the spans of the bytes of one object (gate, caps,
words, context, payload, name, padding). The window only draws what comes out of here.
"""

from __future__ import annotations

import enum
from dataclasses import dataclass, field
from typing import Any

from .. import ids, schema
from ..arena import Arena, Object
from ..object import ObjectError
from ..stable import stable

WORDS_PER_LINE = (
    8  # the bytes of an object are shown 16 to a line; the grid of the format is 8
)


class Kind(enum.Enum):
    """What an object is, for the colour of its row."""

    ROOT = "root"
    MODULE = "module"
    TYPE = "type"
    FIELD = "field"
    BORDER = "border"
    INTRINSIC = "intrinsic"
    REGISTER = "register"
    INDEX = "index"
    OBJECT = "object"
    HOLE = "hole"
    RESERVE = (
        "reserve"  # a hole that stands in front of a border: the room of a section
    )


@dataclass(frozen=True)
class Row:
    """One object of the band, or one hole."""

    at: int
    size: int
    id: int | None
    name: str
    kind: Kind
    type_id: int | None
    type_name: str
    parent: int | None
    weight: int | None
    section: int
    locked: bool = (
        False  # bit 6 of the gate: somebody holds the object (or died holding it)
    )


@dataclass(frozen=True)
class Section:
    """The part of the band that a border ends (or the open part behind the last border)."""

    index: int
    border: int | None  # the id of the border that ends it, None for the open section
    name: str
    weight: int | None
    start: int
    end: int
    objects: int
    used: int  # the bytes of live objects
    room: int  # the bytes of holes: the reserve, and what releases left


@dataclass(frozen=True)
class Link:
    """A thing that an object points at or is pointed at by."""

    label: str  # "parent", "child", "type", "base", "field", ...
    target: int  # an id
    text: str  # the name to show
    note: str = ""


@dataclass(frozen=True)
class ContextWord:
    """One context word of an object: its place, the name its type gives it, the value, and the object it is
    an id of (when the schema says it is an id and there is such an object)."""

    index: int
    name: str
    value: int
    is_id: bool
    target: int | None


@dataclass(frozen=True)
class Span:
    """A run of the bytes of one object, with what it is."""

    start: int  # from the first byte of the object
    end: int
    part: str  # gate, caps, prefix, weight, word, context, payload, name, padding
    label: str = ""
    value: int | None = None  # the number a word or a context word holds
    index: int | None = (
        None  # which caps byte (1 to 5) or which extension byte (1 for the first) a run is
    )


@dataclass
class Band:
    """A band as the viewer sees it. `refresh` reads it again after anything changed."""

    arena: Arena
    rows: list[Row] = field(default_factory=list)
    sections: list[Section] = field(default_factory=list)
    by_id: dict[int, Row] = field(default_factory=dict)
    name_counts: dict[str, int] = field(default_factory=dict)

    def __post_init__(self) -> None:
        self.refresh()

    # ---- the rows ------------------------------------------------------------------------

    def refresh(self) -> None:
        """Read the band: every object in the order of the bytes, and the sections the borders make. A band that
        somebody else writes meanwhile is read again until it held still (`stable`)."""
        stable(self.arena, self._read)

    def _read(self) -> None:
        arena = self.arena
        views = arena.objects()
        names: dict[int, str] = {}
        types: dict[int, int | None] = {}
        bases: dict[int, list[int]] = {}
        for view in views:
            if view.id is None:
                continue
            names[view.id] = (view.name or b"").decode(errors="replace")
            types[view.id] = view.type
            if view.type == ids.TYPE or view.id == ids.TYPE:
                context = view.context or [0]
                bases[view.id] = list(context[1 : 1 + context[0]])
        register = self._register_id()
        index_at = self._index_at()
        is_border = [view.id is not None and view.type == ids.BORDER for view in views]
        rows: list[Row] = []
        section = 0
        for index, view in enumerate(views):
            row_section = section
            if is_border[index]:
                section += 1
            weight = view.word("alloc_weight") if view.id is not None else None
            if view.id == 0:
                weight = None
            rows.append(
                Row(
                    at=view.at,
                    size=view.size,
                    id=view.id,
                    name=names.get(view.id, "") if view.id is not None else "",
                    kind=self._kind(
                        view,
                        register,
                        index_at,
                        bases,
                        index + 1 < len(views) and is_border[index + 1],
                    ),
                    type_id=view.type if view.id is not None else None,
                    type_name=names.get(view.type, "") if view.type is not None else "",
                    parent=view.word("ring_parent") if view.id is not None else None,
                    weight=weight,
                    section=row_section,
                    locked=bool(view.gate & 0x40),
                )
            )
        self.rows = rows
        self.by_id = {row.id: row for row in rows if row.id is not None}
        self.name_counts = {}
        for row in rows:
            if row.id is not None and row.name:
                self.name_counts[row.name] = self.name_counts.get(row.name, 0) + 1
        self.sections = self._sections()

    def _index_at(self) -> int | None:
        """Where the index of the ids stands (the world says a position), None when the band has none."""
        root = self.arena.object(0)
        if root is None or not root.context or len(root.context) < 9:
            return None
        return root.context[8] or None

    def _register_id(self) -> int | None:
        root = self.arena.object(0)
        if root is None or not root.context or len(root.context) < 6:
            return None
        return root.context[5] or None

    @staticmethod
    def _kind(
        view: Object,
        register: int | None,
        index_at: int | None,
        bases: dict[int, list[int]],
        before_border: bool,
    ) -> Kind:
        if view.id is None:
            return Kind.RESERVE if before_border else Kind.HOLE
        if view.id == 0:
            return Kind.ROOT
        if view.id == register:
            return Kind.REGISTER
        if view.at == index_at:
            return Kind.INDEX
        kind = view.type
        if kind == ids.FIELD:
            return Kind.FIELD
        if kind == ids.BORDER:
            return Kind.BORDER
        if kind == ids.MODULE:
            return Kind.MODULE
        if kind == ids.TYPE or view.id == ids.TYPE:
            return Kind.TYPE
        seen: set[int] = set()
        pending = [kind] if kind is not None else []
        while pending:
            current = pending.pop()
            if current in seen:
                continue
            seen.add(current)
            if current == ids.INTRINSIC:
                return Kind.INTRINSIC
            pending.extend(bases.get(current, []))
        return Kind.OBJECT

    def _sections(self) -> list[Section]:
        """One section per border (it ends there) and the open one behind the last border."""
        out: list[Section] = []
        start = self.rows[0].size if self.rows else 0  # the root is in no section
        members: list[Row] = []

        def close(border: Row | None, end: int) -> None:
            live = [row for row in members if row.id is not None]
            out.append(
                Section(
                    index=len(out),
                    border=border.id if border else None,
                    name=border.name if border else "open",
                    weight=border.weight if border else None,
                    start=start,
                    end=end,
                    objects=len(live),
                    used=sum(row.size for row in live),
                    room=sum(row.size for row in members if row.id is None),
                )
            )

        for row in self.rows[1:]:
            if row.kind is Kind.BORDER:
                close(row, row.at)
                start = row.at + row.size
                members = []
            else:
                members.append(row)
        close(None, self.arena.frontier)
        return out

    # ---- one object -----------------------------------------------------------------------

    def row_at(self, at: int) -> Row | None:
        """The row whose bytes cover a position."""
        low, high = 0, len(self.rows)
        while low < high:
            middle = (low + high) // 2
            row = self.rows[middle]
            if at < row.at:
                high = middle
            elif at >= row.at + row.size:
                low = middle + 1
            else:
                return row
        return None

    def view(self, id: int) -> Object | None:
        return self.arena.object(id)

    def title(self, id: int) -> str:
        """`name (id)`, or just the id for an object without a name."""
        row = self.by_id.get(id)
        if row is None:
            return f"#{id}"
        return f"{row.name or '·'} ({id})"

    def path(self, id: int) -> str:
        """The names from the root down to an object: `pymergetic.rxf.types.uint.u8`, the way a python module is written."""
        parts: list[str] = []
        seen: set[int] = set()
        current: int | None = id
        while current is not None and current != 0 and current not in seen:
            seen.add(current)
            row = self.by_id.get(current)
            if row is None:
                break
            parts.append(row.name or f"#{current}")
            current = row.parent
        return ".".join(reversed(parts))

    def ancestors(self, id: int) -> list[int]:
        """The ids from the first object under the root down to the object itself: the way the path names."""
        chain: list[int] = []
        seen: set[int] = set()
        current: int | None = id
        while current is not None and current != 0 and current not in seen:
            seen.add(current)
            row = self.by_id.get(current)
            if row is None:
                break
            chain.append(current)
            current = row.parent
        return list(reversed(chain))

    def is_unique(self, id: int) -> bool:
        """Does no other object have this name (a path or an id is needed to tell the others apart)."""
        row = self.by_id.get(id)
        return row is None or not row.name or self.name_counts.get(row.name, 0) <= 1

    def label(self, id: int) -> str:
        """`name #id`, and where it hangs (`in image`) when the name is not the only one of its kind."""
        row = self.by_id.get(id)
        if row is None:
            return f"#{id}"
        text = f"{row.name or '·'} #{id}"
        if (
            not self.is_unique(id)
            and row.parent is not None
            and row.parent in self.by_id
        ):
            text += f"  in {self.by_id[row.parent].name or '·'} #{row.parent}"
        return text

    def siblings(self, id: int) -> list[int]:
        """The children of the parent of an object, in the order of the ring (the object is one of them)."""
        row = self.by_id.get(id)
        if row is None or row.parent is None:
            return [id] if id in self.by_id else []
        return self.arena.children(row.parent)

    def hangs_under_above(self, index: int) -> bool:
        """Does the line at an index hang under the lines above it (holes do not count as lines)?"""
        row = self.rows[index]
        before = index - 1
        while before >= 0 and self.rows[before].id is None:
            before -= 1
        return self.parent_in_view(self.rows[before] if before >= 0 else None, row)

    def parent_in_view(self, previous: Row | None, row: Row) -> bool:
        """Is the parent of an object the line above or one of the lines it hangs under (so that the position in the
        roll says where it hangs)? A line whose parent stands elsewhere in the band is not."""
        if row.id is None or row.parent is None:
            return True
        current = previous
        steps = 0
        while current is not None and steps < 32:
            if current.id == row.parent:
                return True
            current = (
                self.by_id.get(current.parent) if current.parent is not None else None
            )
            steps += 1
        return False

    def context_named(self, id: int) -> dict[str, int | list[int]]:
        """The context words by the names their type gives them; none for an object whose type says nothing."""
        view = self.arena.object(id)
        if view is None or view.type is None:
            return {}
        try:
            return schema.context_of(self.arena, view)
        except ObjectError:  # a damaged context is shown as it is, not named
            return {}

    def links(self, id: int, *, limit: int = 40) -> list[Link]:
        """What an object points at and what points at it: ring, circle, type, bases, fields, named ids."""
        row = self.by_id.get(id)
        view = self.arena.object(id)
        if row is None or view is None:
            return []
        out: list[Link] = []

        def add(label: str, target: int | None, note: str = "") -> None:
            if target is not None and target in self.by_id:
                out.append(Link(label, target, self.title(target), note))

        add("parent", row.parent)
        add("type", row.type_id)
        children = self._children(view)
        for child in children[:limit]:
            add("child", child)
        if len(children) > limit:
            out.append(
                Link("child", children[limit], f"… {len(children) - limit} more")
            )
        add("previous id", view.word("identity_prev"), "the circle of the ids")
        add("next id", view.word("identity_next"), "the circle of the ids")
        add("previous", view.word("ring_prev"), "in the ring of the parent")
        add("next", view.word("ring_next"), "in the ring of the parent")
        if row.kind is Kind.TYPE:
            for base in self._bases(view):
                add("base", base)
            derived = [
                other.id
                for other in self.rows
                if other.kind is Kind.TYPE
                and other.id is not None
                and id in self._bases_of(other.id)
            ]
            for other in derived[:limit]:
                add("derived", other)
            instances = [other.id for other in self.rows if other.type_id == id]
            for other in instances[:limit]:
                if other is not None:
                    add("instance", other)
        if row.kind is Kind.FIELD and row.parent is not None:
            add("describes", row.parent, "its instances have this field")
        named = self.context_named(id)
        for name, value in named.items():
            for target in value if isinstance(value, list) else [value]:
                if name != "bases" and self._is_id_field(row.type_id, name):
                    add(f"word {name}", target)
        if row.section is not None and row.section < len(self.sections):
            section = self.sections[row.section]
            if section.border is not None and section.border != id:
                add("section ends at", section.border, f"weight {section.weight}")
        return out

    def context_words(self, id: int) -> list[ContextWord]:
        """The context of an object word by word, with the names and the ids that its schema tells."""
        view = self.arena.object(id)
        if view is None or not view.context:
            return []
        words = view.context
        names: dict[int, tuple[str, bool]] = {}
        if view.type is not None:
            try:
                fields = schema.fields(self.arena, view.type)
            except ObjectError:
                fields = []
            for item in fields:
                is_id = item.kind == schema.FIELD_ID
                if item.run is None:
                    names[item.position] = (item.name, is_id)
                    continue
                count = words[item.run] if item.run < len(words) else 0
                for k in range(count):
                    names[item.position + k] = (f"{item.name}[{k}]", is_id)
        out: list[ContextWord] = []
        for index, value in enumerate(words):
            name, is_id = names.get(index, ("", False))
            target = value if is_id and value in self.by_id else None
            out.append(ContextWord(index, name, value, is_id, target))
        return out

    def child_count(self, id: int) -> int:
        """How many children an object holds (0 for an object that holds none)."""
        view = self.arena.object(id)
        count = view.word("hold_count") if view is not None else None
        return count or 0

    def _children(self, view: Object) -> list[int]:
        if view.id is None or view.word("hold_head") is None:
            return []
        return self.arena.children(view.id)

    def _bases(self, view: Object) -> list[int]:
        context = view.context or [0]
        return list(context[1 : 1 + context[0]])

    def _bases_of(self, id: int) -> list[int]:
        view = self.arena.object(id)
        return self._bases(view) if view is not None else []

    def _is_id_field(self, type_id: int | None, name: str) -> bool:
        if type_id is None:
            return False
        return any(
            f.name == name and f.kind == schema.FIELD_ID
            for f in schema.fields(self.arena, type_id)
        )

    # ---- the bytes ---------------------------------------------------------------------------

    def spans(self, at: int) -> list[Span]:
        """The runs of the bytes of the object at a position, from its first byte to its padding."""
        view = self.arena.at(at)
        info: dict[str, Any] = view.describe()
        size: int = info["size"]
        offsets: dict[str, int] = info["offsets"]
        caps: bytes = info["caps"]
        out: list[Span] = [Span(0, 1, "gate", "gate")]
        # the caps bytes the gate names, and behind them the chain of extension bytes (bit 7 of the gate)
        main = (info["gate"] & 0x3F).bit_count()
        named = [
            n for n in range(1, 6) if info["gate"] >> n & 1
        ]  # gate bit n names caps byte n
        for pos, n in enumerate(named, start=1):
            out.append(Span(pos, pos + 1, "caps", f"caps byte {n}", index=n))
        for pos in range(main, len(caps)):
            out.append(
                Span(
                    pos,
                    pos + 1,
                    "ext",
                    f"extension byte {pos - main + 1}",
                    index=pos - main + 1,
                )
            )
        end = len(caps)
        starts: list[int] = []
        # the weight is a byte of the prefix, behind the length of the payload, and no word
        words: dict[str, int] = {
            role: value
            for role, value in info["words"].items()
            if role != "alloc_weight"
        }
        weight_at: int | None = offsets.get("weight")
        weight: int | None = info["words"].get("alloc_weight")
        if words:
            starts.append(offsets["words"])
        context: list[int] | None = info["context"]
        if context is not None:
            starts.append(offsets["context"])
        payload: bytes | None = info["payload"]
        if payload is not None:
            starts.append(offsets["payload"])
        name: bytes | None = info["name"]
        if name is not None:
            starts.append(offsets["name"])
        first = min(starts) if starts else size
        if weight_at is not None and weight is not None:
            if weight_at > end:
                out.append(Span(end, weight_at, "prefix", "type and lengths"))
            out.append(Span(weight_at, weight_at + 1, "weight", "alloc_weight", weight))
            end = weight_at + 1
        if first > end:
            out.append(Span(end, first, "prefix", "type and lengths"))
        end = first
        for index, (role, value) in enumerate(words.items()):
            start = offsets["words"] + 8 * index
            out.append(Span(start, start + 8, "word", role, value))
            end = start + 8
        if context is not None:
            for index, value in enumerate(context):
                start = offsets["context"] + 8 * index
                out.append(Span(start, start + 8, "context", f"context {index}", value))
                end = start + 8
            if not context:
                end = max(end, offsets["context"])
        if payload is not None:
            start = offsets["payload"]
            if start > end:
                out.append(Span(end, start, "prefix", "type and lengths"))
            out.append(Span(start, start + len(payload), "payload", "payload"))
            end = start + len(payload)
        if name is not None:
            start = offsets["name"]
            if start > end:
                out.append(Span(end, start, "prefix", "type and lengths"))
            out.append(Span(start, start + len(name), "name", "name"))
            end = start + len(name)
        if end < size:
            out.append(Span(end, size, "padding", "padding"))
        return [span for span in out if span.end > span.start]

    def bytes_of(self, at: int, size: int) -> bytes:
        """The bytes of one object (a copy)."""
        return self.arena.read(at, size)
