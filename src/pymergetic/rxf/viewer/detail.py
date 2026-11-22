"""The details of one object: its bytes in colour, its words and context by name, and the links it has."""

from __future__ import annotations

from bisect import bisect_right
from dataclasses import dataclass
from html import escape

from PySide6.QtCore import QRect, QSize, Qt, Signal
from PySide6.QtGui import QBrush, QColor, QMouseEvent, QPainter, QPaintEvent, QPen
from PySide6.QtWidgets import (
    QAbstractItemView,
    QFrame,
    QHeaderView,
    QLabel,
    QScrollArea,
    QSizePolicy,
    QTableWidget,
    QTableWidgetItem,
    QTreeWidget,
    QTreeWidgetItem,
    QVBoxLayout,
    QWidget,
)

from . import caps, theme
from .model import Band, Kind, Row, Span

PER_LINE = 16
ID_ROLES = {
    "ring_parent",
    "ring_prev",
    "ring_next",
    "identity_me",
    "identity_prev",
    "identity_next",
    "hold_head",
}


@dataclass(frozen=True)
class Line:
    """A line of the byte view: up to 16 bytes, or a run of identical lines folded into one."""

    offset: int
    length: int
    folded: bool = False


FOLD_FROM = 4  # identical lines in a row that are shown as one


def fold(data: bytes) -> list[Line]:
    """The lines of a byte view: 16 bytes each, and four or more identical lines in a row folded into one."""
    lines: list[Line] = []
    offset = 0
    while offset < len(data):
        end = offset
        same = bytes([data[offset]]) * PER_LINE
        while end + PER_LINE <= len(data) and data[end : end + PER_LINE] == same:
            end += PER_LINE
        if (end - offset) // PER_LINE >= FOLD_FROM:
            lines.append(Line(offset, end - offset, folded=True))
            offset = end
        else:
            length = min(PER_LINE, len(data) - offset)
            lines.append(Line(offset, length))
            offset += length
    return lines


