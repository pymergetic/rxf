"""The other ways to look at a band: the tree of modules, the type library, the sections, the holes and ids,
the native code and the laws. Each tab reads a `Band` and says where to go with `jump` (an id) or `jump_at`."""

from __future__ import annotations

import re

from PySide6.QtCore import Qt, Signal
from PySide6.QtGui import QBrush, QColor
from PySide6.QtWidgets import (
    QAbstractItemView,
    QFrame,
    QHBoxLayout,
    QHeaderView,
    QLabel,
    QProgressBar,
    QPushButton,
    QSplitter,
    QTableWidget,
    QTableWidgetItem,
    QTreeWidget,
    QTreeWidgetItem,
    QVBoxLayout,
    QWidget,
)

from .. import analyst, native, schema
from . import theme
from .model import Band, Kind, Row
from .roll import note_of

OPENED_ROLE = (
    Qt.ItemDataRole.UserRole + 1
)  # False while the children of an item are not read yet
LIMIT = 60  # how many objects a tree item lists before it says "… more"


class BandTab(QWidget):
    """A tab that shows some structure of the band."""

    jump = Signal(int)
    jump_at = Signal(int)
    selected = Signal(int)  # an object was picked in this view: the others follow it
    selected_at = Signal(
        int
    )  # a place was picked (a hole, a section): the line that starts there
    following = False  # True while the view is being moved by the others (it must not answer that as a pick)

    def reload(self, band: Band) -> None:
        raise NotImplementedError

    def forget(self) -> None:
        """Let go of the band that was shown (a mapped band is not closed while a tab holds it)."""

    def follow(self, band: Band, row: Row | None) -> None:
        """Show where the selected object is in this view: select it, open the way to it. Nothing if it is not
        listed here."""
        self.following = True
        try:
            self.show_current(band, row)
        finally:
            self.following = False

    def show_current(self, band: Band, row: Row | None) -> None:
        """What `follow` does in a view (the views override this)."""

    def picked(
        self, item: QTreeWidgetItem | None, _previous: QTreeWidgetItem | None = None
    ) -> None:
        """The item that a person selected in a tree: say which object it is (unless a move of the view caused it)."""
        if self.following or item is None:
            return
        target = item.data(0, Qt.ItemDataRole.UserRole)
        if isinstance(target, int):
            self.selected.emit(target)


def _tree() -> QTreeWidget:
    tree = QTreeWidget()
    tree.setHeaderHidden(True)
    tree.setUniformRowHeights(True)
    tree.setFrameShape(QFrame.Shape.NoFrame)
    tree.setFont(theme.mono(10))
    return tree


def _table(headers: list[str]) -> QTableWidget:
    table = QTableWidget(0, len(headers))
    table.setHorizontalHeaderLabels(headers)
    table.verticalHeader().setVisible(False)
    table.verticalHeader().setDefaultSectionSize(24)
    table.setEditTriggers(QAbstractItemView.EditTrigger.NoEditTriggers)
    table.setSelectionBehavior(QAbstractItemView.SelectionBehavior.SelectRows)
    table.setShowGrid(False)
    table.setFont(theme.mono(10))
    table.setFrameShape(QFrame.Shape.NoFrame)
    table.horizontalHeader().setStretchLastSection(True)
    table.horizontalHeader().setSectionResizeMode(
        QHeaderView.ResizeMode.ResizeToContents
    )
    return table


def _item(
    text: str, colour: QColor | None = None, target: int | None = None
) -> QTreeWidgetItem:
    item = QTreeWidgetItem([text])
    if colour is not None:
        item.setForeground(0, QBrush(colour))
    if target is not None:
        item.setData(0, Qt.ItemDataRole.UserRole, target)
    return item


