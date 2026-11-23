"""The roll: the band from top to bottom, one line per object, and the strip that shows all of it at once."""

from __future__ import annotations

from bisect import bisect_right

from PySide6.QtCore import QPoint, QRect, QSize, Qt, Signal
from PySide6.QtGui import (
    QBrush,
    QColor,
    QContextMenuEvent,
    QFont,
    QImage,
    QKeyEvent,
    QMouseEvent,
    QPainter,
    QPaintEvent,
    QPen,
    QResizeEvent,
)
from PySide6.QtWidgets import QAbstractScrollArea, QWidget

from . import theme
from .model import Band, Kind, Row

ROW = 24
BORDER_ROW = 40
END_ROW = 48  # the closing line of the band, behind the last object
INDENT = 12
MAX_DEPTH = 8


def end_summary(band: Band) -> str:
    """What the closing line says: where the band ends (the frontier) and how much room there is behind it."""
    arena = band.arena
    free = arena.limit - arena.frontier
    return (
        f"frontier @{arena.frontier} · limit {arena.limit} · {free} B free "
        f"({100 * free // max(1, arena.limit)}%)"
    )


def note_of(row: Row) -> str:
    """What a line says of its object next to the name: its type, as the band has it.

    Nothing is left out and nothing is added: a module says `module`, a type `type`, an intrinsic the type of its
    machine. The kind of an object (the thing the colour says) is only written where there is no type to write: the
    register of the free ids, a hole, a room."""
    return row.type_name or theme.KIND_LABEL[row.kind]


