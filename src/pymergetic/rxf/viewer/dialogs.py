"""The questions the viewer asks before it makes or moves an object: where, of what type, under what name."""

from __future__ import annotations

from dataclasses import dataclass

from PySide6.QtWidgets import (
    QCheckBox,
    QComboBox,
    QDialog,
    QDialogButtonBox,
    QFormLayout,
    QLabel,
    QLineEdit,
    QVBoxLayout,
    QWidget,
)

from .. import ids
from .editor import Editor
from .model import Kind


def _holders(
    editor: Editor, combo: QComboBox, current: int | None, *, skip: int | None = None
) -> None:
    """Fill a combo with the objects that can hold children, by their path."""
    for id in editor.holders():
        if id == skip:
            continue
        path = editor.band.path(id) or "(root)"
        combo.addItem(f"{path}   #{id}", id)
        if id == current:
            combo.setCurrentIndex(combo.count() - 1)


def _befores(
    editor: Editor, combo: QComboBox, holder: int | None, *, skip: int | None = None
) -> None:
    """Fill a combo with the children of a holder that a new child can go in front of."""
    combo.clear()
    combo.addItem("last", None)
    if holder is None:
        return
    view = editor.arena.object(holder)
    if view is None or view.word("hold_head") is None:
        return
    for child in editor.arena.children(holder):
        if child != skip:
            combo.addItem(f"in front of {editor.band.title(child)}", child)


@dataclass(frozen=True)
class MakeValues:
    """What the make dialog asked for."""

    parent: int
    type: int | None
    name: str
    hold: bool
    weight: int | None
    payload: bytes | None
    before: int | None


class MakeDialog(QDialog):
    """Make an object: its parent, its type, its name, and the few things a person decides."""

    def __init__(
        self, editor: Editor, parent_id: int | None, parent: QWidget | None = None
    ) -> None:
        super().__init__(parent)
        self.setWindowTitle("New object")
        self.setMinimumWidth(460)
        self.editor = editor
        self.parent_box = QComboBox()
        _holders(editor, self.parent_box, parent_id)
        self.type_box = QComboBox()
        self.type_box.addItem("(none)", None)
        for row in editor.band.rows:
            if row.kind is Kind.TYPE and row.id is not None:
                self.type_box.addItem(f"{row.name}   #{row.id}", row.id)
                if row.id == _default_type(editor):
                    self.type_box.setCurrentIndex(self.type_box.count() - 1)
        self.name_edit = QLineEdit()
        self.name_edit.setPlaceholderText("name (at most 255 bytes)")
        self.hold_box = QCheckBox("holds children (has a ring of its own)")
        self.section_box = QComboBox()
        self.section_box.addItem("the end of the band (no weight)", None)
        for section in editor.band.sections:
            if section.weight is not None:
                self.section_box.addItem(
                    f"{section.name}   (weight {section.weight}, room {section.room} B)",
                    section.weight,
                )
        self.section_box.setToolTip(
            "a weight puts the object in the room of its section; without one it stands at the end of the band"
        )
        self.payload_edit = QLineEdit()
        self.payload_edit.setPlaceholderText(
            "payload as hex bytes, e.g. 00 ff 10 (empty: none)"
        )
        self.before_box = QComboBox()
        self.error = QLabel("")
        self.error.setStyleSheet("color: #e06c75;")
        self.error.setWordWrap(True)
        form = QFormLayout()
        form.addRow("Parent", self.parent_box)
        form.addRow("Type", self.type_box)
        form.addRow("Name", self.name_edit)
        form.addRow("", self.hold_box)
        form.addRow("Section", self.section_box)
        form.addRow("Payload", self.payload_edit)
        form.addRow("Position", self.before_box)
        buttons = QDialogButtonBox(
            QDialogButtonBox.StandardButton.Ok | QDialogButtonBox.StandardButton.Cancel
        )
        buttons.accepted.connect(self.check_and_accept)
        buttons.rejected.connect(self.reject)
        layout = QVBoxLayout(self)
        layout.addLayout(form)
        layout.addWidget(self.error)
        layout.addWidget(buttons)
        self.parent_box.currentIndexChanged.connect(self._parent_changed)
        self._parent_changed()
        self.name_edit.setFocus()

    def _parent_changed(self) -> None:
        _befores(self.editor, self.before_box, self.parent_box.currentData())

    def check_and_accept(self) -> None:
        if len(self.name_edit.text().encode()) > 255:
            self.error.setText("a name has at most 255 bytes")
            return
        try:
            self._payload()
        except ValueError:
            self.error.setText("the payload is not hex bytes")
            return
        self.accept()

    def _payload(self) -> bytes | None:
        text = self.payload_edit.text().strip()
        return bytes.fromhex(text) if text else None

    def values(self) -> MakeValues:
        return MakeValues(
            parent=int(self.parent_box.currentData()),
            type=self.type_box.currentData(),
            name=self.name_edit.text(),
            hold=self.hold_box.isChecked(),
            weight=self.section_box.currentData(),
            payload=self._payload(),
            before=self.before_box.currentData(),
        )


def _default_type(editor: Editor) -> int | None:
    return ids.MODULE if ids.MODULE in editor.band.by_id else None


class MoveDialog(QDialog):
    """Move an object under another holder."""

    def __init__(self, editor: Editor, id: int, parent: QWidget | None = None) -> None:
        super().__init__(parent)
        self.setWindowTitle(f"Move {editor.band.title(id)}")
        self.setMinimumWidth(460)
        self.editor = editor
        self.id = id
        self.target_box = QComboBox()
        row = editor.band.by_id.get(id)
        _holders(editor, self.target_box, row.parent if row else None, skip=id)
        self.before_box = QComboBox()
        form = QFormLayout()
        form.addRow("Under", self.target_box)
        form.addRow("Position", self.before_box)
        buttons = QDialogButtonBox(
            QDialogButtonBox.StandardButton.Ok | QDialogButtonBox.StandardButton.Cancel
        )
        buttons.accepted.connect(self.accept)
        buttons.rejected.connect(self.reject)
        layout = QVBoxLayout(self)
        layout.addLayout(form)
        layout.addWidget(buttons)
        self.target_box.currentIndexChanged.connect(self._target_changed)
        self._target_changed()

    def _target_changed(self) -> None:
        _befores(
            self.editor, self.before_box, self.target_box.currentData(), skip=self.id
        )

    def values(self) -> tuple[int, int | None]:
        return int(self.target_box.currentData()), self.before_box.currentData()
