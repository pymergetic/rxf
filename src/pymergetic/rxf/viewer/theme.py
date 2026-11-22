"""Colours of the viewer: one per kind of object, one per run of the bytes of an object."""

from __future__ import annotations

from PySide6.QtGui import QColor, QFont, QFontDatabase, QPalette
from PySide6.QtWidgets import QApplication

from .model import Kind

BACKGROUND = QColor("#21252b")
PANEL = QColor("#282c34")
LINE = QColor("#3b4048")
TEXT = QColor("#abb2bf")
MUTED = QColor("#7f848e")
BRIGHT = QColor("#e6e6e6")
ACCENT = QColor("#528bff")
SELECTION = QColor(82, 139, 255, 70)

KIND_COLOUR: dict[Kind, QColor] = {
    Kind.ROOT: QColor("#e5c07b"),
    Kind.MODULE: QColor("#61afef"),
    Kind.TYPE: QColor("#c678dd"),
    Kind.FIELD: QColor("#56b6c2"),
    Kind.BORDER: QColor("#e06c75"),
    Kind.INTRINSIC: QColor("#98c379"),
    Kind.REGISTER: QColor("#d19a66"),
    Kind.INDEX: QColor("#e5a86b"),
    Kind.OBJECT: QColor("#abb2bf"),
    Kind.HOLE: QColor("#5c6370"),
    Kind.RESERVE: QColor("#4b6a9b"),
}

KIND_LABEL: dict[Kind, str] = {
    Kind.ROOT: "root",
    Kind.MODULE: "module",
    Kind.TYPE: "type",
    Kind.FIELD: "field",
    Kind.BORDER: "border",
    Kind.INTRINSIC: "intrinsic",
    Kind.REGISTER: "register",
    Kind.INDEX: "index",
    Kind.OBJECT: "object",
    Kind.HOLE: "hole",
    Kind.RESERVE: "reserve",
}

PART_COLOUR: dict[str, QColor] = {
    "gate": QColor("#e06c75"),
    "caps": QColor("#d19a66"),
    "ext": QColor("#e0a458"),
    "prefix": QColor("#e5c07b"),
    "weight": QColor("#ff9e64"),
    "word": QColor("#61afef"),
    "context": QColor("#c678dd"),
    "payload": QColor("#98c379"),
    "name": QColor("#56b6c2"),
    "padding": QColor("#4b5263"),
}

PART_LABEL: dict[str, str] = {
    "gate": "gate (byte 0)",
    "caps": "caps bytes",
    "ext": "extension",
    "prefix": "type and lengths",
    "weight": "weight (class)",
    "word": "words",
    "context": "context",
    "payload": "payload",
    "name": "name",
    "padding": "padding",
}


def mono(size: int = 10) -> QFont:
    """The fixed-width font of the bytes."""
    font = QFontDatabase.systemFont(QFontDatabase.SystemFont.FixedFont)
    font.setPointSize(size)
    return font


def apply(app: QApplication) -> None:
    """A dark Fusion style for the whole application."""
    app.setStyle("Fusion")
    palette = QPalette()
    for role, colour in (
        (QPalette.ColorRole.Window, BACKGROUND),
        (QPalette.ColorRole.WindowText, TEXT),
        (QPalette.ColorRole.Base, PANEL),
        (QPalette.ColorRole.AlternateBase, BACKGROUND),
        (QPalette.ColorRole.Text, TEXT),
        (QPalette.ColorRole.Button, PANEL),
        (QPalette.ColorRole.ButtonText, TEXT),
        (QPalette.ColorRole.ToolTipBase, PANEL),
        (QPalette.ColorRole.ToolTipText, BRIGHT),
        (QPalette.ColorRole.Highlight, ACCENT),
        (QPalette.ColorRole.HighlightedText, BRIGHT),
        (QPalette.ColorRole.PlaceholderText, MUTED),
    ):
        palette.setColor(role, colour)
    app.setPalette(palette)
    app.setStyleSheet(
        "QToolTip { border: 1px solid #3b4048; padding: 3px; }"
        "QTabWidget::pane { border: 1px solid #3b4048; }"
        "QHeaderView::section { background: #21252b; color: #7f848e; border: 0;"
        " border-right: 1px solid #3b4048; padding: 3px 6px; }"
        "QTableView, QTreeView, QListView { gridline-color: #2c313a; }"
    )