def _cell(
    table: QTableWidget,
    row: int,
    column: int,
    text: str,
    colour: QColor = theme.TEXT,
    target: int | None = None,
) -> None:
    item = QTableWidgetItem(text)
    item.setForeground(QBrush(colour))
    if target is not None:
        item.setData(Qt.ItemDataRole.UserRole, target)
    table.setItem(row, column, item)


class ModuleTab(BandTab):
    """The tree of rings: root, modules, types, and what hangs under them. Children are read when opened."""

    def __init__(self, parent: QWidget | None = None) -> None:
        super().__init__(parent)
        self.band: Band | None = None
        self.tree = _tree()
        layout = QVBoxLayout(self)
        layout.setContentsMargins(0, 0, 0, 0)
        layout.addWidget(self.tree)
        self.tree.itemExpanded.connect(self._expand)
        self.tree.itemDoubleClicked.connect(self._open)
        self.tree.currentItemChanged.connect(self.picked)

    def reload(self, band: Band) -> None:
        self.band = band
        self.tree.clear()
        root = self._node(0)
        if root is None:
            return
        self.tree.addTopLevelItem(root)
        item: QTreeWidgetItem | None = root
        for _ in range(3):  # the root, pymergetic and rxf are open
            if item is None or item.childCount() == 0:
                break
            self._expand(item)
            item.setExpanded(True)
            item = item.child(0)

    def forget(self) -> None:
        self.band = None
        self.tree.clear()

    def show_current(self, band: Band, row: Row | None) -> None:
        """Open the way down to the object and select it: the tree is the order of the rings."""
        self.tree.clearSelection()
        if (
            row is None
            or row.id is None
            or self.band is None
            or self.tree.topLevelItemCount() == 0
        ):
            return
        current = self.tree.topLevelItem(0)
        for id in [0, *band.ancestors(row.id)]:
            if current is None:
                return
            if current.data(0, Qt.ItemDataRole.UserRole) != id:
                current = self._child_with(current, id)
                if current is None:
                    return  # it is not listed (the item lists a limited number of children)
            self._expand(current)
        if current is not None:
            self.tree.setCurrentItem(current)
            self.tree.scrollToItem(current)

    def _child_with(self, item: QTreeWidgetItem, id: int) -> QTreeWidgetItem | None:
        self._expand(item)
        for index in range(item.childCount()):
            child = item.child(index)
            if child is not None and child.data(0, Qt.ItemDataRole.UserRole) == id:
                item.setExpanded(True)
                return child
        return None

    def _node(self, id: int) -> QTreeWidgetItem | None:
        assert self.band is not None
        row = self.band.by_id.get(id)
        if row is None:
            return None
        count = self.band.child_count(id)
        # the same mark as everywhere: name, #id, @position; then what it is
        text = f"{row.name or '(root)'}   #{id}  @{row.at}   {note_of(row)}"
        if count:
            text += f"   ({count})"
        item = _item(text, theme.KIND_COLOUR[row.kind], id)
        if count:
            item.addChild(QTreeWidgetItem(["…"]))
            item.setData(0, OPENED_ROLE, False)
        return item

    def _expand(self, item: QTreeWidgetItem) -> None:
        if self.band is None or item.data(0, OPENED_ROLE) is not False:
            return
        item.setData(0, OPENED_ROLE, True)
        item.takeChildren()
        children = self.band.arena.children(item.data(0, Qt.ItemDataRole.UserRole))
        for child in children[: LIMIT * 5]:
            node = self._node(child)
            if node is not None:
                item.addChild(node)
        if len(children) > LIMIT * 5:
            item.addChild(QTreeWidgetItem([f"… {len(children) - LIMIT * 5} more"]))

    def _open(self, item: QTreeWidgetItem, _column: int) -> None:
        target = item.data(0, Qt.ItemDataRole.UserRole)
        if isinstance(target, int):
            self.jump.emit(target)


