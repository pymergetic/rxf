"""Round K1 — the multi-table save: the C seats and the book band.

The seats law (docs/specs/architecture/intrinsics.md): every door
proves on every seat. The multi-table save's C seat
(tests/rxf_c/multi_table.c): a 512-pair root with 601 objects
saturates honestly, the second alloc table (1024 pairs) rides the
frontier, the ring closes, lookup/find/walk answer across both
tables, the re-save is idempotent, and the doubling law grows the
third table (2048 pairs).

The book band (the D2 workaround relaxed): the seed and all six
chapters in ONE band — the whole book loads (id-index.md's
growth law carries the pairs past any single table).
"""

from __future__ import annotations

import shutil
import subprocess
import tempfile
from pathlib import Path

import pytest

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
SRC = ROOT / "src" / "pymergetic" / "rxf"

# the caps bits the M2 tests write (types/object.h)
C2_ME = 0x01
C2_INDEX_SIZE = 0x10
C2_INDEX_COUNT = 0x20
C2_INDEX_PREV = 0x40
C2_INDEX_NEXT = 0x80
C3_BAG_HEAD = 0x01
C3_BAG_COUNT = 0x02
C6_BORDER_WEIGHT = 0x01
C6_WORLD_MINT = 0x10
C6_WORLD_SIZE = 0x08
C6_MAGIC = 0x80
MAGIC = 0x216A6230667872

C11_FLAGS = [
    "-std=c11",
    "-Wall",
    "-Wextra",
    "-Werror",
    "-Wconversion",
    "-Wshadow",
    "-Wpedantic",
]
CPP20_FLAGS = [
    "-std=c++20",
    "-Wall",
    "-Wextra",
    "-Werror",
    "-Wconversion",
    "-Wshadow",
    "-Wpedantic",
]

UNITS = [
    SRC / "intrinsic" / "core" / "measure.c",
    SRC / "intrinsic" / "core" / "word_get.c",
    SRC / "intrinsic" / "core" / "word_set.c",
    SRC / "intrinsic" / "core" / "len_get.c",
    SRC / "intrinsic" / "core" / "bytes_get.c",
    SRC / "intrinsic" / "core" / "bytes_set.c",
    SRC / "intrinsic" / "core" / "find.c",
    SRC / "intrinsic" / "core" / "make.c",
    SRC / "intrinsic" / "core" / "call.c",
    SRC / "intrinsic" / "band" / "open.c",
    SRC / "intrinsic" / "band" / "walk.c",
    SRC / "intrinsic" / "band" / "write.c",
    SRC / "intrinsic" / "band" / "save.c",
    SRC / "intrinsic" / "index" / "lookup.c",
    SRC / "intrinsic" / "index" / "next.c",
    SRC / "intrinsic" / "index" / "build.c",
]


def build_and_run(compiler_path: str, flags: list[str]) -> None:
    with tempfile.TemporaryDirectory() as build_dir:
        binary = Path(build_dir) / "multi_table"
        cmd = [
            compiler_path,
            *flags,
            f"-I{ROOT / 'src'}",
            str(HERE / "rxf_c" / "multi_table.c"),
            *map(str, UNITS),
            "-o",
            str(binary),
        ]
        done = subprocess.run(cmd, capture_output=True, text=True, check=False)
        assert done.returncode == 0, (
            f"build failed:\n{done.stderr}"
        )
        run = subprocess.run([str(binary)], capture_output=True, text=True, check=False)
        assert run.returncode == 0, (
            f"the multi-table seat failed:\n{run.stdout}\n{run.stderr}"
        )
        assert "all samples pass" in run.stdout, run.stdout


def test_the_multi_table_c11_seat() -> None:
    """The growth law in C: saturate, lay, ring, read, re-save, double."""
    gcc = shutil.which("gcc")
    if gcc is None:
        pytest.skip("gcc is not installed")
    build_and_run(gcc, C11_FLAGS)


def test_the_multi_table_cpp20_seat() -> None:
    """The same seat under C++20 (the strict flags, the shared units)."""
    gxx = shutil.which("g++")
    if gxx is None:
        pytest.skip("g++ is not installed")
    build_and_run(gxx, CPP20_FLAGS)


# ---------------------------------------------------------------------------
# the python seat: the book band (the D2 workaround relaxed)


