"""The window of the viewer, run without a screen (Qt's offscreen platform).

The model and the editor are held to the arena in test_rxf_viewer_model.py. Here the window is held to them: the
roll shows the rows, a selection shows its details, the links go where they say, a change made through the window
is a change of the band, and every tab can be drawn. Pictures of the window are rendered and looked at for the
colours that say what an object is.
"""

from __future__ import annotations

import os
import signal
import threading
import time
import uuid
from collections.abc import Iterator
from pathlib import Path

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")

import build_ext
import pytest

build_ext.build()

pytest.importorskip("PySide6")

from PySide6.QtCore import QPoint, Qt, QTimer
from PySide6.QtGui import QColor, QImage
from PySide6.QtTest import QTest
from PySide6.QtWidgets import QApplication, QTableWidget, QTreeWidgetItem, QWidget

from pymergetic.rxf import analyst, bootstrap, ids, native, shared
from pymergetic.rxf.viewer import theme
from pymergetic.rxf.viewer.detail import fold
from pymergetic.rxf.viewer.dialogs import MakeDialog, MoveDialog
from pymergetic.rxf.viewer.editor import Editor
from pymergetic.rxf.viewer.model import Kind
from pymergetic.rxf.viewer.roll import ROW, MiniMap, end_summary, note_of
from pymergetic.rxf.viewer.window import TABS, MainWindow, run


@pytest.fixture(scope="module")
def app() -> QApplication:
    found = QApplication.instance() or QApplication([])
    assert isinstance(found, QApplication)
    theme.apply(found)
    return found


@pytest.fixture
def window(app: QApplication) -> Iterator[MainWindow]:
    editor = Editor.new(1 << 18)
    native.fill(editor.arena, {"caps_at": bytes(range(40)), "layout": bytes(120)})
    editor.refresh()
    shown = MainWindow(editor)
    shown.resize(1400, 800)
    shown.show()
    app.processEvents()
    yield shown
    shown.close()


def pixels(widget: QWidget) -> QImage:
    return widget.grab().toImage()


def children(item: QTreeWidgetItem) -> list[QTreeWidgetItem]:
    found = [item.child(i) for i in range(item.childCount())]
    assert all(child is not None for child in found)
    return [child for child in found if child is not None]


def text(table: QTableWidget, row: int, column: int) -> str:
    item = table.item(row, column)
    assert item is not None, (row, column)
    return item.text()


def has_colour(image: QImage, colour: QColor, *, near: int = 12) -> bool:
    """Is a colour (nearly) anywhere in the picture."""
    for y in range(0, image.height(), 2):
        for x in range(0, image.width(), 2):
            got = image.pixelColor(x, y)
            if (
                abs(got.red() - colour.red()) <= near
                and abs(got.green() - colour.green()) <= near
                and abs(got.blue() - colour.blue()) <= near
            ):
                return True
    return False


# ---- the roll ------------------------------------------------------------------------------------


def test_the_roll_has_a_line_for_every_object_and_the_root_is_selected(
    window: MainWindow,
) -> None:
    shown = window.roll.band
    assert shown is window.editor.band and shown is not None
    assert len(shown.rows) == len(window.editor.band.rows)
    selected = window.roll.selected_row()
    assert selected is not None and selected.id == 0
    assert window.detail.title.text().count("root") >= 1


def test_selecting_an_object_shows_its_details(window: MainWindow) -> None:
    window.go_to(ids.BORDER)
    row = window.roll.selected_row()
    assert row is not None and row.id == ids.BORDER
    assert "border" in window.detail.title.text()
    assert window.detail.path.text() == "pymergetic/rxf/types/border"
    words = [
        text(window.detail.words, r, 0) for r in range(window.detail.words.rowCount())
    ]
    assert (
        words[:3] == ["ring_parent", "ring_prev", "ring_next"] and "hold_head" in words
    )
    assert window.detail.context.rowCount() == 2  # count and bases, named by the schema
    assert text(window.detail.context, 1, 1) == "bases[0]"
    assert window.detail.bytes.data == window.editor.band.bytes_of(row.at, row.size)
    # the colours of the bytes tile the object
    assert (
        window.detail.bytes.spans[0].part == "gate"
        and window.detail.bytes.spans[-1].end == row.size
    )


