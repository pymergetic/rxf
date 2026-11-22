"""What the viewer shows of a band, and what it can do to one (the parts that are not Qt).

The model reads the band through the views: one row per object in the order of the bytes, the sections of the
borders, the links of an object, and the runs of the bytes of one object. The editor makes, moves and releases
through the doors and remembers the bytes before each change. These tests hold both to the arena they read.
"""

from __future__ import annotations

import itertools
import random
import uuid
from collections.abc import Iterator
from pathlib import Path

import build_ext
import pytest

build_ext.build()

from pymergetic.rxf import analyst, bootstrap, ids, native, shared
from pymergetic.rxf.viewer.editor import Editor
from pymergetic.rxf.viewer.model import Band, Kind
from tests.rxf_seeds import seeds


@pytest.fixture
def band() -> Band:
    return Band(bootstrap.new_arena(1 << 16))


def kinds(band: Band) -> dict[Kind, int]:
    return {kind: sum(1 for row in band.rows if row.kind is kind) for kind in Kind}


# ---- the rows ----------------------------------------------------------------------------------


def test_one_row_per_object_in_the_order_of_the_bytes(band: Band) -> None:
    arena = band.arena
    assert [row.at for row in band.rows] == [v.at for v in arena.objects()]
    assert sum(row.size for row in band.rows) == arena.frontier
    live = [row.id for row in band.rows if row.id is not None]
    assert sorted(live) == list(
        range(58)
    )  # the fields stand before the borders, so the ids are no order of the bytes
    assert band.rows[0].kind is Kind.ROOT and band.rows[0].id == 0


def test_every_kind_is_told_apart(band: Band) -> None:
    counts = kinds(band)
    assert counts[Kind.ROOT] == 1
    assert counts[Kind.MODULE] == 7  # pymergetic rxf types uint int float image
    assert counts[Kind.BORDER] == 7
    assert counts[Kind.FIELD] == 16
    assert counts[Kind.RESERVE] == 7  # the rooms in front of the borders
    assert counts[Kind.HOLE] == 0
    assert counts[Kind.TYPE] == 27  # `type` itself and the base types
    assert band.by_id[ids.TYPE].kind is Kind.TYPE
    assert band.by_id[ids.INTRINSIC].kind is Kind.TYPE
    assert band.by_id[ids.FIELD].kind is Kind.TYPE


def test_a_released_object_is_a_hole_and_the_register_is_told(band: Band) -> None:
    arena = band.arena
    first = arena.make(parent=ids.IMAGE, type=ids.MODULE, name="a")
    arena.make(parent=ids.IMAGE, type=ids.MODULE, name="b")
    arena.release(first)
    band.refresh()
    assert kinds(band)[Kind.HOLE] == 1  # a hole between objects, not a reserve
    assert kinds(band)[Kind.REGISTER] == 1
    register = next(row for row in band.rows if row.kind is Kind.REGISTER)
    assert register.name == "free ids" and register.parent == 0


def test_intrinsics_are_found_by_the_base_of_their_type() -> None:
    arena = bootstrap.new_arena(1 << 16)
    native.fill(arena, {"caps_at": bytes(40), "layout": bytes(100)})
    band = Band(arena)
    functions = [row for row in band.rows if row.kind is Kind.INTRINSIC]
    assert [row.name for row in functions] == ["caps_at", "layout"]
    assert {row.type_name for row in functions} == {"intrinsic"}
    kind = band.by_id[functions[0].type_id or 0]
    assert kind.kind is Kind.TYPE and kind.name == "intrinsic"
    assert (
        kind.id != ids.INTRINSIC
    )  # the type of the machine, not the base type of the bootstrap
    assert (
        band.by_id[kind.parent or 0].name == "x86_64"
    )  # it stands in the module of the machine


def test_a_position_finds_the_row_that_covers_it(band: Band) -> None:
    for row in band.rows:
        assert band.row_at(row.at) is row
        assert band.row_at(row.at + row.size - 1) is row
    assert band.row_at(band.arena.frontier) is None


def test_the_path_names_the_way_from_the_root(band: Band) -> None:
    assert band.path(ids.U8) == "pymergetic/rxf/types/uint/u8"
    assert band.path(0) == ""
    assert band.title(ids.U8) == "u8 (9)"
    assert band.title(9999) == "#9999"