class RollView(QAbstractScrollArea):
    """Every object of the band as a line, in the order of the bytes. Borders are bars, rooms are hatched."""

    selection_changed = Signal(int)  # the index of the row
    activated = Signal(int)  # the id of the row that was double clicked
    menu_requested = Signal(
        int, QPoint
    )  # the index of the row, and where to show a menu

    def __init__(self, parent: QWidget | None = None) -> None:
        super().__init__(parent)
        self.band: Band | None = None
        self.current = -1
        self._tops: list[int] = []
        self._rows_height = (
            0  # the lines of the objects; the end of the band is one more, behind them
        )
        self._height = 0
        # the whole path of every line: the roll is the order of the bytes, and where a line hangs is its parent
        self.path_mode = True
        self._depth: dict[int, int] = {}
        self._hover: int | None = None  # the row the mouse is over, for its tip
        self._font = theme.mono(10)
        self._bold = QFont(self._font)
        self._bold.setBold(True)
        self.setFont(self._font)
        self.setFocusPolicy(Qt.FocusPolicy.StrongFocus)
        self.verticalScrollBar().setSingleStep(ROW)
        self.viewport().setMouseTracking(True)

    # ---- what it shows ------------------------------------------------------------------

    def set_path_mode(self, on: bool) -> None:
        """Write the whole path of every line (`pymergetic.rxf.types.u8`) instead of indenting by depth."""
        self.path_mode = on
        self.viewport().update()

    def set_band(self, band: Band) -> None:
        """Show a band; the selected object stays selected when it is still there."""
        keep = self.selected_id()
        self.band = band
        self._tops = []
        top = 0
        for row in band.rows:
            self._tops.append(top)
            top += BORDER_ROW if row.kind is Kind.BORDER else ROW
        self._rows_height = top
        self._height = top + END_ROW
        self._depth = {}
        self._hover = None
        self.current = -1
        if keep is not None:
            index = self.index_of_id(keep)
            self.current = -1 if index is None else index
        self._set_range()
        self.viewport().update()

    def forget(self) -> None:
        """Let go of the band that was shown."""
        self.band = None
        self._tops = []
        self._depth = {}
        self._rows_height = 0
        self._height = 0
        self._hover = None
        self.current = -1
        self.viewport().update()

    def _set_range(self) -> None:
        bar = self.verticalScrollBar()
        bar.setPageStep(self.viewport().height())
        bar.setRange(0, max(0, self._height - self.viewport().height()))

    def resizeEvent(self, event: QResizeEvent) -> None:
        super().resizeEvent(event)
        self._set_range()

    def sizeHint(self) -> QSize:
        return QSize(760, 600)

    # ---- rows and positions ---------------------------------------------------------------

    def row_height(self, index: int) -> int:
        assert self.band is not None
        return BORDER_ROW if self.band.rows[index].kind is Kind.BORDER else ROW

    def index_at_y(self, y: int) -> int | None:
        """The row under a y of the content (not of the viewport)."""
        if self.band is None or not self._tops or y < 0 or y >= self._rows_height:
            return None
        return bisect_right(self._tops, y) - 1

    def index_of_id(self, id: int) -> int | None:
        if self.band is None:
            return None
        row = self.band.by_id.get(id)
        if row is None:
            return None
        return self.index_at(row.at)

    def index_at(self, at: int) -> int | None:
        """The index of the row that starts at a position."""
        if self.band is None:
            return None
        row = self.band.row_at(at)
        if row is None:
            return None
        low, high = 0, len(self.band.rows)
        while low < high:
            middle = (low + high) // 2
            if self.band.rows[middle].at < row.at:
                low = middle + 1
            else:
                high = middle
        return low

    def selected_row(self) -> Row | None:
        if self.band is None or not 0 <= self.current < len(self.band.rows):
            return None
        return self.band.rows[self.current]

    def selected_id(self) -> int | None:
        row = self.selected_row()
        return None if row is None else row.id

    def visible_range(self) -> tuple[int, int]:
        """The first and the last row that can be seen (by their index)."""
        if self.band is None or not self._tops:
            return (0, -1)
        top = self.verticalScrollBar().value()
        first = self.index_at_y(top) or 0
        last = self.index_at_y(top + self.viewport().height() - 1)
        return (first, len(self.band.rows) - 1 if last is None else last)

    def select_row(self, index: int, *, scroll: bool = True, emit: bool = True) -> None:
        if self.band is None or not 0 <= index < len(self.band.rows):
            return
        self.current = index
        if scroll:
            self.ensure_visible(index)
        self.viewport().update()
        if emit:
            self.selection_changed.emit(index)

    def select_id(self, id: int, *, emit: bool = True) -> bool:
        index = self.index_of_id(id)
        if index is None:
            return False
        self.select_row(index, emit=emit)
        return True

    def ensure_visible(self, index: int) -> None:
        """Scroll so that the row is in the middle third when it is out of view."""
        bar = self.verticalScrollBar()
        top = self._tops[index]
        bottom = top + self.row_height(index)
        if top < bar.value() or bottom > bar.value() + self.viewport().height():
            bar.setValue(max(0, top - self.viewport().height() // 3))

    def scroll_to_at(self, at: int) -> None:
        """Scroll so that the row at a position is at the top."""
        index = self.index_at(at)
        if index is not None:
            self.verticalScrollBar().setValue(self._tops[index])

    # ---- painting -------------------------------------------------------------------------------

    def scrollContentsBy(self, dx: int, dy: int) -> None:
        """Move the pixels that are there, and paint only the strip that came into view. (The default paints the whole
        viewport again for every step of the scroll bar: on a screen that is reached over the network, that is every
        pixel of every step.)"""
        self.viewport().scroll(dx, dy)

    def paintEvent(self, event: QPaintEvent) -> None:
        painter = QPainter(self.viewport())
        painter.fillRect(event.rect(), theme.BACKGROUND)
        if self.band is None or not self._tops:
            return
        offset = self.verticalScrollBar().value()
        # only the rows that touch the part that has to be painted (a scroll step: one or two rows)
        dirty = event.rect()
        first = self.index_at_y(offset + dirty.top()) or 0
        last = self.index_at_y(offset + dirty.bottom())
        last = len(self.band.rows) - 1 if last is None else last
        width = self.viewport().width()
        for index in range(first, min(last + 1, len(self.band.rows))):
            height = self.row_height(index)
            rect = QRect(0, self._tops[index] - offset, width, height)
            self._paint_row(painter, index, rect, index == self.current)
        end = QRect(0, self._rows_height - offset, width, END_ROW)
        if end.bottom() >= 0 and end.top() <= self.viewport().height():
            self._paint_end(painter, end)

    def _paint_end(self, painter: QPainter, rect: QRect) -> None:
        """The closing line: where the band ends, and how much room is left behind it."""
        assert self.band is not None
        bar = rect.adjusted(0, 8, 0, -8)
        painter.fillRect(bar, QColor(127, 132, 142, 38))
        painter.fillRect(QRect(bar.left(), bar.top(), 3, bar.height()), theme.MUTED)
        painter.setFont(self._bold)
        painter.setPen(theme.BRIGHT)
        painter.drawText(
            QRect(rect.left() + 12, rect.top(), 150, rect.height()),
            int(Qt.AlignmentFlag.AlignVCenter),
            "━━  end of the band",
        )
        painter.setFont(self._font)
        painter.setPen(theme.MUTED)
        painter.drawText(
            QRect(rect.left() + 170, rect.top(), rect.width() - 180, rect.height()),
            int(Qt.AlignmentFlag.AlignVCenter),
            end_summary(self.band),
        )

    def _paint_row(
        self, painter: QPainter, index: int, rect: QRect, selected: bool
    ) -> None:
        assert self.band is not None
        row = self.band.rows[index]
        colour = theme.KIND_COLOUR[row.kind]
        if row.kind is Kind.BORDER:
            self._paint_border(painter, row, rect, selected)
            return
        if row.kind in (Kind.HOLE, Kind.RESERVE):
            self._paint_room(painter, row, rect, selected)
            return
        if selected:
            painter.fillRect(rect, theme.SELECTION)
            painter.fillRect(
                QRect(rect.left(), rect.top(), 3, rect.height()), theme.ACCENT
            )
        painter.setFont(self._font)
        painter.setPen(theme.MUTED)
        mid = Qt.AlignmentFlag.AlignVCenter
        painter.drawText(
            QRect(rect.left() + 6, rect.top(), 64, rect.height()),
            int(mid | Qt.AlignmentFlag.AlignRight),
            str(row.at),
        )
        painter.drawText(
            QRect(rect.left() + 76, rect.top(), 52, rect.height()),
            int(mid | Qt.AlignmentFlag.AlignRight),
            f"#{row.id}",
        )
        depth = 0 if self.path_mode else min(self._depth_of(row), MAX_DEPTH)
        x = rect.left() + 146 + depth * INDENT
        painter.setPen(QPen(Qt.PenStyle.NoPen))
        painter.setBrush(QBrush(colour))
        painter.drawRoundedRect(QRect(x, rect.top() + 7, 10, 10), 2, 2)
        x += 18
        right_edge = rect.width() - 72  # the size on the right keeps its place
        metrics = painter.fontMetrics()
        if self.path_mode:
            # the whole path, with the name last: where an object hangs is written, not implied by its place
            names = [
                self.band.by_id[a].name or "·" for a in self.band.ancestors(row.id or 0)
            ]
            head = ".".join(names[:-1]) + "." if len(names) > 1 else ""
            width = min(300, max(0, right_edge - x) // 2)
            painter.setPen(theme.MUTED)
            shown = metrics.elidedText(head, Qt.TextElideMode.ElideLeft, width)
            painter.drawText(
                QRect(x, rect.top(), width, rect.height()), int(mid), shown
            )
            x += metrics.horizontalAdvance(shown)
        painter.setFont(
            self._bold
            if row.kind in (Kind.MODULE, Kind.TYPE, Kind.ROOT)
            else self._font
        )
        painter.setPen(theme.BRIGHT if row.kind is not Kind.OBJECT else theme.TEXT)
        label = row.name or "·"
        painter.drawText(QRect(x, rect.top(), 260, rect.height()), int(mid), label)
        x += min(painter.fontMetrics().horizontalAdvance(label), 260) + 10
        painter.setFont(self._font)
        metrics = painter.fontMetrics()
        painter.setPen(colour.darker(115))
        note = note_of(row)
        room = max(0, right_edge - x)
        shown = metrics.elidedText(note, Qt.TextElideMode.ElideRight, min(240, room))
        painter.drawText(
            QRect(x, rect.top(), min(240, room), rect.height()), int(mid), shown
        )
        x += metrics.horizontalAdvance(shown) + 14
        if (
            not self.path_mode
            and not self.band.hangs_under_above(index)
            and row.parent is not None
        ):
            # this line does not hang under the lines above it: say where it hangs
            parent = self.band.by_id.get(row.parent)
            if parent is not None:
                hint = f"↳ in {parent.name or '·'} #{parent.id}"
                painter.setPen(theme.ACCENT.darker(120))
                left = max(0, right_edge - x)
                painter.drawText(
                    QRect(x, rect.top(), left, rect.height()),
                    int(mid),
                    metrics.elidedText(hint, Qt.TextElideMode.ElideRight, left),
                )
        right = f"w {row.weight}   " if row.weight else ""
        if row.locked:
            # somebody holds this object: the tag stands left of the weight and the size
            tag_right = (
                rect.width() - 10 - metrics.horizontalAdvance(f"{right}{row.size} B   ")
            )
            painter.setPen(theme.KIND_COLOUR[Kind.BORDER])
            painter.drawText(
                QRect(rect.left(), rect.top(), tag_right, rect.height()),
                int(mid | Qt.AlignmentFlag.AlignRight),
                "locked",
            )
        painter.setPen(theme.MUTED)
        painter.drawText(
            QRect(rect.left(), rect.top(), rect.width() - 10, rect.height()),
            int(mid | Qt.AlignmentFlag.AlignRight),
            f"{right}{row.size} B",
        )

    def _paint_room(
        self, painter: QPainter, row: Row, rect: QRect, selected: bool
    ) -> None:
        colour = theme.KIND_COLOUR[row.kind]
        inner = rect.adjusted(6, 3, -6, -3)
        painter.setPen(QPen(Qt.PenStyle.NoPen))
        painter.setBrush(QBrush(colour.darker(220), Qt.BrushStyle.BDiagPattern))
        painter.drawRect(inner)
        if selected:
            painter.fillRect(rect, theme.SELECTION)
            painter.fillRect(
                QRect(rect.left(), rect.top(), 3, rect.height()), theme.ACCENT
            )
        painter.setFont(self._font)
        painter.setPen(colour.lighter(130))
        what = "reserve" if row.kind is Kind.RESERVE else "hole"
        extra = ""
        if (
            row.kind is Kind.RESERVE
            and self.band is not None
            and row.section < len(self.band.sections)
        ):
            extra = f" of section {self.band.sections[row.section].name}"
        painter.drawText(
            QRect(rect.left() + 146, rect.top(), rect.width() - 160, rect.height()),
            int(Qt.AlignmentFlag.AlignVCenter),
            f"{what}{extra} · {row.size} bytes free",
        )
        painter.setPen(theme.MUTED)
        painter.drawText(
            QRect(rect.left() + 6, rect.top(), 64, rect.height()),
            int(Qt.AlignmentFlag.AlignVCenter | Qt.AlignmentFlag.AlignRight),
            str(row.at),
        )

    def _paint_border(
        self, painter: QPainter, row: Row, rect: QRect, selected: bool
    ) -> None:
        assert self.band is not None
        colour = theme.KIND_COLOUR[Kind.BORDER]
        bar = rect.adjusted(0, 6, 0, -6)
        painter.fillRect(
            bar,
            QColor(
                colour.red(), colour.green(), colour.blue(), 40 if not selected else 90
            ),
        )
        painter.fillRect(QRect(bar.left(), bar.top(), 3, bar.height()), colour)
        painter.setFont(self._bold)
        painter.setPen(colour.lighter(130))
        painter.drawText(
            QRect(rect.left() + 12, rect.top(), 300, rect.height()),
            int(Qt.AlignmentFlag.AlignVCenter),
            f"━━  {row.name}  ·  weight {row.weight}  ·  #{row.id}",
        )
        section = (
            self.band.sections[row.section]
            if row.section < len(self.band.sections)
            else None
        )
        if section is not None:
            painter.setFont(self._font)
            painter.setPen(theme.TEXT)
            painter.drawText(
                QRect(rect.left() + 330, rect.top(), rect.width() - 340, rect.height()),
                int(Qt.AlignmentFlag.AlignVCenter),
                f"ends a section of {section.objects} objects · {section.used} B used · {section.room} B room",
            )

    def _depth_of(self, row: Row) -> int:
        """How deep an object hangs in the tree of rings (the root is 0)."""
        assert self.band is not None
        if row.id is None:
            return 0
        cached = self._depth.get(row.id)
        if cached is not None:
            return cached
        depth = 0
        current = row
        seen = 0
        while current.parent is not None and seen < MAX_DEPTH + 2:
            parent = self.band.by_id.get(current.parent)
            if parent is None:
                break
            depth += 1
            current = parent
            seen += 1
        self._depth[row.id] = depth
        return depth

    # ---- mouse and keys ---------------------------------------------------------------------------

    def _row_under(self, y: int) -> int | None:
        return self.index_at_y(y + self.verticalScrollBar().value())

    def mousePressEvent(self, event: QMouseEvent) -> None:
        index = self._row_under(int(event.position().y()))
        if index is not None:
            self.select_row(index, scroll=False)
        self.setFocus()

    def mouseDoubleClickEvent(self, event: QMouseEvent) -> None:
        index = self._row_under(int(event.position().y()))
        if index is not None and self.band is not None:
            id = self.band.rows[index].id
            if id is not None:
                self.activated.emit(id)

    def mouseMoveEvent(self, event: QMouseEvent) -> None:
        index = self._row_under(int(event.position().y()))
        if index == self._hover:
            return  # the same row: the tip stays as it is (a new text for every pixel of the mouse is a repaint)
        self._hover = index
        if index is None or self.band is None:
            self.viewport().setToolTip("")
            return
        row = self.band.rows[index]
        if row.id is None:
            self.viewport().setToolTip(
                f"{theme.KIND_LABEL[row.kind]} at {row.at}, {row.size} bytes"
            )
            return
        self.viewport().setToolTip(
            f"{self.band.path(row.id) or '(root)'}\n#{row.id} at {row.at}, {row.size} bytes"
        )

    def contextMenuEvent(self, event: QContextMenuEvent) -> None:
        index = self._row_under(event.pos().y())
        if index is not None:
            self.select_row(index, scroll=False)
            self.menu_requested.emit(index, event.globalPos())

    def keyPressEvent(self, event: QKeyEvent) -> None:
        if self.band is None:
            return
        page = max(1, self.viewport().height() // ROW - 1)
        key = event.key()
        index = max(self.current, 0)
        if key == Qt.Key.Key_Down:
            index += 1
        elif key == Qt.Key.Key_Up:
            index -= 1
        elif key == Qt.Key.Key_PageDown:
            index += page
        elif key == Qt.Key.Key_PageUp:
            index -= page
        elif key == Qt.Key.Key_Home:
            index = 0
        elif key == Qt.Key.Key_End:
            index = len(self.band.rows) - 1
        elif key in (Qt.Key.Key_Return, Qt.Key.Key_Enter):
            id = self.selected_id()
            if id is not None:
                self.activated.emit(id)
            return
        else:
            super().keyPressEvent(event)
            return
        self.select_row(min(max(index, 0), len(self.band.rows) - 1))


class MiniMap(QWidget):
    """The whole band as one strip: a colour per object, the borders as lines, and where the roll is."""

    WIDTH = 64

    def __init__(self, roll: RollView, parent: QWidget | None = None) -> None:
        super().__init__(parent)
        self.roll = roll
        self._image: QImage | None = None
        self._box: QRect | None = None  # where the window of the roll was drawn last
        self.setFixedWidth(self.WIDTH)
        self.setCursor(Qt.CursorShape.PointingHandCursor)
        roll.verticalScrollBar().valueChanged.connect(self._moved)
        roll.selection_changed.connect(lambda _index: self.update())

    def invalidate(self) -> None:
        """The band changed: draw the strip again."""
        self._image = None
        self.update()

    def _window(self) -> QRect | None:
        """The part of the strip that the roll shows."""
        band = self.roll.band
        if band is None or not band.rows:
            return None
        scale = self.height() / band.arena.frontier
        first, last = self.roll.visible_range()
        if last < first:
            return None
        top = int(band.rows[first].at * scale)
        bottom = int((band.rows[last].at + band.rows[last].size) * scale)
        return QRect(1, top, self.width() - 3, max(4, bottom - top))

    def _moved(self) -> None:
        """The roll scrolled: only the place where the window was and the place where it is are painted again, not the
        whole strip (a strip that is sent over the network for every step of the scroll bar is what made it slow)."""
        box = self._window()
        for part in (self._box, box):
            if part is not None:
                self.update(part.adjusted(-2, -2, 3, 3))
        self._box = box

    def resizeEvent(self, event: QResizeEvent) -> None:
        super().resizeEvent(event)
        self._image = None

    def _build(self) -> QImage:
        image = QImage(self.width(), max(1, self.height()), QImage.Format.Format_ARGB32)
        image.fill(theme.PANEL)
        band = self.roll.band
        if band is None or not band.rows:
            return image
        painter = QPainter(image)
        total = band.arena.frontier
        scale = image.height() / total
        for row in band.rows:
            top = int(row.at * scale)
            bottom = max(top + 1, int((row.at + row.size) * scale))
            colour = theme.KIND_COLOUR[row.kind]
            if row.kind in (Kind.HOLE, Kind.RESERVE):
                painter.fillRect(
                    QRect(6, top, image.width() - 12, bottom - top), colour.darker(200)
                )
            elif row.kind is Kind.BORDER:
                painter.fillRect(
                    QRect(0, top, image.width(), max(2, bottom - top)), colour
                )
            else:
                painter.fillRect(
                    QRect(4, top, image.width() - 8, bottom - top), colour.darker(125)
                )
        painter.end()
        return image

    def paintEvent(self, event: QPaintEvent) -> None:
        painter = QPainter(self)
        if self._image is None or self._image.size() != self.size():
            self._image = self._build()
        painter.drawImage(event.rect().topLeft(), self._image, event.rect())
        band = self.roll.band
        if band is None or not band.rows:
            return
        scale = self.height() / band.arena.frontier
        box = self._window()
        self._box = box
        if box is not None:
            painter.setPen(QPen(theme.ACCENT, 1))
            painter.setBrush(QBrush(QColor(82, 139, 255, 50)))
            painter.drawRect(box)
        row = self.roll.selected_row()
        if row is not None:
            y = int(row.at * scale)
            painter.setPen(QPen(theme.BRIGHT, 2))
            painter.drawLine(0, y, self.width(), y)
        painter.setPen(QPen(theme.MUTED, 3))  # the end of the band
        painter.drawLine(0, self.height() - 2, self.width(), self.height() - 2)

    def _scroll_to(self, y: int) -> None:
        band = self.roll.band
        if band is None:
            return
        at = int(
            min(max(y, 0), self.height() - 1) / self.height() * band.arena.frontier
        )
        self.roll.scroll_to_at(at)

    def mousePressEvent(self, event: QMouseEvent) -> None:
        self._scroll_to(int(event.position().y()))

    def mouseMoveEvent(self, event: QMouseEvent) -> None:
        if event.buttons() & Qt.MouseButton.LeftButton:
            self._scroll_to(int(event.position().y()))