def test_hovering_the_gate_or_a_caps_byte_says_what_each_bit_switches_on(
    window: MainWindow,
) -> None:
    window.go_to(ids.U8)
    detail = window.detail
    assert detail.explain.isHidden()
    by_label = {span.label: span for span in detail.bytes.spans}
    detail._hover(by_label["gate"])
    assert not detail.explain.isHidden()
    assert "caps byte 1 follows" in detail.explain.text()
    assert "not locked" in detail.explain.text()
    detail._hover(by_label["caps byte 3"])
    shown = detail.explain.text()
    assert "alloc.weight" in shown and "context" in shown and "bit 7" in shown
    detail._hover(
        by_label["ring_parent"]
    )  # anything else under the mouse: nothing is left stuck
    assert detail.explain.isHidden()
    detail._hover(by_label["caps byte 3"])
    assert not detail.explain.isHidden()
    detail._hover(None)  # the mouse left the bytes
    assert detail.explain.isHidden()
    detail._hover(by_label["gate"])
    window.go_to(ids.UINT)
    assert detail.explain.isHidden()


def test_a_link_goes_where_it_says_and_back_comes_back(window: MainWindow) -> None:
    window.go_to(ids.U8)
    window.go_to(ids.UINT)
    window.go_to(ids.INTRINSIC)
    assert window.roll.selected_id() == ids.INTRINSIC
    window.back()
    assert window.roll.selected_id() == ids.UINT
    window.back()
    assert window.roll.selected_id() == ids.U8
    window.forward()
    assert window.roll.selected_id() == ids.UINT
    # a click on a link of the detail panel jumps
    top = window.detail.links.topLevelItem(0)
    assert top is not None
    child = top.child(0)
    assert child is not None
    target = child.data(
        0, Qt.ItemDataRole.UserRole
    )  # the click rebuilds the panel: ask first
    window.detail.links.itemClicked.emit(child, 0)
    assert window.roll.selected_id() == target


def test_a_word_that_is_an_id_is_a_link_in_the_table_and_in_the_bytes(
    window: MainWindow,
) -> None:
    window.go_to(ids.U8)
    table = window.detail.words
    column = 2
    rows = {text(table, r, 0): r for r in range(table.rowCount())}
    parent = table.item(rows["ring_parent"], column)
    assert parent is not None and parent.data(Qt.ItemDataRole.UserRole) == ids.UINT
    window.detail.words.cellDoubleClicked.emit(rows["ring_parent"], 0)
    assert window.roll.selected_id() == ids.UINT
    # the bytes: a click on the span of that word
    window.go_to(ids.U8)
    span = next(s for s in window.detail.bytes.spans if s.label == "ring_parent")
    window.detail.bytes.clicked.emit(span)
    assert window.roll.selected_id() == ids.UINT


def test_identical_lines_of_bytes_are_folded_into_one(window: MainWindow) -> None:
    window.go_to(0)
    lines = window.detail.bytes.lines
    folded = [line for line in lines if line.folded]
    assert (
        len(folded) == 1 and folded[0].length == 208
    )  # the empty part of the table of the lengths
    assert (
        sum(line.length for line in lines) == window.editor.band.rows[0].size
    )  # nothing is lost
    # a click on the fold is a click on the bytes it stands for
    got: list[object] = []
    window.detail.bytes.hovered.connect(got.append)
    y = (
        4
        + lines.index(folded[0]) * (window.detail.bytes.fontMetrics().height() + 4)
        + 6
    )
    QTest.mouseMove(window.detail.bytes, QPoint(window.detail.bytes.hex_left() + 20, y))
    assert got and getattr(got[-1], "part", None) == "payload"


def test_fewer_than_four_identical_lines_are_not_folded() -> None:
    assert [(line.length, line.folded) for line in fold(bytes(64))] == [(64, True)]
    assert [(line.length, line.folded) for line in fold(bytes(48))] == [(16, False)] * 3
    assert [(line.length, line.folded) for line in fold(bytes(70) + b"\x01" * 5)] == [
        (64, True),
        (11, False),
    ]
    assert fold(b"") == []


def test_a_line_says_the_type_the_band_has_and_nothing_is_left_out(
    window: MainWindow,
) -> None:
    rows = window.editor.band.by_id
    assert note_of(rows[ids.IMAGE]) == "module"
    assert note_of(rows[ids.U8]) == "type"
    assert note_of(rows[ids.FIELD]) == "type"
    assert note_of(rows[42]) == "field"
    assert note_of(rows[ids.ORIGINAL]) == "border"
    assert note_of(rows[0]) == "root"
    caps = next(row for row in rows.values() if row.name == "caps_at")
    assert (
        note_of(caps) == "intrinsic"
    )  # the type it is an instance of, as it stands in the band
    made = window.editor.make(
        parent=ids.IMAGE, type=ids.U8, name="value", payload=b"\x07"
    )
    assert made.ok and made.id is not None
    assert note_of(window.editor.band.by_id[made.id]) == "u8"
    # no type to write: the kind says what it is
    window.editor.arena.release(
        window.editor.arena.make(parent=ids.IMAGE, type=ids.MODULE, name="gone")
    )
    window.editor.refresh()
    register = next(row for row in window.editor.band.rows if row.kind is Kind.REGISTER)
    assert note_of(register) == "register"
    reserve = next(row for row in window.editor.band.rows if row.kind is Kind.RESERVE)
    assert note_of(reserve) == "reserve"