# ---- the sections --------------------------------------------------------------------------------


def test_the_borders_make_the_sections(band: Band) -> None:
    sections = band.sections
    assert [(s.name, s.weight) for s in sections] == [
        ("core", 255),
        ("original", 192),
        ("changed", 160),
        ("state", 128),
        ("registers", 96),
        ("index", 80),
        ("temp", 64),
        ("open", None),
    ]
    # the room of `original` is what the fields of the base types left of it; the room of `core` is a tenth of it
    assert [s.room for s in sections] == [336, 232, 256, 256, 256, 256, 256, 0]
    assert (
        sections[0].objects == 34
        and sections[1].objects == 16
        and sections[-1].objects == 0
    )  # the bootstrap (the type library and the image); the 16 fields; nothing behind the borders
    # each section is the bytes between two borders, and the bytes of the section are its objects and its room
    for section in sections:
        assert section.used + section.room <= section.end - section.start
    assert sections[0].start == band.rows[0].size
    assert sections[-1].end == band.arena.frontier
    assert [row.section for row in band.rows if row.kind is Kind.BORDER] == [
        0,
        1,
        2,
        3,
        4,
        5,
        6,
    ]


def test_a_weighted_object_shows_in_its_section(band: Band) -> None:
    arena = band.arena
    made = arena.make(
        parent=ids.IMAGE, type=ids.MODULE, name="heavy", words={"alloc_weight": 224}
    )
    band.refresh()
    row = band.by_id[made]
    assert (row.section, row.weight) == (1, 224)  # `original`, the second
    assert band.sections[1].objects == 17
    assert band.sections[1].room < 232  # it took some of the reserve


# ---- the links -------------------------------------------------------------------------------------


def labels(band: Band, id: int) -> dict[str, list[int]]:
    out: dict[str, list[int]] = {}
    for link in band.links(id):
        out.setdefault(link.label, []).append(link.target)
    return out


def test_a_type_links_to_its_ring_its_bases_its_fields_and_its_instances(
    band: Band,
) -> None:
    got = labels(band, ids.FIELD)
    assert got["parent"] == [ids.TYPES]
    assert got["base"] == [ids.TYPE]
    assert got["child"] == [55, 56, 57]  # kind position run
    assert got["instance"] == list(
        range(42, 58)
    )  # the sixteen fields of the base types
    assert got["previous id"] == [ids.INTRINSIC] and got["next id"] == [ids.IMAGE]
    derived = labels(band, ids.TYPE)["derived"]
    assert ids.MODULE in derived and ids.FIELD in derived


def test_a_field_links_to_the_type_it_describes(band: Band) -> None:
    got = labels(band, 42)  # bases
    assert got["describes"] == [ids.TYPE]
    assert got["type"] == [ids.FIELD]


def test_an_id_word_that_the_schema_names_is_a_link(band: Band) -> None:
    arena = band.arena
    arena.release(arena.make(parent=ids.IMAGE, type=ids.MODULE, name="gone"))
    band.refresh()
    register = next(row.id for row in band.rows if row.kind is Kind.REGISTER)
    assert register is not None
    assert labels(band, 0)["word free_ids"] == [register]
    assert band.context_named(0)["free_ids"] == register


def test_a_section_links_to_the_border_that_ends_it(band: Band) -> None:
    assert labels(band, ids.U8)["section ends at"] == [ids.CORE]
    assert "section ends at" not in labels(band, ids.CORE)


# ---- the bytes --------------------------------------------------------------------------------------


def assert_tiles(band: Band, row_at: int, size: int) -> None:
    spans = band.spans(row_at)
    assert spans[0].start == 0 and spans[-1].end == size
    for before, after in itertools.pairwise(spans):
        assert before.end == after.start, (row_at, before, after)
    assert all(span.end > span.start for span in spans)


def test_the_runs_of_every_object_tile_its_bytes_exactly(band: Band) -> None:
    for row in band.rows:
        assert_tiles(band, row.at, row.size)