def test_the_whole_book_loads_on_one_band() -> None:
    """THE BOOK BAND (round K1): the seed and all six chapters on
    ONE band — the D2 one-chapter-per-band workaround relaxes.
    The builder (tools/apidoc/lower_chapters.build_book_band) lays
    the docs tree, lowers every chapter, saves between the rounds;
    the proof walks the answer: every chapter module resolves by
    its dotted path and by lookup, the chapters' bag orders hold,
    and the walk sees every object (world.mint's answer names the
    ids the band holds)."""
    import sys

    for extra in (str(ROOT / "tests"), str(ROOT / "tools")):
        if extra not in sys.path:
            sys.path.insert(0, extra)

    from pymergetic.rxf.intrinsic.band import walk as band_walk
    from pymergetic.rxf.intrinsic.core import find, word_get
    from pymergetic.rxf.intrinsic.index import lookup
    from tools.apidoc.lower_chapters import CHAPTERS, build_book_band

    bb, chapter_ids = build_book_band()

    # the world words: the band freezes at world.size
    world_size = word_get(bb, 0, 6, 0x08)
    assert world_size > 0

    # every chapter resolves by its dotted path AND by lookup
    for name in CHAPTERS:
        cid = chapter_ids[name]
        off = find(bb, f"pymergetic.rxf.docs.api.{name}".encode())
        assert off is not None, f"{name}: the chapter module hangs in the tree"
        assert off == lookup(bb, cid), f"{name}: find and lookup agree"

    # the chapter modules ride the api module's bag, in book order
    api_off = find(bb, b"pymergetic.rxf.docs.api")
    assert api_off is not None
    head = word_get(bb, api_off, 3, 0x01)  # C3_BAG_HEAD
    assert head == chapter_ids[CHAPTERS[0]]
    count = word_get(bb, api_off, 3, 0x02)  # C3_BAG_COUNT
    assert count == len(CHAPTERS)

    # the walk: every object the band holds, gate to gate
    steps = band_walk(bb, world_size)
    assert steps is not None
    walked_ids = [s["id"] for s in steps if s["id"] is not None]
    # every chapter object's id resolves (the lowered families)
    for name in CHAPTERS:
        cid = chapter_ids[name]
        assert cid in walked_ids, f"{name}: the module rides the walk"
    assert len(steps) > 700, f"the book is whole: {len(steps)} objects"


def test_the_tables_carry_the_root_saturation_honestly() -> None:
    """The root's own room saturates first (id-index.md): a band
    whose pairs pass the root's table rides the second table —
    proven here through the python seat on a band built with the
    floor's own doors (make/write/save), the 512-pair root the
    law names."""
    import sys

    for extra in (str(ROOT / "tests"), str(ROOT / "tools")):
        if extra not in sys.path:
            sys.path.insert(0, extra)

    from pymergetic.rxf.intrinsic.band import save as band_save
    from pymergetic.rxf.intrinsic.band import walk as band_walk
    from pymergetic.rxf.intrinsic.band import write as band_write
    from pymergetic.rxf.intrinsic.core import make, word_get
    from pymergetic.rxf.intrinsic.index import lookup

    C2_ME = 0x01
    C2_INDEX_SIZE = 0x10
    C2_INDEX_COUNT = 0x20
    C2_INDEX_PREV = 0x40
    C2_INDEX_NEXT = 0x80
    C3_BAG_HEAD = 0x01
    C3_BAG_COUNT = 0x02
    C6_BORDER_WEIGHT = 0x01
    C6_WORLD_MINT = 0x10
    C6_WORLD_SIZE = 0x08
    C6_MAGIC = 0x80
    MAGIC = 0x216A6230667872

    # the root: 512 pairs, the law's first table
    root = make(
        {
            "words": [
                (2, C2_ME, 0),
                (2, C2_INDEX_SIZE, 512),
                (2, C2_INDEX_COUNT, 0),
                (2, C2_INDEX_PREV, 0),
                (2, C2_INDEX_NEXT, 0),
                (3, C3_BAG_HEAD, 0),
                (3, C3_BAG_COUNT, 0),
                (6, C6_BORDER_WEIGHT, 255),
                (6, C6_WORLD_MINT, 601),
                (6, C6_WORLD_SIZE, 0),
                (6, C6_MAGIC, MAGIC),
            ],
            "payload": b"\x00" * (512 * 16),
            "payload_long": True,
        }
    )
    bb = bytearray(256 * 1024)
    frontier = 0
    ans = band_write(bb, frontier, root)
    assert ans is not None
    _off, frontier = ans

    # 600 leaves: identity only, ids 1..600
    for oid in range(1, 601):
        obj = make({"words": [(2, C2_ME, oid)]})
        ans = band_write(bb, frontier, obj)
        assert ans is not None, f"leaf {oid} lays"
        _off, frontier = ans

    assert band_save(bb, frontier) is True, "the 601-object band saves"

    # the root saturates at 512; the second table carries the rest
    root_count = word_get(bb, 0, 2, C2_INDEX_COUNT)
    root_next = word_get(bb, 0, 2, C2_INDEX_NEXT)
    assert root_count == 512, "the root's table saturates honestly"
    assert root_next is not None and root_next > 0, "the ring grew"
    t2_size = word_get(bb, root_next, 2, C2_INDEX_SIZE)
    t2_count = word_get(bb, root_next, 2, C2_INDEX_COUNT)
    assert t2_size == 1024, "the second table doubles the root"
    assert t2_count == 90, "90 pairs: 89 overflow + the table's own"

    # the readers: every id resolves across both tables
    for oid in (1, 511, 512, 600):
        off = lookup(bb, oid)
        assert off is not None, f"id {oid} resolves"
    # the table's own pair names itself (the largest id, last slot)
    table_id = word_get(bb, root_next, 2, C2_ME)
    assert lookup(bb, table_id) == root_next

    # the mint moved past the table's id
    assert word_get(bb, 0, 6, C6_WORLD_MINT) == 602

    # the walk sees the table (an object like the others)
    steps = band_walk(bb, word_get(bb, 0, 6, C6_WORLD_SIZE))
    assert steps is not None
    assert len(steps) == 602, f"601 objects + the table: {len(steps)}"