def test_everything_of_a_machine_is_in_its_module(window: MainWindow) -> None:
    rows = window.editor.band.rows
    machine = next(row for row in rows if row.name == "x86_64")
    assert machine.kind is Kind.MODULE
    assert [row.name for row in rows if row.name == "x86_64"] == [
        "x86_64"
    ]  # the name is used once
    inside = [row for row in rows if row.parent == machine.id]
    assert [row.name for row in inside] == [
        "intrinsic",
        "caps_at",
        "layout",
    ]  # its type first, then its functions
    assert inside[0].kind is Kind.TYPE and all(
        row.kind is Kind.INTRINSIC for row in inside[1:]
    )
    assert {row.type_id for row in inside[1:]} == {inside[0].id}


def test_the_keys_move_the_selection_and_enter_follows(window: MainWindow) -> None:
    window.go_to(ids.TYPES)
    start = window.roll.current
    QTest.keyClick(window.roll, Qt.Key.Key_Down)
    assert window.roll.current == start + 1
    QTest.keyClick(window.roll, Qt.Key.Key_Up)
    assert window.roll.current == start
    QTest.keyClick(window.roll, Qt.Key.Key_End)
    assert window.roll.current == len(window.editor.band.rows) - 1
    QTest.keyClick(window.roll, Qt.Key.Key_Home)
    assert window.roll.current == 0
    QTest.keyClick(window.roll, Qt.Key.Key_PageDown)
    assert window.roll.current > 10


def test_a_click_selects_the_line_under_the_mouse(window: MainWindow) -> None:
    roll = window.roll
    roll.verticalScrollBar().setValue(0)
    QTest.mouseClick(
        roll.viewport(), Qt.MouseButton.LeftButton, pos=QPoint(200, 3 * ROW + 5)
    )
    assert roll.current == 3


def test_the_strip_scrolls_the_roll(window: MainWindow) -> None:
    strip: MiniMap = window.strip
    window.roll.verticalScrollBar().setValue(0)
    middle = strip.height() // 2
    QTest.mouseClick(strip, Qt.MouseButton.LeftButton, pos=QPoint(10, middle))
    first, _last = window.roll.visible_range()
    band = window.editor.band
    assert band.rows[first].at >= band.arena.frontier // 2 - 2 * band.rows[first].size


# ---- the same object in every view ---------------------------------------------------------------------------------------


@pytest.fixture
def mixed(app: QApplication) -> Iterator[MainWindow]:
    """A window on a band whose orders have drifted apart."""
    from tests.test_rxf_viewer_model import scrambled

    shown = MainWindow(scrambled())
    shown.resize(1400, 800)
    shown.show()
    app.processEvents()
    yield shown
    shown.close()


def deepest(window: MainWindow) -> int:
    """The id of an object that hangs deep and whose parent is not near it in the band."""
    band = window.editor.band
    candidates = [
        row.id
        for index, row in enumerate(band.rows)
        if row.id is not None and not band.hangs_under_above(index)
    ]
    return max(candidates, key=lambda id: len(band.ancestors(id)))


def test_the_location_bar_says_the_id_the_position_and_the_way_down(
    mixed: MainWindow,
) -> None:
    id = deepest(mixed)
    mixed.go_to(id)
    row = mixed.editor.band.by_id[id]
    names = [mixed.editor.band.by_id[a].name for a in mixed.editor.band.ancestors(id)]
    html = mixed.location.label.text()
    assert f"#{id}" in html and f"@{row.at}" in html
    for name in names:
        assert name in html
    assert (
        html.count("href=") == len(names) - 1
    )  # every name above the object is a link


def test_a_name_in_the_location_bar_is_a_link_to_that_object(mixed: MainWindow) -> None:
    id = deepest(mixed)
    mixed.go_to(id)
    parent = mixed.editor.band.by_id[id].parent
    assert parent is not None
    mixed.location.label.linkActivated.emit(str(parent))
    assert mixed.roll.selected_id() == parent