class TypesTab(BandTab):
    """The type library: the types by their bases, each with its fields and its instances."""

    def __init__(self, parent: QWidget | None = None) -> None:
        super().__init__(parent)
        self.tree = _tree()
        self._items: dict[
            int, QTreeWidgetItem
        ] = {}  # the item of every type and instance that is listed
        layout = QVBoxLayout(self)
        layout.setContentsMargins(0, 0, 0, 0)
        layout.addWidget(self.tree)
        self.tree.itemDoubleClicked.connect(self._open)
        self.tree.currentItemChanged.connect(self.picked)

    def forget(self) -> None:
        self._items = {}
        self.tree.clear()

    def show_current(self, band: Band, row: Row | None) -> None:
        """Select the object where it is listed, or the type it is an instance of."""
        self.tree.clearSelection()
        if row is None or row.id is None:
            return
        item = self._items.get(row.id)
        if item is None and row.type_id is not None:
            item = self._items.get(row.type_id)
        if item is None:
            return
        parent = item.parent()
        while parent is not None:
            parent.setExpanded(True)
            parent = parent.parent()
        self.tree.setCurrentItem(item)
        self.tree.scrollToItem(item)

    def reload(self, band: Band) -> None:
        self.tree.clear()
        self._items = {}
        types = [
            row for row in band.rows if row.kind is Kind.TYPE and row.id is not None
        ]
        bases: dict[int, list[int]] = {}
        for row in types:
            assert row.id is not None
            view = band.arena.object(row.id)
            context = (view.context if view else None) or [0]
            bases[row.id] = list(context[1 : 1 + context[0]])
        derived: dict[int, list[int]] = {}
        for id, own in bases.items():
            for base in own:
                derived.setdefault(base, []).append(id)
        instances: dict[int, list[int]] = {}
        for row in band.rows:
            if row.id is not None and row.type_id is not None:
                instances.setdefault(row.type_id, []).append(row.id)
        for row in types:
            assert row.id is not None
            if not bases[row.id]:
                self.tree.addTopLevelItem(
                    self._type(band, row.id, derived, instances, set())
                )
        self.tree.expandToDepth(1)

    def _type(
        self,
        band: Band,
        id: int,
        derived: dict[int, list[int]],
        instances: dict[int, list[int]],
        seen: set[int],
    ) -> QTreeWidgetItem:
        row = band.by_id[id]
        count = len(instances.get(id, []))
        item = _item(
            f"{row.name}   #{id}  @{row.at}   {count} instance(s)",
            theme.KIND_COLOUR[Kind.TYPE],
            id,
        )
        self._items.setdefault(id, item)
        if id in seen:
            return item
        for field in schema.fields(band.arena, id):
            kind = "id" if field.kind == schema.FIELD_ID else "number"
            run = f" × word {field.run}" if field.run is not None else ""
            item.addChild(
                _item(
                    f"field {field.name}: {kind} at {field.position}{run}",
                    theme.KIND_COLOUR[Kind.FIELD],
                )
            )
        for other in derived.get(id, []):
            item.addChild(self._type(band, other, derived, instances, seen | {id}))
        shown = [
            i
            for i in instances.get(id, [])
            if band.by_id[i].kind not in (Kind.TYPE, Kind.FIELD)
        ]
        for other in shown[:LIMIT]:
            target = band.by_id[other]
            child = _item(
                f"{target.name or '·'}   #{other}  @{target.at}",
                theme.KIND_COLOUR[target.kind],
                other,
            )
            self._items.setdefault(other, child)
            item.addChild(child)
        if len(shown) > LIMIT:
            item.addChild(_item(f"… {len(shown) - LIMIT} more"))
        return item

    def _open(self, item: QTreeWidgetItem, _column: int) -> None:
        target = item.data(0, Qt.ItemDataRole.UserRole)
        if isinstance(target, int):
            self.jump.emit(target)


