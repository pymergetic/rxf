"""The bar that says where you are: the object, its place in the band, and the way down to it by its names.

Every view of the band shows the same object (the one that is selected), and this bar is what they have in common:
the id, the position, and the path from the root with every name a link. The order of the bytes, the order of the
ids and the tree of the rings are three things, and the bar names all three for one object.
"""

from __future__ import annotations

from PySide6.QtCore import Qt, Signal
from PySide6.QtWidgets import QFrame, QLabel, QVBoxLayout, QWidget

from . import theme
from .model import Band, Kind, Row


class LocationBar(QFrame):
    """One line (or two) above the views: `#id · @position · path › with › links · k of n in its ring`."""

    jump = Signal(int)  # the id of a name that was clicked

    def __init__(self, parent: QWidget | None = None) -> None:
        super().__init__(parent)
        self.setFrameShape(QFrame.Shape.NoFrame)
        self.setStyleSheet(
            "LocationBar { background: #282c34; border-bottom: 1px solid #3b4048; }"
        )
        self.label = QLabel("")
        self.label.setTextFormat(Qt.TextFormat.RichText)
        self.label.setTextInteractionFlags(
            Qt.TextInteractionFlag.LinksAccessibleByMouse
            | Qt.TextInteractionFlag.TextSelectableByMouse
        )
        self.label.setOpenExternalLinks(False)
        self.label.setFont(theme.mono(10))
        self.label.linkActivated.connect(self._clicked)
        layout = QVBoxLayout(self)
        layout.setContentsMargins(10, 5, 10, 5)
        layout.addWidget(self.label)

    def _clicked(self, target: str) -> None:
        if target.isdigit():
            self.jump.emit(int(target))

    def show_row(self, band: Band | None, row: Row | None) -> None:
        """Say where an object is. `html` is what the label shows (kept for the tests)."""
        self.label.setText(self.html(band, row))

    @staticmethod
    def html(band: Band | None, row: Row | None) -> str:
        if band is None or row is None:
            return '<span style="color:#7f848e">no object selected</span>'
        muted = "#7f848e"
        if row.id is None:
            what = (
                "reserve of a section" if row.kind is Kind.RESERVE else "released room"
            )
            return f'<span style="color:{muted}">{what} · @{row.at} · {row.size} B · no id, no name</span>'
        colour = theme.KIND_COLOUR[row.kind].name()
        chain = band.ancestors(row.id)
        parts: list[str] = []
        for id in chain[:-1]:
            name = band.by_id[id].name or "·"
            parts.append(
                f'<a href="{id}" style="color:{theme.ACCENT.name()};text-decoration:none">{name}</a>'
            )
        last = row.name or "·"
        parts.append(f'<b style="color:{colour}">{last}</b>')
        path = (
            f' <span style="color:{muted}">›</span> '.join(parts)
            if chain
            else f'<b style="color:{colour}">(root)</b>'
        )
        ring = ""
        if row.parent is not None:
            siblings = band.siblings(row.id)
            if row.id in siblings:
                ring = f" · {siblings.index(row.id) + 1} of {len(siblings)} in its ring"
        section = ""
        if row.kind is not Kind.ROOT and row.section < len(band.sections):
            section = f" · section {band.sections[row.section].name}"
        lock = ' <b style="color:#e06c75">· locked</b>' if row.locked else ""
        return (
            f'<b>#{row.id}</b> <span style="color:{muted}">@{row.at} · {row.size} B</span>  {path}'
            f'<span style="color:{muted}">{ring}{section}</span>{lock}'
        )
