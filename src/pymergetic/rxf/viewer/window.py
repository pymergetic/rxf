"""The window: the roll with its strip and details, the other tabs, and the things a person can do."""

from __future__ import annotations

import os
import signal
from collections.abc import Callable
from pathlib import Path

from PySide6.QtCore import QPoint, Qt, QTimer
from PySide6.QtGui import QAction, QCloseEvent, QGuiApplication, QKeySequence
from PySide6.QtWidgets import (
    QApplication,
    QFileDialog,
    QHBoxLayout,
    QInputDialog,
    QLabel,
    QLineEdit,
    QMainWindow,
    QMenu,
    QMessageBox,
    QSplitter,
    QTabWidget,
    QToolBar,
    QVBoxLayout,
    QWidget,
)

from ..object import ObjectError
from . import theme
from .detail import DetailPanel
from .dialogs import MakeDialog, MoveDialog
from .editor import Editor, Result
from .location import LocationBar
from .roll import MiniMap, RollView
from .tabs import (
    BandTab,
    HolesTab,
    LawsTab,
    ModuleTab,
    NativeTab,
    SectionsTab,
    TypesTab,
)

TABS = ["Band", "Modules", "Types", "Sections", "Holes and ids", "Native", "Laws"]
TAB_TIPS = [
    "The band in the order of its bytes: a list. Where a line hangs is its parent, not the line above.",
    "The same objects in the order of the rings: a tree. #id and @position say which object it is.",
    "The type library by bases: each type with its fields and its instances.",
    "The sections that the borders make, by weight.",
    "The holes of the band and the ranges of free ids.",
    "Machine code in the band, by machine.",
    "What the analyst finds wrong.",
]
LIVE_MS = 400