def test_every_open_view_finds_the_same_object(mixed: MainWindow) -> None:
    id = deepest(mixed)
    mixed.go_to(id)
    mixed.tabs.setCurrentIndex(TABS.index("Modules"))
    tree = mixed.modules.tree
    current = tree.currentItem()
    assert current is not None and current.data(0, Qt.ItemDataRole.UserRole) == id
    # the way down is open, level by level, and every level is the object that the path names
    chain = mixed.editor.band.ancestors(id)
    walked = []
    item = current
    while item is not None:
        walked.append(item.data(0, Qt.ItemDataRole.UserRole))
        item = item.parent()
    assert list(reversed(walked)) == [0, *chain]
    assert f"@{mixed.editor.band.by_id[id].at}" in current.text(
        0
    ) and f"#{id}" in current.text(0)
    mixed.tabs.setCurrentIndex(TABS.index("Sections"))
    row = mixed.editor.band.by_id[id]
    assert [i.row() for i in mixed.sections.table.selectedIndexes()][:1] == [
        row.section
    ]
    mixed.tabs.setCurrentIndex(TABS.index("Types"))
    type_item = mixed.types.tree.currentItem()
    assert type_item is not None
    assert type_item.data(0, Qt.ItemDataRole.UserRole) in (
        id,
        row.type_id,
    )  # the object, or the type it is of


def test_a_pick_in_the_tree_is_the_object_everywhere_else(mixed: MainWindow) -> None:
    mixed.tabs.setCurrentIndex(TABS.index("Modules"))
    target = deepest(mixed)
    root = mixed.modules.tree.topLevelItem(0)
    assert root is not None
    mixed.modules.follow(mixed.editor.band, mixed.editor.band.by_id[target])
    first = mixed.modules.tree.currentItem()
    assert first is not None
    sibling = (
        first.parent()
    )  # another item than the one that is selected: a person picks the parent
    assert sibling is not None
    mixed.modules.tree.setCurrentItem(sibling)
    picked = sibling.data(0, Qt.ItemDataRole.UserRole)
    assert (
        mixed.roll.selected_id() == picked
    )  # the roll, the details and the bar follow
    assert f"#{picked}" in mixed.location.label.text()
    assert mixed.tabs.currentIndex() == TABS.index(
        "Modules"
    )  # and the view stays where it is
    assert mixed.modules.tree.currentItem() is sibling


def test_the_roll_writes_whole_paths_unless_it_is_asked_to_indent(
    window: MainWindow,
) -> None:
    assert window.roll.path_mode and window.a_paths.isChecked()
    window.a_paths.trigger()
    assert not window.roll.path_mode
    window.a_paths.trigger()
    assert window.roll.path_mode


def test_an_indented_line_that_hangs_elsewhere_says_where(mixed: MainWindow) -> None:
    mixed.a_paths.trigger()  # the roll indents: the place of a line is then all that it says of where it hangs
    assert not mixed.roll.path_mode
    mixed.go_to(deepest(mixed))
    QApplication.processEvents()
    # the hint is written in the colour of a link, to the right of the type
    assert has_colour(pixels(mixed.roll.viewport()), theme.ACCENT.darker(120), near=30)
    mixed.a_paths.trigger()
    QApplication.processEvents()
    assert mixed.roll.path_mode


def test_a_path_in_the_roll_is_written_in_full(mixed: MainWindow) -> None:
    id = deepest(mixed)
    mixed.go_to(id)
    QApplication.processEvents()
    mixed.roll.viewport().update()
    image = pixels(mixed.roll.viewport())
    assert image.width() > 100 and has_colour(
        image, theme.MUTED, near=12
    )  # the dim head of the paths


def test_the_band_ends_with_a_closing_line(window: MainWindow) -> None:
    band = window.editor.band
    arena = band.arena
    summary = end_summary(band)
    assert (
        f"frontier @{arena.frontier}" in summary and f"limit {arena.limit}" in summary
    )
    assert f"{arena.limit - arena.frontier} B free" in summary
    roll = window.roll
    roll.verticalScrollBar().setValue(roll.verticalScrollBar().maximum())
    QApplication.processEvents()
    assert has_colour(
        pixels(roll.viewport()), theme.MUTED, near=6
    )  # the mark at the left of the closing line
    # the closing line is no object: a click on it selects nothing
    before = roll.current
    QTest.mouseClick(
        roll.viewport(),
        Qt.MouseButton.LeftButton,
        pos=QPoint(200, roll.viewport().height() - 12),
    )
    assert roll.current == before
    # the strip ends with the same mark
    assert has_colour(pixels(window.strip), theme.MUTED, near=6)