# ---------------------------------------------------------------------------
# round M2 — the frontier workroom: the fixed pair cap retires

def _lay_root_and_leaves(
    bb: bytearray, root_pairs: int, n_leaves: int, mint_next: int
) -> int:
    """Lay a root with a root_pairs-wide index table and n_leaves
    plain identity leaves (ids 1..n_leaves); answers the frontier."""
    import sys

    for extra in (str(ROOT / "tests"), str(ROOT / "tools")):
        if extra not in sys.path:
            sys.path.insert(0, extra)

    from pymergetic.rxf.intrinsic.band import write as band_write
    from pymergetic.rxf.intrinsic.core import make

    root = make(
        {
            "words": [
                (2, C2_ME, 0),
                (2, C2_INDEX_SIZE, root_pairs),
                (2, C2_INDEX_COUNT, 0),
                (2, C2_INDEX_PREV, 0),
                (2, C2_INDEX_NEXT, 0),
                (3, C3_BAG_HEAD, 0),
                (3, C3_BAG_COUNT, 0),
                (6, C6_BORDER_WEIGHT, 255),
                (6, C6_WORLD_MINT, mint_next),
                (6, C6_WORLD_SIZE, 0),
                (6, C6_MAGIC, MAGIC),
            ],
            "payload": b"\x00" * (root_pairs * 16),
            "payload_long": True,
        }
    )
    ans = band_write(bb, 0, root)
    assert ans is not None, "the root lays"
    _off, frontier = ans
    for oid in range(1, n_leaves + 1):
        obj = make({"words": [(2, C2_ME, oid)]})
        ans = band_write(bb, frontier, obj)
        assert ans is not None, f"leaf {oid} lays"
        _off, frontier = ans
    return frontier