class MainWindow(QMainWindow):
    """A band, and what can be done to it."""

    def __init__(self, editor: Editor) -> None:
        super().__init__()
        self.editor = editor
        self._history: list[int] = []
        self._at = -1
        self._matches: list[int] = []
        self._match = -1
        self._fingerprint: tuple[int, bytes] = (0, b"")
        self.interrupted = 0  # the number of the signal that ended the window, 0 when it was closed by hand
        self.resize(1500, 900)

        self.roll = RollView()
        self.strip = MiniMap(self.roll)
        self.detail = DetailPanel()
        band_page = QSplitter(Qt.Orientation.Horizontal)
        roll_box = QWidget()
        inner = QHBoxLayout(roll_box)
        inner.setContentsMargins(0, 0, 0, 0)
        inner.setSpacing(0)
        inner.addWidget(self.roll, 1)
        inner.addWidget(self.strip)
        band_page.addWidget(roll_box)
        band_page.addWidget(self.detail)
        band_page.setStretchFactor(0, 3)
        band_page.setStretchFactor(1, 2)
        band_page.setSizes([880, 620])

        self.modules = ModuleTab()
        self.types = TypesTab()
        self.sections = SectionsTab()
        self.holes = HolesTab()
        self.native = NativeTab()
        self.laws = LawsTab()
        self.tabs = QTabWidget()
        self.tabs.addTab(band_page, TABS[0])
        self.other: list[BandTab] = [
            self.modules,
            self.types,
            self.sections,
            self.holes,
            self.native,
            self.laws,
        ]
        for name, tab in zip(TABS[1:], self.other, strict=True):
            self.tabs.addTab(tab, name)
            tab.jump.connect(self.go_to)
            tab.jump_at.connect(self.go_to_at)
            tab.selected.connect(self.select_here)
            tab.selected_at.connect(self.select_at_here)
        self.location = LocationBar()
        self.location.jump.connect(self.go_to)
        centre = QWidget()
        stack = QVBoxLayout(centre)
        stack.setContentsMargins(0, 0, 0, 0)
        stack.setSpacing(0)
        stack.addWidget(self.location)
        stack.addWidget(self.tabs, 1)
        self.setCentralWidget(centre)
        for index, tip in enumerate(TAB_TIPS):
            self.tabs.setTabToolTip(index, tip)
        self._dirty: set[int] = set()

        self.summary = QLabel("")
        self.summary.setStyleSheet("color: #7f848e; padding-right: 8px;")
        self.statusBar().addPermanentWidget(self.summary)

        self.live = QTimer(self)
        self.live.setInterval(LIVE_MS)
        self.live.timeout.connect(self.poll)

        self._actions()
        self.roll.selection_changed.connect(self._selected)
        self.roll.activated.connect(self._activated)
        self.roll.menu_requested.connect(self._menu)
        self.detail.jump.connect(self.go_to)
        self.tabs.currentChanged.connect(self._tab_changed)
        editor.listen(self._changed)
        self._changed()
        select = editor.band.by_id.get(0)
        if select is not None:
            self.roll.select_row(0, scroll=False)

    # ---- actions ------------------------------------------------------------------------------

    def _action(
        self,
        text: str,
        slot: Callable[[], object],
        shortcut: str | QKeySequence | QKeySequence.StandardKey | None = None,
    ) -> QAction:
        action = QAction(text, self)
        action.triggered.connect(slot)
        if shortcut is not None:
            action.setShortcut(QKeySequence(shortcut))
        return action

    def _actions(self) -> None:
        a_new = self._action("New band", self.new_band, QKeySequence.StandardKey.New)
        a_open = self._action(
            "Open file…", self.open_dialog, QKeySequence.StandardKey.Open
        )
        a_attach = self._action("Attach shared memory…", self.attach_dialog)
        a_save = self._action("Save", self.save, QKeySequence.StandardKey.Save)
        a_save_as = self._action(
            "Save as…", self.save_as, QKeySequence.StandardKey.SaveAs
        )
        a_quit = self._action("Quit", self.close, QKeySequence.StandardKey.Quit)
        self.a_undo = self._action("Undo", self.undo, QKeySequence.StandardKey.Undo)
        self.a_redo = self._action("Redo", self.redo, QKeySequence("Ctrl+Shift+Z"))
        self.a_make = self._action(
            "New object…", self.make_object, QKeySequence("Ctrl+Shift+N")
        )
        self.a_move = self._action("Move…", self.move_selected, QKeySequence("Ctrl+M"))
        self.a_release = self._action(
            "Release", self.release_selected, QKeySequence.StandardKey.Delete
        )
        self.a_back = self._action("Back", self.back, QKeySequence("Alt+Left"))
        self.a_forward = self._action(
            "Forward", self.forward, QKeySequence("Alt+Right")
        )
        a_goto = self._action("Go to id…", self.ask_go_to, QKeySequence("Ctrl+G"))
        a_find = self._action("Find", self._focus_search, QKeySequence.StandardKey.Find)
        self.a_live = self._action(
            "Follow changes", self.toggle_live, QKeySequence("Ctrl+L")
        )
        self.a_live.setCheckable(True)
        self.a_paths = self._action(
            "Full paths in the roll", self._toggle_paths, QKeySequence("Ctrl+P")
        )
        self.a_paths.setCheckable(True)
        self.a_paths.setChecked(True)  # the roll writes the whole path of every line
        a_refresh = self._action(
            "Reload", self.editor.refresh, QKeySequence.StandardKey.Refresh
        )
        self.a_compact = self._action("Compact up to a weight…", self.compact_dialog)
        self.a_build_index = self._action("Build the index", self.build_index)
        self.a_drop_index = self._action("Drop the index", self.drop_index)
        self.a_recover = self._action("Recover a dead writer's lock", self.recover)
        a_save_compact = self._action("Save a compact image…", self.save_compact_dialog)

        file_menu = self.menuBar().addMenu("File")
        for action in (
            a_new,
            a_open,
            a_attach,
            None,
            a_save,
            a_save_as,
            a_save_compact,
            None,
            a_quit,
        ):
            file_menu.addAction(action) if action else file_menu.addSeparator()
        edit_menu = self.menuBar().addMenu("Edit")
        for action in (
            self.a_undo,
            self.a_redo,
            None,
            self.a_make,
            self.a_move,
            self.a_release,
        ):
            edit_menu.addAction(action) if action else edit_menu.addSeparator()
        band_menu = self.menuBar().addMenu("Band")
        for action in (
            self.a_compact,
            self.a_build_index,
            self.a_drop_index,
            None,
            self.a_recover,
        ):
            band_menu.addAction(action) if action else band_menu.addSeparator()
        view_menu = self.menuBar().addMenu("View")
        for action in (
            self.a_back,
            self.a_forward,
            a_goto,
            a_find,
            None,
            self.a_paths,
            self.a_live,
            a_refresh,
        ):
            view_menu.addAction(action) if action else view_menu.addSeparator()

        bar = QToolBar("Main")
        bar.setMovable(False)
        for action in (
            a_open,
            a_save,
            None,
            self.a_undo,
            self.a_redo,
            None,
            self.a_make,
            self.a_move,
            self.a_release,
            None,
            self.a_back,
            self.a_forward,
        ):
            bar.addAction(action) if action else bar.addSeparator()
        self.search = QLineEdit()
        self.search.setPlaceholderText("find: #id or name   (Ctrl+F)")
        self.search.setClearButtonEnabled(True)
        self.search.setMaximumWidth(280)
        self.search.returnPressed.connect(self.find_text)
        spacer = QWidget()
        spacer.setSizePolicy(
            spacer.sizePolicy().horizontalPolicy().Expanding,
            spacer.sizePolicy().verticalPolicy(),
        )
        bar.addWidget(spacer)
        bar.addWidget(self.search)
        self.addToolBar(bar)

    # ---- the band changed ----------------------------------------------------------------------

    def _changed(self) -> None:
        """The band was read again: draw it again, and keep what was selected."""
        band = self.editor.band
        self.roll.set_band(band)
        self.strip.invalidate()
        self._dirty = set(range(len(self.other)))
        self._load_tab(self.tabs.currentIndex())
        self._show_selected()
        self._status()
        self._fingerprint = self._read_fingerprint()

    def _status(self) -> None:
        arena = self.editor.arena
        live = sum(1 for row in self.editor.band.rows if row.id is not None)
        mode = "" if self.editor.writable else "   ·   read-only"
        where = f"{self.editor.path}" if self.editor.path else "new band"
        self.setWindowTitle(f"rxf viewer — {where}")
        self.summary.setText(
            f"{live} objects · {arena.hole_count} holes · frontier {arena.frontier} of {arena.limit} bytes{mode}"
        )
        self.a_undo.setEnabled(self.editor.can_undo)
        self.a_redo.setEnabled(self.editor.can_redo)
        for action in (
            self.a_make,
            self.a_move,
            self.a_release,
            self.a_compact,
            self.a_build_index,
            self.a_drop_index,
            self.a_recover,
        ):
            action.setEnabled(self.editor.writable)
        self.a_back.setEnabled(self._at > 0)
        self.a_forward.setEnabled(0 <= self._at < len(self._history) - 1)

    def _load_tab(self, index: int) -> None:
        if index >= 1 and (index - 1) in self._dirty:
            self._dirty.discard(index - 1)
            self.other[index - 1].reload(self.editor.band)
            self.other[index - 1].follow(self.editor.band, self.roll.selected_row())

    def _tab_changed(self, index: int) -> None:
        self._load_tab(index)
        self.follow_current()

    def _selected(self, _index: int) -> None:
        self._show_selected()

    def _show_selected(self) -> None:
        """Every view shows the same object: the details, the bar that says where it is, and the open tab."""
        row = self.roll.selected_row()
        band = self.editor.band
        self.detail.show_row(band, row)
        self.location.show_row(band, row)
        self.follow_current()

    def follow_current(self) -> None:
        """Move the open view (a tree, a table) to the selected object, so that it says where that object is in it."""
        index = self.tabs.currentIndex()
        if index >= 1 and (index - 1) not in self._dirty:
            self.other[index - 1].follow(self.editor.band, self.roll.selected_row())

    def select_here(self, id: int) -> None:
        """A view picked an object: the others follow it, and the view stays where it is."""
        if id != self.roll.selected_id():
            self.roll.select_id(id)

    def select_at_here(self, at: int) -> None:
        """A view picked a place (a hole, a section): the line that starts there is selected, and the view stays."""
        index = self.roll.index_at(at)
        if index is not None and index != self.roll.current:
            self.roll.select_row(index)

    def _toggle_paths(self) -> None:
        self.roll.set_path_mode(self.a_paths.isChecked())

    # ---- going places ------------------------------------------------------------------------------

    def go_to(self, id: int, *, record: bool = True) -> None:
        """Show an object in the roll, and its details."""
        if self.roll.index_of_id(id) is None:
            self.statusBar().showMessage(f"there is no object #{id}", 4000)
            return
        self.tabs.setCurrentIndex(0)
        self.roll.select_id(id)
        self.roll.setFocus()
        if record:
            del self._history[self._at + 1 :]
            if not self._history or self._history[-1] != id:
                self._history.append(id)
            self._at = len(self._history) - 1
            self._status()

    def go_to_at(self, at: int) -> None:
        row = self.editor.band.row_at(at)
        if row is None:
            return
        self.tabs.setCurrentIndex(0)
        index = self.roll.index_at(row.at)
        if index is not None:
            self.roll.select_row(index)
            self.roll.setFocus()

    def back(self) -> None:
        if self._at > 0:
            self._at -= 1
            self.go_to(self._history[self._at], record=False)
            self._status()

    def forward(self) -> None:
        if self._at < len(self._history) - 1:
            self._at += 1
            self.go_to(self._history[self._at], record=False)
            self._status()

    def ask_go_to(self) -> None:
        text, ok = QInputDialog.getText(self, "Go to", "Object id:")
        if ok and text.strip().lstrip("#").isdigit():
            self.go_to(int(text.strip().lstrip("#")))

    def _focus_search(self) -> None:
        self.search.setFocus()
        self.search.selectAll()

    def find_text(self) -> None:
        text = self.search.text().strip()
        if not text:
            return
        if text.lstrip("#").isdigit():
            self.go_to(int(text.lstrip("#")))
            return
        needle = text.lower()
        matches = [
            row.id
            for row in self.editor.band.rows
            if row.id is not None and needle in row.name.lower()
        ]
        if matches != self._matches:
            self._matches, self._match = matches, -1
        if not matches:
            self.statusBar().showMessage(f"nothing is named like “{text}”", 4000)
            return
        self._match = (self._match + 1) % len(matches)
        self.statusBar().showMessage(f"match {self._match + 1} of {len(matches)}", 4000)
        self.go_to(matches[self._match])

    def _activated(self, id: int) -> None:
        """A double click on a line: follow it to where it hangs (the first child, or the parent)."""
        children = self.editor.arena.children(id) if self.editor.holds(id) else []
        self.go_to(children[0] if children else self.editor.band.by_id[id].parent or 0)

    # ---- the context menu ---------------------------------------------------------------------------

    def _menu(self, index: int, where: QPoint) -> None:
        row = self.editor.band.rows[index]
        menu = QMenu(self)
        if row.id is not None:
            menu.addAction(
                f"Copy id #{row.id}",
                lambda: QGuiApplication.clipboard().setText(str(row.id)),
            )
            menu.addAction(
                "Copy path",
                lambda: QGuiApplication.clipboard().setText(
                    self.editor.band.path(row.id or 0)
                ),
            )
            if row.parent is not None:
                menu.addAction(
                    f"Go to parent {self.editor.band.title(row.parent)}",
                    lambda: self.go_to(row.parent or 0),
                )
            if row.type_id is not None:
                menu.addAction(
                    f"Go to type {row.type_name}", lambda: self.go_to(row.type_id or 0)
                )
            menu.addSeparator()
        make = menu.addAction("New object here…", self.make_object)
        make.setEnabled(self.editor.writable)
        if row.id not in (None, 0):
            move = menu.addAction("Move…", self.move_selected)
            move.setEnabled(self.editor.writable)
            release = menu.addAction("Release", self.release_selected)
            release.setEnabled(self.editor.writable)
        menu.exec(where)

    # ---- changes --------------------------------------------------------------------------------------

    def _report(self, result: Result) -> None:
        self.statusBar().showMessage(
            result.message if not result.ok else f"done: {result.message}", 12000
        )
        if not result.ok:
            QMessageBox.warning(self, "Refused", result.message)
        elif result.id is not None:
            self.go_to(result.id)

    def compact_band(self, weight: int) -> None:
        """Pull the band together up to the borders that weigh `weight` or more (0: none is tight)."""
        self._report(self.editor.compact(weight))

    def compact_dialog(self) -> None:
        weight, ok = QInputDialog.getInt(
            self,
            "Compact",
            "Sections whose border weighs this much or more are pulled together (0: none):",
            self.editor.arena.tight or 2000,
            0,
            1 << 30,
        )
        if ok:
            self.compact_band(weight)

    def build_index(self) -> None:
        self._report(self.editor.build_index())

    def drop_index(self) -> None:
        self._report(self.editor.drop_index())

    def recover(self) -> None:
        self._report(self.editor.recover())

    def save_compact_dialog(self) -> None:
        weight, ok = QInputDialog.getInt(
            self,
            "Save a compact image",
            "Pull together the sections whose border weighs this much or more:",
            2000,
            1,
            1 << 30,
        )
        if not ok:
            return
        chosen = QFileDialog.getSaveFileName(
            self, "Save the image", str(self.editor.path or Path.cwd() / "image.rxf")
        )[0]
        if chosen:
            self.editor.save(chosen, compact=weight)
            self.statusBar().showMessage(
                f"saved {chosen}, compact from weight {weight}", 4000
            )

    def make_object(self) -> None:
        selected = self.roll.selected_id()
        holder = (
            selected
            if selected is not None and self.editor.holds(selected)
            else (
                self.editor.band.by_id[selected].parent
                if selected in self.editor.band.by_id
                else None
            )
        )
        dialog = MakeDialog(self.editor, holder, self)
        if dialog.exec():
            values = dialog.values()
            self._report(
                self.editor.make(
                    parent=values.parent,
                    type=values.type,
                    name=values.name,
                    hold=values.hold,
                    weight=values.weight,
                    payload=values.payload,
                    before=values.before,
                )
            )

    def move_selected(self) -> None:
        selected = self.roll.selected_id()
        if selected is None or selected == 0:
            return
        dialog = MoveDialog(self.editor, selected, self)
        if dialog.exec():
            holder, before = dialog.values()
            self._report(self.editor.move(selected, holder, before))

    def release_selected(self) -> None:
        selected = self.roll.selected_id()
        if selected is None or selected == 0:
            return
        self._report(self.editor.release(selected))

    def undo(self) -> None:
        if self.editor.undo():
            self.statusBar().showMessage("undone", 4000)

    def redo(self) -> None:
        if self.editor.redo():
            self.statusBar().showMessage("redone", 4000)

    # ---- files -----------------------------------------------------------------------------------------

    def _replace(self, editor: Editor) -> None:
        """Show another band: the window keeps its shape, the history starts again."""
        old = self.editor
        self._forget()
        self.editor = editor
        self._history, self._at = [], -1
        editor.listen(self._changed)
        self._changed()
        self.roll.select_row(0, scroll=False)
        self._show_selected()
        old.close()

    def _forget(self) -> None:
        """Let go of every view of the band that was shown, so that a mapped file can be closed."""
        self.roll.forget()
        self.strip.invalidate()
        self.detail.forget()
        for tab in self.other:
            tab.forget()

    def new_band(self) -> None:
        self._replace(Editor.new())

    def open_dialog(self) -> None:
        chosen = QFileDialog.getOpenFileName(self, "Open a band", str(Path.cwd()))[0]
        if chosen:
            self.open_file(chosen)

    def open_file(self, chosen: str) -> None:
        """Show the band in a file."""
        try:
            self._replace(Editor.open(chosen))
        except (ObjectError, OSError, ValueError) as refused:
            QMessageBox.warning(self, "Not a band", f"{chosen}: {refused}")

    def attach_dialog(self) -> None:
        chosen = QFileDialog.getOpenFileName(
            self, "Attach a band in shared memory", "/dev/shm"
        )[0]
        if chosen:
            self.attach_file(chosen)

    def attach_file(self, chosen: str) -> None:
        """Show a band in a mapped file, read-only, and follow what its writer does."""
        try:
            self._replace(Editor.attach(chosen))
        except (ObjectError, OSError, ValueError) as refused:
            QMessageBox.warning(self, "Not a band", f"{chosen}: {refused}")
            return
        self.a_live.setChecked(True)
        self.toggle_live()

    def save(self) -> None:
        if self.editor.path is None or self.editor.mapped is not None:
            self.save_as()
            return
        self.editor.save()
        self.statusBar().showMessage(f"saved {self.editor.path}", 4000)
        self._status()

    def save_as(self) -> None:
        chosen = QFileDialog.getSaveFileName(
            self, "Save the band", str(self.editor.path or Path.cwd() / "band.rxf")
        )[0]
        if chosen:
            self.editor.save(chosen)
            self.statusBar().showMessage(f"saved {chosen}", 4000)
            self._status()

    # ---- following a band that someone else writes ----------------------------------------------------

    def toggle_live(self) -> None:
        if self.a_live.isChecked():
            self.live.start()
        else:
            self.live.stop()

    def _read_fingerprint(self) -> tuple[int, bytes]:
        arena = self.editor.arena
        return (arena.frontier, arena.bytes()[-64:])

    def poll(self) -> None:
        if self._read_fingerprint() != self._fingerprint:
            self.editor.refresh()

    def stop_on_signal(self) -> QTimer:
        """Let Ctrl+C (SIGINT) and SIGTERM close the window as a click on its close button does.

        Qt's loop runs in C++, and python looks at a signal only when it runs: a tick every 150 ms gives it the
        chance (without it the signal waits until the next click). A second signal does not wait any more for a
        clean end. Keep the returned timer; it dies with the window."""

        def handler(signum: int, _frame: object) -> None:
            if self.interrupted:
                os._exit(128 + signum)
            self.interrupted = signum
            self.close()

        for number in (signal.SIGINT, signal.SIGTERM):
            signal.signal(number, handler)
        tick = QTimer(self)
        tick.setInterval(150)
        tick.timeout.connect(lambda: None)
        tick.start()
        return tick

    def closeEvent(self, event: QCloseEvent) -> None:
        self.live.stop()
        self._forget()
        self.editor.close()
        super().closeEvent(event)


def run(
    editor: Editor, *, select: str | None = None, tab: str | None = None
) -> tuple[QApplication, MainWindow]:
    """The application and its window, ready to be shown (the caller starts the loop)."""
    app = QApplication.instance() or QApplication([])
    assert isinstance(app, QApplication)
    theme.apply(app)
    window = MainWindow(editor)
    if select is not None:
        window.search.setText(select)
        window.find_text()
    if tab is not None and tab in TABS:  # after the search, which goes to the roll
        window.tabs.setCurrentIndex(TABS.index(tab))
    return app, window