def test_the_tabs_say_what_order_they_show(window: MainWindow) -> None:
    tips = [window.tabs.tabToolTip(i) for i in range(window.tabs.count())]
    assert "order of its bytes" in tips[0] and "order of the rings" in tips[1]
    assert all(tips)


def test_a_click_on_a_section_picks_its_border_or_the_start_of_the_open_one(
    window: MainWindow,
) -> None:
    window.tabs.setCurrentIndex(TABS.index("Sections"))
    table = window.sections.table
    window.editor.make(
        parent=ids.IMAGE, type=ids.MODULE, name="loose"
    )  # a line behind the last border
    table.cellClicked.emit(2, 0)  # changed
    assert window.roll.selected_id() == ids.CHANGED
    table.cellClicked.emit(
        7, 0
    )  # the open section: it has no border, its first line is where it starts
    row = window.roll.selected_row()
    assert row is not None and row.at >= window.editor.band.sections[7].start
    assert window.tabs.currentIndex() == TABS.index("Sections")  # the view stays


def test_a_click_on_a_hole_picks_the_hole(window: MainWindow) -> None:
    window.tabs.setCurrentIndex(TABS.index("Holes and ids"))
    table = window.holes.holes
    at = int(text(table, 1, 0))
    table.cellClicked.emit(1, 0)
    row = window.roll.selected_row()
    assert row is not None and row.id is None and row.at == at
    assert (
        "reserve" in window.location.label.text()
        or "released" in window.location.label.text()
    )
    # and the other way: a hole selected in the roll is selected in the table
    window.select_at_here(
        int(text(table, 2, 0))
    )  # picked elsewhere, this view stays open
    assert window.tabs.currentIndex() == TABS.index("Holes and ids")
    assert [i.row() for i in table.selectedIndexes()][:1] == [2]


def test_a_pick_in_the_native_tab_is_the_object_and_the_roll_is_followed_there(
    window: MainWindow,
) -> None:
    window.tabs.setCurrentIndex(TABS.index("Native"))
    top = window.native.tree.topLevelItem(0)
    assert top is not None
    child = top.child(1)
    assert child is not None
    target = child.data(0, Qt.ItemDataRole.UserRole)
    window.native.tree.setCurrentItem(child)
    assert window.roll.selected_id() == target
    window.go_to(window.editor.band.by_id[target].parent or 0)
    window.tabs.setCurrentIndex(TABS.index("Native"))
    window.go_to(target)
    window.tabs.setCurrentIndex(TABS.index("Native"))
    current = window.native.tree.currentItem()
    assert current is not None and current.data(0, Qt.ItemDataRole.UserRole) == target


def test_a_pick_of_a_finding_is_the_object_it_names(window: MainWindow) -> None:
    types = window.editor.arena.object(ids.TYPES)
    assert types is not None
    types.set_word(
        "identity_next", ids.MODULE
    )  # the circle of the ids is broken at `types`
    window.editor.refresh()
    window.tabs.setCurrentIndex(TABS.index("Laws"))
    table = window.laws.table
    named = [r for r in range(table.rowCount()) if text(table, r, 1).startswith("id ")]
    assert named
    table.cellClicked.emit(named[0], 1)
    wanted = int(text(table, named[0], 1).split()[1].rstrip(":"))
    assert window.roll.selected_id() == wanted
    assert window.tabs.currentIndex() == TABS.index("Laws")


def test_a_locked_object_says_so_in_the_bar_and_the_details(window: MainWindow) -> None:
    view = window.editor.arena.object(ids.U8)
    assert view is not None
    window.go_to(ids.U8)
    assert (
        "locked" not in window.location.label.text()
        and "locked" not in window.detail.facts.text()
    )
    assert view.try_lock()
    window.editor.refresh()
    assert (
        "locked" in window.location.label.text()
        and "locked" in window.detail.facts.text()
    )
    window.tabs.setCurrentIndex(TABS.index("Laws"))
    window.laws.reload(window.editor.band)
    assert "locks" in [
        text(window.laws.table, r, 0) for r in range(window.laws.table.rowCount())
    ]
    view.unlock()
    window.editor.refresh()
    assert "locked" not in window.location.label.text()


# ---- stopping ----------------------------------------------------------------------------------------------------