class SectionsTab(BandTab):
    """The borders and the sections between them: how full each one is, and the room that is left."""

    def __init__(self, parent: QWidget | None = None) -> None:
        super().__init__(parent)
        self.table = _table(
            ["section", "weight", "from", "to", "objects", "used", "room", "fill"]
        )
        layout = QVBoxLayout(self)
        layout.setContentsMargins(0, 0, 0, 0)
        layout.addWidget(self.table)
        self.table.cellDoubleClicked.connect(self._open)
        self.table.cellClicked.connect(self._pick)

    def show_current(self, band: Band, row: Row | None) -> None:
        """Select the section the selected object stands in (a border: the section it ends)."""
        self.table.clearSelection()
        if row is None or row.kind is Kind.ROOT or row.section >= self.table.rowCount():
            return
        self.table.selectRow(row.section)

    def reload(self, band: Band) -> None:
        self.table.setRowCount(len(band.sections))
        for index, section in enumerate(band.sections):
            colour = theme.KIND_COLOUR[Kind.BORDER if section.border else Kind.OBJECT]
            span = max(1, section.end - section.start)
            _cell(self.table, index, 0, f"{section.name}", colour, section.border)
            first = self.table.item(index, 0)
            if first is not None:
                first.setData(OPENED_ROLE, section.start)
            _cell(
                self.table,
                index,
                1,
                "" if section.weight is None else str(section.weight),
            )
            _cell(self.table, index, 2, str(section.start), theme.MUTED)
            _cell(self.table, index, 3, str(section.end), theme.MUTED)
            _cell(self.table, index, 4, str(section.objects))
            _cell(self.table, index, 5, f"{section.used} B")
            _cell(
                self.table,
                index,
                6,
                f"{section.room} B",
                theme.KIND_COLOUR[Kind.RESERVE],
            )
            bar = QProgressBar()
            bar.setRange(0, span)
            bar.setValue(min(span, section.used))
            bar.setFormat(f"{100 * section.used // span}% of {span} B")
            bar.setTextVisible(True)
            bar.setStyleSheet(
                "QProgressBar { border: 1px solid #3b4048; border-radius: 3px; text-align: center; color: #e6e6e6; }"
                f"QProgressBar::chunk {{ background: {colour.darker(160).name()}; }}"
            )
            self.table.setCellWidget(index, 7, bar)
        self.table.resizeColumnToContents(7)

    def _pick(self, row: int, _column: int) -> None:
        """A click on a section: the border that ends it is the object, an open section starts at its first line."""
        item = self.table.item(row, 0)
        if item is None:
            return
        target = item.data(Qt.ItemDataRole.UserRole)
        if isinstance(target, int):
            self.selected.emit(target)
        else:
            self.selected_at.emit(int(item.data(OPENED_ROLE)))

    def _open(self, row: int, _column: int) -> None:
        item = self.table.item(row, 0)
        if item is None:
            return
        target = item.data(Qt.ItemDataRole.UserRole)
        if isinstance(target, int):
            self.jump.emit(target)
        else:
            self.jump_at.emit(int(item.data(OPENED_ROLE)))