def test_the_runs_carry_the_words_and_the_context(band: Band) -> None:
    spans = band.spans(band.arena.locate(ids.BORDER) or 0)
    words = {span.label: span.value for span in spans if span.part == "word"}
    view = band.arena.object(ids.BORDER)
    assert view is not None
    assert words == {name: view.word(name) for name in words}
    assert words["identity_me"] == ids.BORDER
    context = [span.value for span in spans if span.part == "context"]
    assert context == view.context
    parts = [span.part for span in spans]
    assert parts[:2] == ["gate", "caps"] and parts[-2:] == ["name", "padding"]
    caps = [span for span in spans if span.part == "caps"]
    assert [span.index for span in caps] == [
        n for n in range(1, 6) if view.gate >> n & 1
    ]  # gate bit n names caps byte n, in the order of the bytes


def test_the_bytes_of_an_object_are_its_own(band: Band) -> None:
    row = band.by_id[ids.U8]
    raw = band.bytes_of(row.at, row.size)
    assert len(raw) == row.size and raw[0] == band.arena.at(row.at).gate
    assert raw.rstrip(bytes(1)).endswith(b"u8")  # the name, then the padding


@pytest.mark.parametrize("seed", seeds(6))
def test_a_random_band_is_read_whole(seed: int) -> None:
    rng = random.Random(seed)
    arena = bootstrap.new_arena(1 << 18)
    holders = [0, ids.TYPES, ids.IMAGE]
    for step in range(120):
        made = arena.make(
            parent=rng.choice(holders),
            type=rng.choice([ids.MODULE, ids.TYPE, ids.U8]) if step % 3 else None,
            name=bytes(
                rng.randrange(97, 123) for _ in range(rng.choice([0, 1, 7, 20]))
            ),
            payload=bytes(rng.randrange(256) for _ in range(rng.choice([0, 3, 40])))
            if step % 4 == 0
            else None,
            hold=step % 7 == 0,
        )
        if step % 7 == 0:
            holders.append(made)
    band = Band(arena)
    assert sum(row.size for row in band.rows) == arena.frontier
    for row in band.rows:
        assert_tiles(band, row.at, row.size)
        if row.id is not None:
            band.links(row.id)
    assert analyst.check(arena) == []


# ---- where an object is, when the three orders no longer agree ---------------------------------------------------------


def scrambled(seed: int = 7, steps: int = 70) -> Editor:
    """A band after many makes, releases and moves: ids are given again, holes are left, objects hang elsewhere
    than they were made, so the order of the bytes, of the ids and of the rings are three different orders."""
    rng = random.Random(seed)
    editor = Editor.new(1 << 18)
    native.fill(editor.arena, {"caps_at": bytes(40), "layout": bytes(120)})
    holders = [ids.IMAGE, ids.TYPES]
    made: list[int] = []
    for _ in range(steps):
        chance = rng.random()
        if chance < 0.55 or not made:
            hold = rng.random() < 0.35
            name = rng.choice(["util", "net", "core", "ui", "io", "x", "y", "tmp"])
            result = editor.make(
                parent=rng.choice(holders), type=ids.MODULE, name=name, hold=hold
            )
            if result.ok and result.id is not None:
                made.append(result.id)
                if hold:
                    holders.append(result.id)
        elif chance < 0.8:
            victim = rng.choice(made)
            if editor.release(victim).ok:
                made.remove(victim)
                if victim in holders:
                    holders.remove(victim)
        else:
            editor.move(rng.choice(made), rng.choice(holders))
    return editor


def test_in_a_band_made_in_order_every_line_hangs_under_the_lines_above_it() -> None:
    plain = Band(bootstrap.new_arena(1 << 16, with_schema=False))
    assert all(plain.hangs_under_above(index) for index in range(len(plain.rows)))


def test_the_fields_of_the_schema_stand_behind_the_types_they_hang_under(
    band: Band,
) -> None:
    """The first field of each type stands far from its type (they all stand together, in the room of `original`), and
    the border that ends that section hangs under the image, which is far above: those lines say where they hang."""
    stray = [
        (row.name, band.by_id[row.parent or 0].name)
        for index, row in enumerate(band.rows)
        if not band.hangs_under_above(index)
    ]
    assert stray == [
        ("count", "type"),
        ("equipment", "border"),
        ("limit", "root"),
        ("kind", "field"),
        ("original", "image"),
    ]