@pytest.mark.parametrize("number", [signal.SIGINT, signal.SIGTERM])
def test_ctrl_c_closes_the_window_while_the_loop_runs(
    app: QApplication, window: MainWindow, number: int
) -> None:
    """The loop of Qt runs in C++: a signal is seen only because the window gives python a tick."""
    before = {n: signal.getsignal(n) for n in (signal.SIGINT, signal.SIGTERM)}
    give_up = QTimer()
    give_up.setSingleShot(True)
    give_up.timeout.connect(app.quit)
    # from another thread, as a key press in the terminal arrives: python code of the loop's thread is not running
    sender = threading.Timer(0.3, os.kill, args=(os.getpid(), number))
    try:
        window.stop_on_signal()
        sender.start()
        give_up.start(6000)  # not seen by then: leave the loop, and fail
        started = time.monotonic()
        app.exec()
        waited = time.monotonic() - started
    finally:
        sender.cancel()
        give_up.stop()
        for n, handler in before.items():
            signal.signal(n, handler)
    assert window.interrupted == number and not window.isVisible()
    assert waited < 3  # seen within a few ticks, not when something else woke python up


# ---- finding ---------------------------------------------------------------------------------------


def test_the_search_finds_an_id_and_cycles_through_the_names(
    window: MainWindow,
) -> None:
    window.search.setText("#33")
    window.find_text()
    assert window.roll.selected_id() == ids.FIELD
    window.search.setText("u")
    found = []
    for _ in range(3):
        window.find_text()
        found.append(window.roll.selected_id())
    assert len(set(found)) == 3  # each Enter goes on to the next match
    window.search.setText("no object is named like this")
    window.find_text()
    assert window.statusBar().currentMessage().startswith("nothing is named")


# ---- the changes -------------------------------------------------------------------------------------


def test_a_change_through_the_window_changes_the_band_and_what_is_shown(
    window: MainWindow,
) -> None:
    rows = len(window.roll.band.rows if window.roll.band else [])
    result = window.editor.make(
        parent=ids.IMAGE, type=ids.MODULE, name="made in a test", hold=True
    )
    assert result.ok and result.id is not None
    assert window.roll.band is not None and len(window.roll.band.rows) == rows + 1
    assert window.a_undo.isEnabled() and not window.a_redo.isEnabled()
    window.go_to(result.id)
    assert "made in a test" in window.detail.title.text()
    window.undo()
    assert window.roll.index_of_id(result.id) is None
    assert window.a_redo.isEnabled()
    window.redo()
    assert window.roll.index_of_id(result.id) is not None
    assert analyst.check(window.editor.arena) == []


def test_the_make_dialog_asks_for_what_make_needs(
    window: MainWindow, app: QApplication
) -> None:
    window.go_to(ids.IMAGE)
    dialog = MakeDialog(window.editor, ids.IMAGE)
    assert dialog.parent_box.currentData() == ids.IMAGE
    assert dialog.type_box.currentData() == ids.MODULE
    assert (
        dialog.before_box.itemText(0) == "last" and dialog.before_box.count() >= 5
    )  # and the children
    dialog.name_edit.setText("typed")
    dialog.hold_box.setChecked(True)
    dialog.section_box.setCurrentIndex(dialog.section_box.findData(192))  # `original`
    assert dialog.section_box.itemText(0).startswith("the end of the band")
    assert [
        dialog.section_box.itemData(i) for i in range(dialog.section_box.count())
    ] == [
        None,
        255,
        192,
        160,
        128,
        96,
        80,
        64,
    ]
    dialog.payload_edit.setText("00 ff 10")
    values = dialog.values()
    assert (values.parent, values.type, values.name, values.hold) == (
        ids.IMAGE,
        ids.MODULE,
        "typed",
        True,
    )
    assert (values.weight, values.payload, values.before) == (
        192,
        b"\x00\xff\x10",
        None,
    )
    made = window.editor.make(
        parent=values.parent,
        type=values.type,
        name=values.name,
        hold=values.hold,
        weight=values.weight,
        payload=values.payload,
    )
    assert made.ok
    dialog.payload_edit.setText("not hex")
    dialog.check_and_accept()
    assert "not hex bytes" in dialog.error.text()
    dialog.payload_edit.setText("")
    dialog.name_edit.setText("x" * 300)
    dialog.check_and_accept()
    assert "255" in dialog.error.text()


def test_the_move_dialog_offers_holders_and_leaves_the_object_out(
    window: MainWindow,
) -> None:
    dialog = MoveDialog(window.editor, ids.UINT)
    targets = [dialog.target_box.itemData(i) for i in range(dialog.target_box.count())]
    assert ids.UINT not in targets and ids.TYPES in targets
    assert dialog.target_box.currentData() == ids.TYPES  # where it is now
    holder, before = dialog.values()
    assert (holder, before) == (ids.TYPES, None)


def test_a_refused_change_does_not_end_the_session(window: MainWindow) -> None:
    result = window.editor.release(ids.TYPES)
    assert not result.ok and "holds" in result.message
    assert window.editor.arena.object(ids.TYPES) is not None
    assert not window.a_undo.isEnabled()