class HolesTab(BandTab):
    """The holes of the band, the ranges of free ids, and what the root says about both."""

    def __init__(self, parent: QWidget | None = None) -> None:
        super().__init__(parent)
        self.world = QLabel("")
        self.world.setFont(theme.mono(10))
        self.world.setTextFormat(Qt.TextFormat.RichText)
        self.holes = _table(["at", "size", "what"])
        self.ranges = _table(["first id", "number", "last id"])
        split = QSplitter(Qt.Orientation.Horizontal)
        for title, table in (("Holes", self.holes), ("Free ids", self.ranges)):
            box = QWidget()
            inner = QVBoxLayout(box)
            inner.setContentsMargins(0, 0, 0, 0)
            heading = QLabel(title)
            heading.setStyleSheet("color: #7f848e; font-weight: bold; padding: 4px;")
            inner.addWidget(heading)
            inner.addWidget(table)
            split.addWidget(box)
        layout = QVBoxLayout(self)
        layout.setContentsMargins(0, 0, 0, 0)
        layout.addWidget(self.world)
        layout.addWidget(split, 1)
        self.holes.cellDoubleClicked.connect(self._open_hole)
        self.holes.cellClicked.connect(self._pick_hole)

    def show_current(self, band: Band, row: Row | None) -> None:
        """Select the hole that is selected (the roll can select one); nothing for an object."""
        self.holes.clearSelection()
        if row is None or row.id is not None:
            return
        for index in range(self.holes.rowCount()):
            item = self.holes.item(index, 0)
            if item is not None and item.text() == str(row.at):
                self.holes.selectRow(index)
                return

    def _pick_hole(self, row: int, _column: int) -> None:
        item = self.holes.item(row, 0)
        if item is not None:
            self.selected_at.emit(int(item.text()))

    def _open_hole(self, row: int, _column: int) -> None:
        item = self.holes.item(row, 0)
        if item is not None:
            self.jump_at.emit(int(item.text()))

    def reload(self, band: Band) -> None:
        arena = band.arena
        rooms = [row for row in band.rows if row.kind in (Kind.HOLE, Kind.RESERVE)]
        self.holes.setRowCount(len(rooms))
        for index, row in enumerate(rooms):
            what = (
                "reserve of a section" if row.kind is Kind.RESERVE else "released room"
            )
            _cell(self.holes, index, 0, str(row.at), theme.MUTED)
            _cell(self.holes, index, 1, f"{row.size} B")
            _cell(self.holes, index, 2, what, theme.KIND_COLOUR[row.kind])
        free = arena.free_ids
        self.ranges.setRowCount(len(free))
        for index, (start, number) in enumerate(free):
            _cell(self.ranges, index, 0, str(start))
            _cell(self.ranges, index, 1, str(number))
            _cell(self.ranges, index, 2, str(start + number - 1), theme.MUTED)
        register = next((row for row in band.rows if row.kind is Kind.REGISTER), None)
        self.world.setText(
            f"limit <b>{arena.limit}</b> · frontier <b>{arena.frontier}</b> · mint <b>{arena.mint}</b> · "
            f"holes <b>{arena.hole_count}</b> (lowest at <b>{arena.hole_head}</b>) · "
            f"register of the free ids: <b>{'#' + str(register.id) if register else 'none yet'}</b> · "
            f"index of the ids: <b>{'at ' + str(arena.index_at) if arena.index_at else 'none'}</b> · "
            f"tight from weight: <b>{arena.tight or 'none'}</b>"
        )