def test_a_census_past_the_old_cap_saves() -> None:
    """ROUND M2 — THE UNBOUNDED LAW: the old save's working room
    was a fixed 8192-pair stack array (SAVE_MAX_PAIRS — the cap
    the honest cut named); a band whose census passed it was
    refused no matter how much room the band itself carried. The
    workroom now rides the band's own room, so a census PAST the
    old cap saves: this band lays 8300 leaves through the make
    and write doors (the honest path — no doctored world), the
    census 8301 rides the root's 1024-pair table and the growth
    tables the save lays (2048 + 4096 + 8192 — the doubling law
    carries it past the retired 8192 cap), every id resolves
    through the ring, and the re-save over the frozen band is
    idempotent."""
    import sys

    for extra in (str(ROOT / "tests"), str(ROOT / "tools")):
        if extra not in sys.path:
            sys.path.insert(0, extra)

    from pymergetic.rxf.intrinsic.band import save as band_save
    from pymergetic.rxf.intrinsic.band import walk as band_walk
    from pymergetic.rxf.intrinsic.core import word_get
    from pymergetic.rxf.intrinsic.index import lookup

    # 8300 leaves: past the old SAVE_MAX_PAIRS cap (8192) with the
    # root's own pair — a band the old code refused whole
    n_leaves = 8300
    bb = bytearray(8 * 1024 * 1024)
    frontier = _lay_root_and_leaves(bb, 1024, n_leaves, n_leaves + 1)
    assert band_save(bb, frontier) is True, "the 8301-census band saves"

    # the root saturates at its own 1024; the ring grew
    assert word_get(bb, 0, 2, C2_INDEX_COUNT) == 1024
    root_next = word_get(bb, 0, 2, C2_INDEX_NEXT)
    assert root_next is not None and root_next > 0

    # the census: every id resolves through the ring (the ids at
    # the seam — the root's last pair, the first overflow, the
    # last leaf, the growth tables' own pairs; the mint word names
    # the next fresh id, never a living one)
    mint = word_get(bb, 0, 6, C6_WORLD_MINT)
    world_size = word_get(bb, 0, 6, C6_WORLD_SIZE)
    seam_ids = [1, 1024, 1025, n_leaves - 1, n_leaves, mint - 1]
    for oid in seam_ids:
        assert lookup(bb, oid) is not None, f"id {oid} resolves"
    assert lookup(bb, mint) is None, "the mint names the next fresh id"
    # the walk sees every object (the census + the growth tables)
    steps = band_walk(bb, world_size)
    assert steps is not None
    # 1 root + 8300 leaves + the growth tables the doubling law
    # lays past the 1024 root (2048 + 4096 + 8192: three tables —
    # census 8303 under the 15360-pair ring)
    assert len(steps) == 8301 + 3, f"the census and the ring: {len(steps)}"

    # the re-save is idempotent: the ring is reused, no growth
    assert band_save(bb, world_size) is True
    assert word_get(bb, 0, 2, C2_INDEX_COUNT) == 1024
    assert word_get(bb, 0, 2, C2_INDEX_NEXT) == root_next
    assert word_get(bb, 0, 6, C6_WORLD_SIZE) == world_size


def test_the_room_check_refuses_a_tight_band_whole() -> None:
    """ROUND M2 — THE ROOM CHECK: a band whose frontier room
    cannot carry the scratch (npairs*16) plus the planned tables'
    bytes is refused WHOLE — never half-saved. The proof builds
    the tight band (a root with an 8-pair table and 20 leaves:
    the census 21 needs a 16-pair growth table, scratch 22*16 =
    352 bytes, table 16*16 = 256 bytes of payload + the object's
    own bytes — the frontier room names 400), holds the band's
    bytes, saves (refuses), and proves the bytes unchanged: the
    never-half-saved law. A room of the same shape WITH the width
    saves — the refusal is the room's, not the shape's."""
    import sys

    for extra in (str(ROOT / "tests"), str(ROOT / "tools")):
        if extra not in sys.path:
            sys.path.insert(0, extra)

    from pymergetic.rxf.intrinsic.band import save as band_save
    from pymergetic.rxf.intrinsic.core import word_get

    # the tight band: 20 leaves past an 8-pair root, 400 bytes of
    # frontier room — short of the scratch (352) + the growth
    # table (~272)
    bb = bytearray(262144)
    frontier = _lay_root_and_leaves(bb, 8, 20, 21)
    tight_len = frontier + 400
    tight = bytearray(bb[:tight_len])
    before = bytes(tight)
    assert band_save(tight, frontier) is False, "the short room refuses"
    assert bytes(tight) == before, "the refusal moved no byte"

    # the same shape with the room: the save freezes
    wide = bytearray(bb)
    assert band_save(wide, frontier) is True, "the wide room saves"
    wide_size = word_get(wide, 0, 6, C6_WORLD_SIZE)
    assert wide_size > frontier, "the growth tables moved the frontier"