# ---- the tabs ------------------------------------------------------------------------------------------


@pytest.mark.parametrize("tab", TABS)
def test_every_tab_draws(window: MainWindow, tab: str) -> None:
    window.tabs.setCurrentIndex(TABS.index(tab))
    QApplication.processEvents()
    image = pixels(window.tabs.currentWidget())
    assert image.width() > 100 and image.height() > 100
    assert has_colour(image, QColor(theme.PANEL), near=14) or has_colour(
        image, QColor(theme.BACKGROUND), near=14
    )


def test_the_sections_tab_lists_the_borders_with_their_room(window: MainWindow) -> None:
    window.tabs.setCurrentIndex(TABS.index("Sections"))
    table = window.sections.table
    assert [text(table, r, 0) for r in range(table.rowCount())] == [
        "core",
        "original",
        "changed",
        "state",
        "registers",
        "index",
        "temp",
        "open",
    ]
    assert (
        text(table, 3, 6) == "256 B"
    )  # `state`, whose room nothing took (the native code made `core` grow)


def test_the_band_menu_compacts_builds_and_drops_the_index_and_recovers(
    window: MainWindow,
) -> None:
    titles = [action.text() for action in window.menuBar().actions()]
    assert "Band" in titles
    window.compact_band(128)
    assert window.editor.arena.tight == 128
    assert "compact from weight 128" in window.statusBar().currentMessage()
    window.a_drop_index.trigger()
    assert window.editor.arena.index_at == 0
    window.a_build_index.trigger()
    assert window.editor.arena.index_at != 0
    window.a_recover.trigger()  # nothing to recover: said, not an error
    assert "nothing to recover" in window.statusBar().currentMessage()
    assert analyst.check(window.editor.arena) == []


def test_the_band_menu_is_off_for_a_band_that_is_attached_read_only(
    app: QApplication, tmp_path: Path
) -> None:
    with shared.create(tmp_path / "band", 1 << 15) as made:
        bootstrap.fill(made.arena)
        bootstrap.fill_image(made.arena)
    shown = MainWindow(Editor.attach(tmp_path / "band"))
    try:
        for action in (
            shown.a_compact,
            shown.a_build_index,
            shown.a_drop_index,
            shown.a_recover,
        ):
            assert not action.isEnabled()
    finally:
        shown.close()


def test_the_native_tab_lists_the_machine_and_its_functions(window: MainWindow) -> None:
    window.tabs.setCurrentIndex(TABS.index("Native"))
    top = window.native.tree.topLevelItem(0)
    assert (
        top is not None and top.text(0).startswith("x86_64") and top.childCount() == 2
    )


def test_the_laws_tab_says_every_law_holds_and_names_a_broken_one(
    window: MainWindow,
) -> None:
    window.tabs.setCurrentIndex(TABS.index("Laws"))
    assert "Every law holds" in window.laws.summary.text()
    types = window.editor.arena.object(ids.TYPES)
    assert types is not None
    types.set_word("identity_next", 9999)  # the circle of the ids no longer closes
    window.laws.reload(window.editor.band)
    assert "finding" in window.laws.summary.text() and window.laws.table.rowCount() >= 1


def test_the_module_tree_opens_by_its_rings(window: MainWindow) -> None:
    window.tabs.setCurrentIndex(TABS.index("Modules"))
    root = window.modules.tree.topLevelItem(0)
    assert root is not None and root.text(0).startswith("(root)")
    pymergetic = root.child(0)
    assert pymergetic is not None and pymergetic.text(0).startswith("pymergetic")
    rxf = pymergetic.child(0)
    assert rxf is not None
    types_item = rxf.child(0)
    assert types_item is not None and types_item.text(0).startswith("types")
    types_item.setExpanded(True)
    names = [child.text(0).split()[0] for child in children(types_item)]
    assert names[:3] == ["type", "module", "root"]


def test_the_types_tab_shows_bases_fields_and_instances(window: MainWindow) -> None:
    window.tabs.setCurrentIndex(TABS.index("Types"))
    tree = window.types.tree
    first = tree.topLevelItem(0)
    assert first is not None and first.text(0).startswith("type")
    texts: list[str] = []

    def walk(item: QTreeWidgetItem) -> None:
        texts.append(item.text(0))
        for child in children(item):
            walk(child)

    walk(first)
    assert any(t.startswith("field bases: id") for t in texts)
    assert any(t.startswith("x86_64") for t in texts)  # a machine under `intrinsic`


