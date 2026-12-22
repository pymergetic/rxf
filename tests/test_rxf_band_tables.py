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