def test_in_a_scrambled_band_some_lines_hang_somewhere_else() -> None:
    band = scrambled().band
    stray = [
        row for index, row in enumerate(band.rows) if not band.hangs_under_above(index)
    ]
    assert len(stray) > 5  # the order of the bytes no longer says where they hang
    assert all(row.id is not None and row.parent is not None for row in stray)


def test_the_ids_the_bytes_and_the_rings_are_three_orders_in_a_scrambled_band() -> None:
    editor = scrambled()
    band = editor.band
    by_bytes = [row.id for row in band.rows if row.id is not None]
    assert by_bytes != sorted(
        by_bytes
    )  # ids were given again: not in the order of the ids
    ring_order: list[int] = []

    def walk(id: int) -> None:
        ring_order.append(id)
        if editor.holds(id):
            for child in editor.arena.children(id):
                walk(child)

    walk(0)
    assert ring_order != by_bytes  # and not the order of the tree
    assert sorted(ring_order) == sorted(by_bytes)  # but the same objects


def test_the_path_is_the_way_down_by_the_rings_whatever_the_position(
    band: Band,
) -> None:
    assert band.ancestors(ids.U8) == [
        ids.PYMERGETIC,
        ids.RXF,
        ids.TYPES,
        ids.UINT,
        ids.U8,
    ]
    assert band.ancestors(0) == []
    scrambled_band = scrambled().band
    for row in scrambled_band.rows:
        if row.id is None or row.id == 0:
            continue
        chain = scrambled_band.ancestors(row.id)
        assert (
            chain[-1] == row.id and scrambled_band.by_id[chain[0]].parent == 0
        )  # it starts under the root
        parents = [scrambled_band.by_id[i].parent for i in chain]
        assert parents[1:] == chain[:-1]  # each is the child of the one before


def test_a_name_that_is_not_unique_is_told_by_where_it_hangs() -> None:
    band = scrambled().band
    repeated = [
        row for row in band.rows if row.id is not None and not band.is_unique(row.id)
    ]
    assert repeated and all(row.name for row in repeated)
    row = repeated[0]
    assert row.id is not None
    assert f"#{row.id}" in band.label(row.id) and " in " in band.label(row.id)
    assert band.label(ids.PYMERGETIC) == "pymergetic #1"


def test_the_siblings_are_the_ring_of_the_parent(band: Band) -> None:
    assert band.siblings(ids.U16) == [ids.U8, ids.U16, ids.U32, ids.U64]
    assert band.siblings(0) == [0]


# ---- the lock and the extension of the gate --------------------------------------------------------------------------


def test_a_locked_object_is_a_locked_row_and_the_bytes_say_so(band: Band) -> None:
    view = band.arena.object(ids.U8)
    assert view is not None and not band.by_id[ids.U8].locked
    assert view.try_lock()
    band.refresh()
    assert band.by_id[ids.U8].locked and not band.by_id[ids.U16].locked
    assert [row.id for row in band.rows if row.locked] == [ids.U8]
    assert_tiles(
        band, band.by_id[ids.U8].at, band.by_id[ids.U8].size
    )  # the runs are the same
    view.unlock()
    band.refresh()
    assert not any(row.locked for row in band.rows)


def test_the_extension_bytes_are_a_run_of_their_own(band: Band) -> None:
    made = band.arena.make(
        parent=ids.IMAGE,
        type=ids.MODULE,
        name="wide",
        words={"role_20": 5, "role_39": 7, "magic": 3},
    )
    band.refresh()
    row = band.by_id[made]
    spans = band.spans(row.at)
    assert_tiles(band, row.at, row.size)
    parts = [span.part for span in spans]
    assert parts[0] == "gate"
    assert parts[1 : parts.index("ext")] == ["caps"] * parts[1:].index("ext")
    extension = [span for span in spans if span.part == "ext"]
    assert [span.index for span in extension] == [
        1,
        2,
        3,
        4,
    ]  # roles 20 and 39 need four extension bytes, one run each
    assert extension[-1].end - extension[0].start == 4
    words = {span.label: span.value for span in spans if span.part == "word"}
    assert (words["magic"], words["role_20"], words["role_39"]) == (3, 5, 7)
    assert list(words)[-3:] == [
        "magic",
        "role_20",
        "role_39",
    ]  # in the order of the roles, the extension last