class NativeTab(BandTab):
    """The machine code in the band: the machines, and the intrinsics of each."""

    def __init__(self, parent: QWidget | None = None) -> None:
        super().__init__(parent)
        self.note = QLabel("")
        self.note.setTextFormat(Qt.TextFormat.RichText)
        self.tree = _tree()
        layout = QVBoxLayout(self)
        layout.setContentsMargins(0, 0, 0, 0)
        layout.addWidget(self.note)
        layout.addWidget(self.tree, 1)
        self._items: dict[int, QTreeWidgetItem] = {}
        self.tree.itemDoubleClicked.connect(self._open)
        self.tree.currentItemChanged.connect(self.picked)

    def forget(self) -> None:
        self._items = {}
        self.tree.clear()

    def show_current(self, band: Band, row: Row | None) -> None:
        """Select the intrinsic that is selected."""
        self.tree.clearSelection()
        item = (
            self._items.get(row.id) if row is not None and row.id is not None else None
        )
        if item is not None:
            self.tree.setCurrentItem(item)
            self.tree.scrollToItem(item)

    def reload(self, band: Band) -> None:
        self.tree.clear()
        self._items = {}
        functions = [
            row
            for row in band.rows
            if row.kind is Kind.INTRINSIC and row.id is not None
        ]
        by_machine: dict[str, list[int]] = {}
        for row in functions:
            assert row.id is not None
            holder = band.by_id.get(row.parent) if row.parent is not None else None
            by_machine.setdefault(holder.name if holder else "?", []).append(row.id)
        for machine, members in by_machine.items():
            can = native.can_run(machine)
            top = _item(
                f"{machine}   {len(members)} intrinsic(s)   {'runs on this host' if can else 'carried, not run here'}",
                theme.KIND_COLOUR[Kind.INTRINSIC],
            )
            for id in members:
                row = band.by_id[id]
                signature = native.ABI.get(row.name)
                text = f"{row.name}   {row.size} B object"
                if signature is not None:
                    restype, args = signature
                    text += f"   ({len(args)} args → {getattr(restype, '__name__', 'void')})"
                child = _item(text, theme.KIND_COLOUR[Kind.INTRINSIC], id)
                self._items[id] = child
                top.addChild(child)
            self.tree.addTopLevelItem(top)
            top.setExpanded(True)
        self.note.setText(
            "<span style='color:#7f848e'>Intrinsics are objects whose type has <b>intrinsic</b> as a base; "
            "their payload is machine code.</span>"
            if functions
            else "<span style='color:#7f848e'>This band has no native code.</span>"
        )

    def _open(self, item: QTreeWidgetItem, _column: int) -> None:
        target = item.data(0, Qt.ItemDataRole.UserRole)
        if isinstance(target, int):
            self.jump.emit(target)


class LawsTab(BandTab):
    """The laws of the band, checked by the analyst; a finding that names an id or a position can be followed."""

    def __init__(self, parent: QWidget | None = None) -> None:
        super().__init__(parent)
        self.band: Band | None = None
        self.summary = QLabel("")
        self.summary.setTextFormat(Qt.TextFormat.RichText)
        self.table = _table(["law", "finding"])
        button = QPushButton("Check again")
        button.clicked.connect(lambda: self.band is not None and self.reload(self.band))
        head = QHBoxLayout()
        head.addWidget(self.summary, 1)
        head.addWidget(button)
        layout = QVBoxLayout(self)
        layout.setContentsMargins(6, 6, 6, 6)
        layout.addLayout(head)
        layout.addWidget(self.table, 1)
        self.table.cellDoubleClicked.connect(self._open)
        self.table.cellClicked.connect(self._pick)

    def forget(self) -> None:
        self.band = None
        self.table.setRowCount(0)

    def reload(self, band: Band) -> None:
        self.band = band
        findings = analyst.check(band.arena)
        self.table.setRowCount(len(findings))
        for index, finding in enumerate(findings):
            _cell(self.table, index, 0, finding.law, theme.KIND_COLOUR[Kind.BORDER])
            _cell(self.table, index, 1, finding.detail)
        self.summary.setText(
            "<span style='color:#98c379'><b>Every law holds.</b></span>"
            if not findings
            else f"<span style='color:#e06c75'><b>{len(findings)} finding(s)</b></span>"
        )

    def _target(self, row: int) -> tuple[str, int] | None:
        """The object or the place that a finding names: ("id", n) or ("at", n)."""
        item = self.table.item(row, 1)
        if item is None or self.band is None:
            return None
        found = re.search(r"\bid (\d+)", item.text())
        if found and int(found.group(1)) in self.band.by_id:
            return ("id", int(found.group(1)))
        found = re.search(r"\bat (\d+)", item.text())
        return ("at", int(found.group(1))) if found else None

    def _pick(self, row: int, _column: int) -> None:
        target = self._target(row)
        if target is None:
            return
        (self.selected if target[0] == "id" else self.selected_at).emit(target[1])

    def _open(self, row: int, _column: int) -> None:
        target = self._target(row)
        if target is None:
            return
        (self.jump if target[0] == "id" else self.jump_at).emit(target[1])