# ---- what the picture says --------------------------------------------------------------------------------


def test_the_colours_of_the_kinds_are_on_the_roll(window: MainWindow) -> None:
    window.go_to(
        ids.CORE
    )  # a border and the end of the type library in front of it are in view
    QApplication.processEvents()
    image = pixels(window.roll.viewport())
    border = theme.KIND_COLOUR[Kind.BORDER]
    assert has_colour(image, border, near=40)  # the bar of the border
    assert has_colour(
        image, theme.KIND_COLOUR[Kind.MODULE], near=10
    )  # the square of a module
    assert has_colour(image, theme.KIND_COLOUR[Kind.TYPE], near=10)


def test_a_step_of_the_scroll_paints_only_the_rows_that_came_into_view(
    window: MainWindow, monkeypatch: pytest.MonkeyPatch
) -> None:
    """The pixels that are there are moved, and the rows that appear are painted: on a screen that is reached over
    the network, every row painted again is sent again, and that was what made the scroll slow."""
    roll = window.roll
    window.tabs.setCurrentIndex(0)
    QApplication.processEvents()
    bar = roll.verticalScrollBar()
    bar.setValue(0)
    QApplication.processEvents()
    painted: list[int] = []
    original = roll._paint_row
    monkeypatch.setattr(
        roll,
        "_paint_row",
        lambda painter, index, rect, selected: (
            painted.append(index),
            original(painter, index, rect, selected),
        )[1],
    )
    shown = roll.visible_range()[1] - roll.visible_range()[0] + 1
    assert shown > 10
    for _ in range(5):
        bar.setValue(bar.value() + ROW)  # one row
        QApplication.processEvents()
    assert 0 < len(painted) <= 5 * 3, (
        len(painted),
        shown,
    )  # not the 5 * shown rows of a full repaint


def test_the_strip_paints_again_only_where_the_window_of_the_roll_was_and_is(
    window: MainWindow, monkeypatch: pytest.MonkeyPatch
) -> None:
    strip = window.strip
    window.roll.verticalScrollBar().setValue(0)
    QApplication.processEvents()
    areas: list[int] = []
    original = strip.update

    def record(*args: object) -> None:
        if args and hasattr(args[0], "width"):
            rect = args[0]
            areas.append(rect.width() * rect.height())  # type: ignore[attr-defined]
        original(*args)  # type: ignore[arg-type]

    monkeypatch.setattr(strip, "update", record)
    window.roll.verticalScrollBar().setValue(
        window.roll.verticalScrollBar().value() + 3 * ROW
    )
    QApplication.processEvents()
    assert areas and max(areas) < strip.width() * strip.height() // 2, areas


def test_the_strip_shows_the_borders_as_lines(window: MainWindow) -> None:
    image = pixels(window.strip)
    assert has_colour(image, theme.KIND_COLOUR[Kind.BORDER], near=6)


def test_the_bytes_are_in_the_colour_of_what_they_are(window: MainWindow) -> None:
    window.go_to(ids.U8)
    image = pixels(window.detail.bytes)
    for part in ("gate", "word", "context", "name"):
        colour = theme.PART_COLOUR[part].lighter(125)
        assert has_colour(image, colour, near=70), part


def test_the_whole_window_is_drawn(window: MainWindow, tmp_path: Path) -> None:
    out = tmp_path / "window.png"
    assert window.grab().save(str(out))
    assert out.stat().st_size > 20_000


# ---- following a band that someone else writes ---------------------------------------------------------------


@pytest.fixture
def segment(tmp_path: Path) -> Iterator[Path]:
    root = Path("/dev/shm") if Path("/dev/shm").is_dir() else tmp_path
    path = root / f"rxf-window-{uuid.uuid4().hex}"
    yield path
    path.unlink(missing_ok=True)


def test_an_attached_window_follows_the_writer(
    app: QApplication, segment: Path
) -> None:
    writer = shared.create(segment, 1 << 16)
    bootstrap.fill(writer.arena)
    bootstrap.fill_image(writer.arena)
    _app, shown = run(Editor.new(1 << 16))
    shown.attach_file(str(segment))  # read-only, and it follows the writer
    assert shown.live.isActive() and not shown.editor.writable
    rows = len(shown.editor.band.rows)
    made = writer.arena.make(parent=ids.IMAGE, type=ids.MODULE, name="seen live")
    shown.poll()
    assert len(shown.editor.band.rows) == rows + 1
    assert shown.roll.index_of_id(made) is not None
    assert "read-only" in shown.summary.text()
    assert not shown.a_make.isEnabled()
    shown.close()
    writer.close()