# ---- the editor ---------------------------------------------------------------------------------------


def test_a_made_object_is_a_row_and_undo_writes_the_old_bytes_back() -> None:
    editor = Editor.new(1 << 16)
    before = editor.arena.bytes()
    rows = len(editor.band.rows)
    seen: list[int] = []
    editor.listen(lambda: seen.append(len(editor.band.rows)))
    made = editor.make(parent=ids.IMAGE, type=ids.MODULE, name="new", hold=True)
    assert made.ok and made.id is not None
    assert (
        len(editor.band.rows) == rows + 1 and editor.band.by_id[made.id].name == "new"
    )
    assert editor.can_undo and not editor.can_redo
    assert editor.undo()
    assert editor.arena.bytes() == before and len(editor.band.rows) == rows
    assert editor.can_redo
    assert editor.redo()
    assert editor.band.by_id[made.id].name == "new"
    assert seen == [rows + 1, rows, rows + 1]
    assert analyst.check(editor.arena) == []


def test_undo_goes_back_over_several_changes_and_a_new_change_ends_redo() -> None:
    editor = Editor.new(1 << 16)
    start = editor.arena.bytes()
    a = editor.make(parent=ids.IMAGE, type=ids.MODULE, name="a", hold=True).id
    b = editor.make(parent=ids.IMAGE, type=ids.MODULE, name="b").id
    assert a is not None and b is not None
    assert editor.move(b, a).ok
    assert editor.release(b).ok
    for _ in range(4):
        assert editor.undo()
    assert not editor.undo() and editor.arena.bytes() == start
    assert editor.redo()
    editor.make(parent=ids.IMAGE, type=ids.MODULE, name="c")
    assert not editor.can_redo


def test_a_refusal_says_the_door_and_the_reasons_and_changes_nothing() -> None:
    editor = Editor.new(1 << 16)
    before = editor.arena.bytes()
    released = editor.release(ids.TYPES)
    assert not released.ok
    assert "invalid" in released.message and "holds" in released.message
    in_use = editor.release(ids.MODULE)
    assert not in_use.ok and "have it as their type" in in_use.message
    assert "never released" in editor.release(0).message
    cycle = editor.move(ids.TYPES, ids.UINT)
    assert not cycle.ok and "inside the object" in cycle.message
    leaf = editor.move(ids.U8, ids.U16)
    assert not leaf.ok and "does not hold" in leaf.message
    flat = editor.make(parent=ids.U8, type=ids.MODULE, name="x")
    assert not flat.ok and "does not hold" in flat.message
    assert editor.arena.bytes() == before
    assert not editor.can_undo  # a refusal is no change


def test_a_band_with_no_room_for_a_section_to_grow_says_so() -> None:
    editor = Editor.new(1 << 16)
    taken = 0
    while True:
        result = editor.make(
            parent=ids.IMAGE, type=ids.MODULE, name=f"w{taken}", weight=224
        )
        if not result.ok:
            break
        taken += 1
    # the section grows into the room behind it, until the band has none: only then is it refused
    assert (
        taken > 100
        and "no_space" in result.message
        and "no room left" in result.message
    )


def test_the_editor_compacts_and_the_change_can_be_undone() -> None:
    editor = Editor.new(1 << 16)
    before = editor.arena.bytes()
    result = editor.compact(128)
    assert result.ok and "bytes freed" in result.message
    assert editor.arena.tight == 128
    assert analyst.check(editor.arena) == []
    assert editor.undo()
    assert editor.arena.bytes() == before and editor.arena.tight == 0


def test_the_editor_builds_and_drops_the_index() -> None:
    editor = Editor.new(1 << 16)
    assert editor.arena.index_at != 0
    assert editor.drop_index().ok and editor.arena.index_at == 0
    assert editor.band.rows and not any(
        row.kind is Kind.INDEX for row in editor.band.rows
    )
    built = editor.build_index()
    assert built.ok and "made" in built.message and editor.arena.index_at != 0
    assert any(row.kind is Kind.INDEX for row in editor.band.rows)
    again = editor.build_index()
    assert again.ok and "written again" in again.message
    assert (
        editor.undo() and editor.arena.index_at != 0
    )  # back to the band that had the index