class ByteView(QWidget):
    """The bytes of one object, 16 to a line, each run in the colour of what it is.

    Four or more lines in a row that hold the same byte (the empty table of the root, a payload of zeros) are
    folded into one line that says how many there are."""

    hovered = Signal(object)  # the Span under the mouse, or None
    clicked = Signal(object)

    def __init__(self, parent: QWidget | None = None) -> None:
        super().__init__(parent)
        self.data = b""
        self.spans: list[Span] = []
        self.lines: list[Line] = []
        self._starts: list[int] = []
        self._font = theme.mono(10)
        self.setFont(self._font)
        self.setMouseTracking(True)
        self.setSizePolicy(QSizePolicy.Policy.Preferred, QSizePolicy.Policy.Fixed)

    def set_bytes(self, data: bytes, spans: list[Span]) -> None:
        self.data = data
        self.spans = spans
        self._starts = [span.start for span in spans]
        self.lines = fold(data)
        self.setFixedHeight(max(1, len(self.lines)) * self._line() + 8)
        self.update()

    def _line(self) -> int:
        return self.fontMetrics().height() + 4

    def _cell(self) -> int:
        return self.fontMetrics().horizontalAdvance("00 ") + 2

    def hex_left(self) -> int:
        return self.fontMetrics().horizontalAdvance("0000  ") + 6

    def ascii_left(self) -> int:
        return self.hex_left() + PER_LINE * self._cell() + 12

    def sizeHint(self) -> QSize:
        return QSize(
            self.ascii_left()
            + PER_LINE * self.fontMetrics().horizontalAdvance("0")
            + 12,
            self.height(),
        )

    def span_at_offset(self, offset: int) -> Span | None:
        index = bisect_right(self._starts, offset) - 1
        if index >= 0 and self.spans[index].start <= offset < self.spans[index].end:
            return self.spans[index]
        return None

    def _offset_at(self, x: float, y: float) -> int | None:
        row = int((y - 4) // self._line())
        if not 0 <= row < len(self.lines):
            return None
        line = self.lines[row]
        if line.folded:
            return line.offset
        column = int((x - self.hex_left()) // self._cell())
        if not 0 <= column < line.length:
            return None
        return line.offset + column

    def paintEvent(self, event: QPaintEvent) -> None:
        painter = QPainter(self)
        painter.setFont(self._font)
        height, cell = self._line(), self._cell()
        left, text_left = self.hex_left(), self.ascii_left()
        advance = self.fontMetrics().horizontalAdvance("0")
        for row, line in enumerate(self.lines):
            y = 4 + row * height
            painter.setPen(theme.MUTED)
            painter.drawText(
                QRect(2, y, left - 8, height),
                int(Qt.AlignmentFlag.AlignVCenter),
                f"{line.offset:04x}",
            )
            if line.folded:
                byte = self.data[line.offset]
                colour = (
                    theme.PART_COLOUR[span.part]
                    if (span := self.span_at_offset(line.offset))
                    else theme.MUTED
                )
                box = QRect(left, y, PER_LINE * cell - 2, height - 2)
                painter.setPen(QPen(Qt.PenStyle.NoPen))
                painter.setBrush(
                    QBrush(
                        QColor(colour.red(), colour.green(), colour.blue(), 30),
                        Qt.BrushStyle.BDiagPattern,
                    )
                )
                painter.drawRoundedRect(box, 2, 2)
                painter.setPen(colour.lighter(125))
                painter.drawText(
                    box,
                    int(Qt.AlignmentFlag.AlignCenter),
                    f"⋮  {line.length // PER_LINE} lines of {byte:02x}  ({line.length} bytes)",
                )
                continue
            for column in range(line.length):
                offset = line.offset + column
                byte = self.data[offset]
                span = self.span_at_offset(offset)
                colour = theme.PART_COLOUR[span.part] if span else theme.MUTED
                cell_rect = QRect(left + column * cell, y, cell - 2, height - 2)
                painter.setPen(QPen(Qt.PenStyle.NoPen))
                painter.setBrush(
                    QBrush(QColor(colour.red(), colour.green(), colour.blue(), 55))
                )
                painter.drawRoundedRect(cell_rect, 2, 2)
                painter.setPen(colour.lighter(125) if byte else colour.darker(130))
                painter.drawText(
                    cell_rect, int(Qt.AlignmentFlag.AlignCenter), f"{byte:02x}"
                )
                glyph = chr(byte) if 32 <= byte < 127 else "·"
                painter.setPen(colour if byte else theme.MUTED)
                painter.drawText(
                    QRect(text_left + column * advance, y, advance, height),
                    int(Qt.AlignmentFlag.AlignCenter),
                    glyph,
                )

    def mouseMoveEvent(self, event: QMouseEvent) -> None:
        offset = self._offset_at(event.position().x(), event.position().y())
        self.hovered.emit(None if offset is None else self.span_at_offset(offset))

    def leaveEvent(self, event: object) -> None:
        self.hovered.emit(None)

    def mousePressEvent(self, event: QMouseEvent) -> None:
        offset = self._offset_at(event.position().x(), event.position().y())
        if offset is not None:
            self.clicked.emit(self.span_at_offset(offset))


def _bits_html(span: Span, said: caps.Explanation) -> str:
    """The bits of one byte of the caps, highest first as they are written, each with what it switches on."""
    colour = theme.PART_COLOUR[span.part].name()
    lines = [f'<b style="color:{colour}">{said.title}</b>']
    for bit in reversed(said.bits):
        mark, tone = ("●", "#abb2bf") if bit.is_set else ("○", "#5c6370")
        lines.append(
            f'<span style="color:{tone}">{mark} bit {bit.number} &nbsp;{escape(bit.text)}</span>'
        )
    return "<br>".join(lines)


def _heading(text: str) -> QLabel:
    label = QLabel(text)
    label.setStyleSheet("color: #7f848e; font-weight: bold; padding-top: 8px;")
    return label


def _table(headers: list[str]) -> QTableWidget:
    table = QTableWidget(0, len(headers))
    table.setHorizontalHeaderLabels(headers)
    table.verticalHeader().setVisible(False)
    table.verticalHeader().setDefaultSectionSize(22)
    table.setEditTriggers(QAbstractItemView.EditTrigger.NoEditTriggers)
    table.setSelectionBehavior(QAbstractItemView.SelectionBehavior.SelectRows)
    table.setSelectionMode(QAbstractItemView.SelectionMode.SingleSelection)
    table.setShowGrid(False)
    table.setFont(theme.mono(10))
    table.horizontalHeader().setStretchLastSection(True)
    table.horizontalHeader().setSectionResizeMode(
        QHeaderView.ResizeMode.ResizeToContents
    )
    table.setFrameShape(QFrame.Shape.NoFrame)
    return table


class DetailPanel(QScrollArea):
    """Everything about the selected object; a click on a link says where to go (`jump`)."""

    jump = Signal(int)

    def __init__(self, parent: QWidget | None = None) -> None:
        super().__init__(parent)
        self.band: Band | None = None
        self.setWidgetResizable(True)
        self.setFrameShape(QFrame.Shape.NoFrame)
        body = QWidget()
        self.setWidget(body)
        layout = QVBoxLayout(body)
        layout.setContentsMargins(10, 8, 10, 10)
        self.title = QLabel("Select an object")
        self.title.setTextFormat(Qt.TextFormat.RichText)
        self.title.setWordWrap(True)
        self.path = QLabel("")
        self.path.setStyleSheet("color: #7f848e;")
        self.path.setWordWrap(True)
        self.facts = QLabel("")
        self.facts.setTextFormat(Qt.TextFormat.RichText)
        self.facts.setWordWrap(True)
        self.legend = QLabel("")
        self.legend.setTextFormat(Qt.TextFormat.RichText)
        self.legend.setWordWrap(True)
        self.bytes = ByteView()
        self.hover = QLabel(" ")
        self.hover.setStyleSheet("color: #7f848e;")
        # what the bits of the gate, of a caps byte or of an extension byte switch on: shown while one of those
        # bytes is under the mouse, and gone as soon as the mouse is anywhere else
        self.explain = QLabel("")
        self.explain.setTextFormat(Qt.TextFormat.RichText)
        self.explain.setFont(theme.mono(10))
        self.explain.setVisible(False)
        self.words = _table(["word", "value", "→"])
        self.context = _table(["#", "field", "value", "→"])
        self.links = QTreeWidget()
        self.links.setHeaderHidden(True)
        self.links.setIndentation(14)
        self.links.setFrameShape(QFrame.Shape.NoFrame)
        self.links.setUniformRowHeights(True)
        self.links.setMinimumHeight(200)
        for widget in (self.title, self.path, self.facts):
            layout.addWidget(widget)
        layout.addWidget(self.legend)
        layout.addWidget(self.bytes)
        layout.addWidget(self.hover)
        layout.addWidget(self.explain)
        self._words_heading = _heading("Words")
        self._context_heading = _heading("Context")
        layout.addWidget(self._words_heading)
        layout.addWidget(self.words)
        layout.addWidget(self._context_heading)
        layout.addWidget(self.context)
        layout.addWidget(_heading("Links"))
        layout.addWidget(self.links, 1)
        self.bytes.hovered.connect(self._hover)
        self.bytes.clicked.connect(self._clicked)
        self.words.cellDoubleClicked.connect(
            lambda row, _c: self._jump_from(self.words, row, 2)
        )
        self.context.cellDoubleClicked.connect(
            lambda row, _c: self._jump_from(self.context, row, 3)
        )
        self.links.itemClicked.connect(self._link_clicked)
        self._span_targets: dict[int, int] = {}

    def forget(self) -> None:
        """Let go of the band that was shown."""
        self.band = None
        self.title.setText("Select an object")
        self.links.clear()

    # ---- what it shows -------------------------------------------------------------------------

    def show_row(self, band: Band, row: Row | None) -> None:
        """Show the object (or hole) of a row."""
        self.band = band
        if row is None:
            self.title.setText("Select an object")
            return
        colour = theme.KIND_COLOUR[row.kind].name()
        label = theme.KIND_LABEL[row.kind]
        if row.id is None:
            self.title.setText(f'<span style="color:{colour}">■</span> <b>{label}</b>')
            self.path.setText(f"{row.size} bytes at {row.at}, no object")
        else:
            name = row.name or "·"
            self.title.setText(
                f'<span style="color:{colour}">■</span> <b style="font-size:15px">{name}</b> '
                f'<span style="color:#7f848e">#{row.id}</span> '
                f'<span style="color:{colour}">{label}</span>'
            )
            self.path.setText(band.path(row.id) or "(root)")
        self._facts(band, row)
        spans = band.spans(row.at)
        data = band.bytes_of(row.at, row.size)
        self.bytes.set_bytes(data, spans)
        parts = {span.part for span in spans}
        self.legend.setText(
            " ".join(
                f'<span style="color:{theme.PART_COLOUR[part].name()}">■ {theme.PART_LABEL[part]}</span>'
                for part in theme.PART_COLOUR
                if part in parts
            )
        )
        self.hover.setText(" ")
        self.explain.setVisible(False)
        self._fill_words(band, spans)
        self._fill_context(band, row)
        self._fill_links(band, row)

    def _facts(self, band: Band, row: Row) -> None:
        gate = band.arena.at(row.at).gate
        parts = [
            f"at <b>{row.at}</b>",
            f"<b>{row.size}</b> bytes",
            f"gate <code>{gate:08b}</code>",
        ]
        if row.type_id is not None:
            parts.append(f"type <b>{row.type_name}</b> ({row.type_id})")
        if row.weight:
            parts.append(f"weight <b>{row.weight}</b>")
        if row.locked:
            parts.append('<b style="color:#e06c75">locked</b>')
        if row.kind not in (Kind.ROOT,) and row.section < len(band.sections):
            parts.append(f"section <b>{band.sections[row.section].name}</b>")
        self.facts.setText(" · ".join(parts))

    def _fill_words(self, band: Band, spans: list[Span]) -> None:
        words = [span for span in spans if span.part == "word"]
        self.words.setRowCount(len(words))
        self._words_heading.setVisible(bool(words))
        self.words.setVisible(bool(words))
        for index, span in enumerate(words):
            target = (
                band.by_id.get(span.value)
                if span.label in ID_ROLES and span.value is not None
                else None
            )
            self._set(self.words, index, 0, span.label, theme.PART_COLOUR["word"])
            self._set(self.words, index, 1, str(span.value), theme.BRIGHT)
            self._set(
                self.words,
                index,
                2,
                f"→ {band.title(target.id)}"
                if target and target.id is not None
                else "",
                theme.ACCENT,
                target.id if target else None,
            )
        self.words.setFixedHeight(22 * len(words) + 26)

    def _fill_context(self, band: Band, row: Row) -> None:
        words = band.context_words(row.id) if row.id is not None else []
        self._context_heading.setVisible(bool(words))
        self.context.setVisible(bool(words))
        self.context.setRowCount(len(words))
        for index, word in enumerate(words):
            self._set(self.context, index, 0, str(word.index), theme.MUTED)
            self._set(self.context, index, 1, word.name, theme.PART_COLOUR["context"])
            self._set(self.context, index, 2, str(word.value), theme.BRIGHT)
            self._set(
                self.context,
                index,
                3,
                f"→ {band.title(word.target)}" if word.target is not None else "",
                theme.ACCENT,
                word.target,
            )
        self.context.setFixedHeight(22 * len(words) + 26)

    @staticmethod
    def _set(
        table: QTableWidget,
        row: int,
        column: int,
        text: str,
        colour: QColor,
        target: int | None = None,
    ) -> None:
        item = QTableWidgetItem(text)
        item.setForeground(QBrush(colour))
        if target is not None:
            item.setData(Qt.ItemDataRole.UserRole, target)
        table.setItem(row, column, item)

    def _fill_links(self, band: Band, row: Row) -> None:
        self.links.clear()
        if row.id is None:
            return
        groups: dict[str, QTreeWidgetItem] = {}
        for link in band.links(row.id):
            group = groups.get(link.label)
            if group is None:
                group = QTreeWidgetItem([link.label])
                group.setForeground(0, QBrush(theme.MUTED))
                self.links.addTopLevelItem(group)
                groups[link.label] = group
            target = band.by_id[link.target]
            item = QTreeWidgetItem(
                [link.text + (f"   {link.note}" if link.note else "")]
            )
            item.setForeground(0, QBrush(theme.KIND_COLOUR[target.kind]))
            item.setData(0, Qt.ItemDataRole.UserRole, link.target)
            group.addChild(item)
        for group in groups.values():
            group.setText(0, f"{group.text(0)}  ({group.childCount()})")
            group.setExpanded(group.childCount() <= 8)

    # ---- the mouse -----------------------------------------------------------------------------

    def _hover(self, span: object) -> None:
        if not isinstance(span, Span):
            self.hover.setText(" ")
            self.explain.setVisible(False)
            return
        value = f" = {span.value}" if span.value is not None else ""
        self.hover.setText(
            f"{theme.PART_LABEL[span.part]}: {span.label}{value}   [{span.start}..{span.end})"
        )
        said = caps.explain(span.part, span.index, self.bytes.data[span.start])
        if said is None:
            self.explain.setVisible(
                False
            )  # only the gate and the caps bytes are explained: nothing is left stuck
        else:
            self.explain.setText(_bits_html(span, said))
            self.explain.setVisible(True)

    def _clicked(self, span: object) -> None:
        if not isinstance(span, Span) or span.value is None or self.band is None:
            return
        if (
            span.part == "context"
            and span.value in self.band.by_id
            or (
                span.part == "word"
                and span.label in ID_ROLES
                and span.value in self.band.by_id
            )
        ):
            self.jump.emit(span.value)

    def _jump_from(self, table: QTableWidget, row: int, column: int) -> None:
        item = table.item(row, column)
        target = item.data(Qt.ItemDataRole.UserRole) if item else None
        if isinstance(target, int):
            self.jump.emit(target)

    def _link_clicked(self, item: QTreeWidgetItem, _column: int) -> None:
        target = item.data(0, Qt.ItemDataRole.UserRole)
        if isinstance(target, int):
            self.jump.emit(target)