def test_recover_says_when_there_is_nothing_to_recover_and_refuses_a_read_only_band(
    tmp_path: Path,
) -> None:
    editor = Editor.new(1 << 16)
    quiet = editor.recover()
    assert quiet.ok and "nothing to recover" in quiet.message
    where = editor.save(tmp_path / "band.rxf")
    with shared.create(tmp_path / "shared", 1 << 15) as made:
        bootstrap.fill(made.arena)
    attached = Editor.attach(tmp_path / "shared")  # read-only
    refused = attached.recover()
    assert not refused.ok and "read-only" in refused.message
    assert not attached.compact(128).ok
    assert where.exists()
    attached.close()


def test_a_compact_image_has_no_room_in_its_tight_sections_and_opens_like_any_band(
    tmp_path: Path,
) -> None:
    editor = Editor.new(1 << 16)
    for i in range(10):
        made = editor.make(parent=ids.IMAGE, type=ids.MODULE, name=f"x{i}", weight=224)
        assert made.id is not None
        editor.release(made.id)
    loose = editor.save(tmp_path / "loose.rxf")
    tight = editor.save(tmp_path / "tight.rxf", compact=128, index=False)
    again = Editor.open(tight)
    assert analyst.check(again.arena) == []
    assert again.arena.tight == 128  # the image says which sections are tight
    assert again.arena.index_at != 0  # and the band built its index when it started
    rooms = {section.name: section.room for section in again.band.sections}
    assert rooms["original"] == rooms["changed"] == rooms["state"] == 0
    assert editor.band.sections[0].room > 0  # the band that saved it kept its holes
    # the room is moved behind the tight sections, so the file is as long, until every section is tight
    assert tight.stat().st_size <= loose.stat().st_size
    everything = editor.save(tmp_path / "all.rxf", compact=1, index=False)
    assert everything.stat().st_size < loose.stat().st_size


def test_a_file_is_saved_and_opened_again(tmp_path: Path) -> None:
    editor = Editor.new(1 << 16)
    editor.make(parent=ids.IMAGE, type=ids.MODULE, name="kept")
    where = editor.save(tmp_path / "band.rxf")
    again = Editor.open(where)
    assert [r.name for r in again.band.rows] == [r.name for r in editor.band.rows]
    assert again.make(
        parent=ids.IMAGE, type=ids.MODULE, name="more"
    ).ok  # there is room behind the bytes
    assert again.save() == where
    with pytest.raises(ValueError, match="no file"):
        Editor.new(1 << 15).save()


@pytest.fixture
def segment(tmp_path: Path) -> Iterator[Path]:
    root = Path("/dev/shm") if Path("/dev/shm").is_dir() else tmp_path
    path = root / f"rxf-viewer-{uuid.uuid4().hex}"
    yield path
    path.unlink(missing_ok=True)


def test_an_attached_band_follows_the_writer_and_a_reader_cannot_change_it(
    segment: Path,
) -> None:
    writer = shared.create(segment, 1 << 16)
    bootstrap.fill(writer.arena)
    bootstrap.fill_image(writer.arena)
    reader = Editor.attach(segment)
    assert not reader.writable
    rows = len(reader.band.rows)
    writer.arena.make(parent=ids.IMAGE, type=ids.MODULE, name="live")
    reader.refresh()
    assert len(reader.band.rows) == rows + 1
    refused = reader.make(parent=ids.IMAGE, type=ids.MODULE, name="no")
    assert not refused.ok and "read-only" in refused.message
    assert not reader.undo()
    # attached for writing, undo goes back inside the shared memory
    mover = Editor.attach(segment, writable=True)
    before = mover.arena.bytes()
    assert mover.make(parent=ids.IMAGE, type=ids.MODULE, name="shared").ok
    assert writer.arena.find(ids.IMAGE, "shared") is not None
    assert mover.undo() and writer.arena.find(ids.IMAGE, "shared") is None
    assert mover.arena.bytes() == before
    assert analyst.check(writer.arena) == []
    reader.close()
    mover.close()
