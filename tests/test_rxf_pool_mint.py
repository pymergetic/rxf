"""Round P2A — THE PLACEHOLDER MINT (id-index.md — *The placeholder mint*).

The per-CPU id reserve, materialized ON THE BAND (the user's
settled law — never RAM lists): a CPU that will mint many objects
draws them from a POOL — a register object (temp, weight 80:
light, short-lived, built for this) that names a placeholder
series. The doors:

* ``index.fill``: lay a fresh series of n placeholders behind the
  temp frontier — a BATCH WRITE (each a real object: identity.me,
  identity.prev/next threading the id circle — round CH — and the
  caps-8 placeholder.owner word naming the register; the ring
  self-words retired with round CH's diet: the owner word alone
  identifies a member, nothing read them), then ONE root edit
  (the world.mint move rides the M1 wrap-safe mint). The register
  rebinds: hold.inst.head the first id, hold.inst.count n,
  ring.inst.next the cursor at the head.
* ``index.mint_pool``: draw n ids — the register's cursor walks,
  world.mint STAYS (two word reads and one word write, no root
  lock on the draw). Drawn ids stay drawn (the overflow law: an
  exhausted series is never silently extended).
* ``index.take``: the consume path — a real object takes a
  placeholder's id. The move law (header.md): the real object's
  bytes land at the destination WITH the placeholder's id (no
  owner word — it is real now), the index pair flips LAST, the
  placeholder's old bytes become trash (the format's own hole
  shape — the walk stays gate-to-gate over the freed room).

The proofs here drive the doors through the python seat on bands
built with the floor's own writer (make/band.write/save), the
same law the living-band tests follow.
"""

from __future__ import annotations

import shutil
import subprocess
import tempfile
from pathlib import Path

import pytest

from pymergetic.rxf.intrinsic.band import save as band_save
from pymergetic.rxf.intrinsic.band import walk as band_walk
from pymergetic.rxf.intrinsic.core import make, word_get
from pymergetic.rxf.intrinsic.index import fill, lookup, mint, mint_pool, take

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

# the caps bits (types/object.h)
C2_ME = 0x01
C2_IDENTITY_PREV = 0x02  # the circle (round CH)
C2_IDENTITY_NEXT = 0x04  # the circle (round CH)
C2_INDEX_SIZE = 0x10
C2_INDEX_COUNT = 0x20
C2_INDEX_PREV = 0x40
C2_INDEX_NEXT = 0x80
C3_BAG_HEAD = 0x01
C3_BAG_COUNT = 0x02
C4_HOLD_INST_HEAD = 0x40
C4_HOLD_INST_COUNT = 0x80
C5_RING_INST_PREV = 0x01
C5_RING_INST_NEXT = 0x02
C6_BORDER_WEIGHT = 0x01
C6_WORLD_MINT = 0x10
C6_WORLD_SIZE = 0x08
C6_MAGIC = 0x80
C8_PLACEHOLDER_OWNER = 0x08
MAGIC = 0x216A6230667872


def build_root(band: bytearray, mint_word: int) -> int:
    """A root with the mint word and 512 pairs of room, carrying the
    CIRCLE words (round CH: identity.prev/next — the mint's cursor and
    the open end; the fill threads the batch through them). Answers the
    frontier."""
    root = make(
        {
            "words": [
                (2, C2_ME, 0),
                (2, C2_IDENTITY_PREV, 0),
                (2, C2_IDENTITY_NEXT, 0),
                (2, C2_INDEX_SIZE, 512),
                (2, C2_INDEX_COUNT, 0),
                (2, C2_INDEX_PREV, 0),
                (2, C2_INDEX_NEXT, 0),
                (3, C3_BAG_HEAD, 0),
                (3, C3_BAG_COUNT, 0),
                (6, C6_BORDER_WEIGHT, 255),
                (6, C6_WORLD_MINT, mint_word),
                (6, C6_WORLD_SIZE, 0),
                (6, C6_MAGIC, MAGIC),
            ],
            "payload": b"\x00" * (512 * 16),
            "payload_long": True,
        }
    )
    from pymergetic.rxf.intrinsic.band import write as band_write

    ans = band_write(band, 0, root)
    assert ans is not None
    _off, frontier = ans
    return frontier


def make_register(band: bytearray, frontier: int) -> tuple[int, int]:
    """A register object (the lawful shape: hold.inst.head/count, ring.inst.next).
    Answers (register_id, frontier)."""
    from pymergetic.rxf.intrinsic.band import write as band_write

    reg_id = mint(band)
    reg = make(
        {
            "words": [
                (2, C2_ME, reg_id),
                (4, C4_HOLD_INST_HEAD, 0),
                (4, C4_HOLD_INST_COUNT, 0),
                (5, C5_RING_INST_NEXT, 0),
            ],
        }
    )
    ans = band_write(band, frontier, reg)
    assert ans is not None
    _off, frontier = ans
    # the register's pair must resolve: the fill walks through lookup
    assert band_save(band, frontier) is True
    return reg_id, frontier


@pytest.fixture()
def pool_band() -> tuple[bytearray, int, int]:
    """A band with a root and a fresh register. Answers (band, frontier, register_id)."""
    band = bytearray(128 * 1024)
    frontier = build_root(band, 1)  # mint: 1 (only the root so far)
    reg_id, frontier = make_register(band, frontier)
    return band, frontier, reg_id


def test_fill_lays_the_series_and_rebinds(pool_band: tuple[bytearray, int, int]) -> None:
    """THE FILL: n placeholders land behind the frontier — real objects
    (identity.me, the ring words self-closed, the placeholder.owner
    word naming the register), gate to gate (the no-gap law: the walk
    steps over every one). The register rebinds: hold.inst.head the
    first id, hold.inst.count n, ring.inst.next the cursor at the
    head. world.mint moved past the series (ONE root edit per
    placeholder, the M1 wrap-safe mint)."""
    band, frontier, reg_id = pool_band
    mint_before = word_get(band, 0, 6, C6_WORLD_MINT)
    assert mint_before is not None

    new_frontier = fill(band, frontier, reg_id, 8)
    assert new_frontier is not None, "the fill lays the series"

    # the series ids: the mint's answers, in a row
    reg_off = lookup(band, reg_id)
    assert reg_off is not None
    head = word_get(band, reg_off, 4, C4_HOLD_INST_HEAD)
    count = word_get(band, reg_off, 4, C4_HOLD_INST_COUNT)
    cursor = word_get(band, reg_off, 5, C5_RING_INST_NEXT)
    assert head is not None and count == 8
    assert cursor == head  # the fresh series: every id undrawn
    series = list(range(head, head + 8))  # type: ignore[arg-type]

    # every placeholder resolves, carries the circle words
    # (round CH: the id circle threaded in mint order) and the
    # owner word naming the register — the ring self-words are
    # retired (the diet: the owner word alone identifies a member)
    for i, sid in enumerate(series):
        off = lookup(band, sid)
        assert off is not None, f"placeholder {sid} resolves"
        assert word_get(band, off, 2, C2_ME) == sid
        assert word_get(band, off, 2, C2_IDENTITY_PREV) == (
            reg_id if i == 0 else series[i - 1]
        )
        assert word_get(band, off, 2, C2_IDENTITY_NEXT) == (
            0 if i == len(series) - 1 else series[i + 1]
        )
        assert word_get(band, off, 5, C5_RING_INST_PREV) is None
        assert word_get(band, off, 5, C5_RING_INST_NEXT) is None
        assert word_get(band, off, 8, C8_PLACEHOLDER_OWNER) == reg_id

    # the mint moved past the series
    assert word_get(band, 0, 6, C6_WORLD_MINT) == series[-1] + 1

    # the walk stays gate-to-gate: root + register + 8 placeholders
    steps = band_walk(band, new_frontier)
    assert isinstance(steps, list)
    assert len(steps) == 1 + 1 + 8


def test_the_draw_walks_the_cursor_not_the_mint(pool_band: tuple[bytearray, int, int]) -> None:
    """THE DRAW: mint_pool answers n rising ids from the register's
    series; the cursor walks (ring.inst.next moves past the drawn
    ids); world.mint STAYS (the draw never touches the root's
    frontier — that is the pool's whole point). A draw past the
    series' tail refuses (the overflow law: drawn ids stay drawn,
    the caller fills first)."""
    band, frontier, reg_id = pool_band
    assert fill(band, frontier, reg_id, 8) is not None
    mint_after_fill = word_get(band, 0, 6, C6_WORLD_MINT)

    # the first draw: 3 ids from the head
    drawn = mint_pool(band, reg_id, 3)
    assert drawn is not None
    reg_off = lookup(band, reg_id)
    assert reg_off is not None
    head = word_get(band, reg_off, 4, C4_HOLD_INST_HEAD)
    assert drawn == [head, head + 1, head + 2]  # type: ignore[list-item]

    # the cursor walked past the drawn ids
    assert word_get(band, reg_off, 5, C5_RING_INST_NEXT) == head + 3

    # world.mint did NOT move (the draw is the register's own edit)
    assert word_get(band, 0, 6, C6_WORLD_MINT) == mint_after_fill

    # the next draw: the remaining 5, then the tail refuses
    drawn2 = mint_pool(band, reg_id, 5)
    assert drawn2 is not None
    assert drawn2 == [head + 3, head + 4, head + 5, head + 6, head + 7]  # type: ignore[list-item]
    assert mint_pool(band, reg_id, 1) is None, "the exhausted series refuses"

    # the register still names the series (the words stay lawful)
    assert word_get(band, reg_off, 4, C4_HOLD_INST_COUNT) == 8


def test_take_relocates_the_real_object(pool_band: tuple[bytearray, int, int]) -> None:
    """THE CONSUME PATH (the move law, header.md): a real object takes a
    placeholder's id. The bytes land first (at the destination, WITH
    the placeholder's id, NO owner word — it is real now), the index
    pair flips LAST, the placeholder's old bytes become trash (the
    format's hole shape — the walk stays gate-to-gate). A take of an
    id that is NOT a placeholder refuses."""
    band, frontier, reg_id = pool_band
    assert fill(band, frontier, reg_id, 8) is not None
    reg_off = lookup(band, reg_id)
    assert reg_off is not None
    head = word_get(band, reg_off, 4, C4_HOLD_INST_HEAD)
    ph_id = head  # type: ignore[assignment]
    ph_off = lookup(band, ph_id)
    assert ph_off is not None

    # draw the id (the CPU's own book — the cursor walks)
    drawn = mint_pool(band, reg_id, 1)
    assert drawn == [ph_id]

    # the real object: a made value with the placeholder's id, a
    # payload, and NO owner word (it is real now)
    real = make(
        {
            "words": [
                (2, C2_ME, ph_id),
                (2, C2_IDENTITY_PREV, ph_id),
                (2, C2_IDENTITY_NEXT, ph_id),
            ],
            "payload": b"real object",
        }
    )
    dst = len(band) - len(real) - 8  # a destination inside the band's room
    dst = dst - (dst % 8)  # 8-aligned

    assert take(band, ph_id, dst, real) is True, "the take relocates the real object"

    # the pair flipped: the id resolves at the destination now
    assert lookup(band, ph_id) == dst
    # the real object reads back: identity.me names the id, the
    # payload rides, and NO owner word rides (it is real)
    assert word_get(band, dst, 2, C2_ME) == ph_id
    assert word_get(band, dst, 8, C8_PLACEHOLDER_OWNER) is None

    # the old bytes became the hole shape: the anchor stays (the
    # walk steps over the freed room gate-to-gate), the caps say
    # trash only — never a gap the walk refuses
    assert band[ph_off] & 0x01 == 0x01, "the freed room keeps its anchor"
    assert band[ph_off] == 0x05 and band[ph_off + 1] == 0x40

    # a take of an id that is not a placeholder refuses
    assert take(band, reg_id, dst, real) is False, "the register is not a placeholder"


def test_the_series_survives_the_save(pool_band: tuple[bytearray, int, int]) -> None:
    """The freeze: the band with a filled series SAVES (the pairs follow
    the walk — the placeholders are objects like the others), and
    every id still resolves after the freeze; the register's words
    stay (the census is the band's own truth, never RAM)."""
    band, frontier, reg_id = pool_band
    frontier = fill(band, frontier, reg_id, 8)
    assert frontier is not None
    reg_off = lookup(band, reg_id)
    assert reg_off is not None
    head = word_get(band, reg_off, 4, C4_HOLD_INST_HEAD)

    assert band_save(band, frontier) is True

    # every placeholder resolves through the frozen tables
    for sid in range(head, head + 8):  # type: ignore[misc, arg-type]
        assert lookup(band, sid) is not None
    # the register still names the series
    assert word_get(band, reg_off, 4, C4_HOLD_INST_COUNT) == 8


def test_refills_reuse_the_register(pool_band: tuple[bytearray, int, int]) -> None:
    """A second fill rebinds the register to a NEW series (the old
    tail stays where it was — drawn ids stay drawn; an unused tail
    is compacted away by the alloc rounds, never leaked by the
    mint). The register's words name the new series exactly."""
    band, frontier, reg_id = pool_band
    assert fill(band, frontier, reg_id, 4) is not None
    reg_off = lookup(band, reg_id)
    assert reg_off is not None
    first_head = word_get(band, reg_off, 4, C4_HOLD_INST_HEAD)

    # draw the whole first series, then fill again
    assert mint_pool(band, reg_id, 4) is not None
    new_frontier = fill(band, len(band) - 8192, reg_id, 4)
    assert new_frontier is not None
    second_head = word_get(band, reg_off, 4, C4_HOLD_INST_HEAD)
    assert second_head == first_head + 4  # the mint walks on
    assert word_get(band, reg_off, 4, C4_HOLD_INST_COUNT) == 4
    assert word_get(band, reg_off, 5, C5_RING_INST_NEXT) == second_head

    # the new series draws
    drawn = mint_pool(band, reg_id, 4)
    assert drawn == [second_head + i for i in range(4)]  # type: ignore[list-item]


# ---------------------------------------------------------------------------
# the C seat: the same proofs under the strict flags (the seats law)


def test_the_pool_mint_c11_seat() -> None:
    """The pool doors prove in C11 too: fill/draw/take on a hand-built
    band (tests/rxf_c/pool_mint.c), the strict flags, the same
    laws the python seat pins."""
    gcc = shutil.which("gcc")
    if gcc is None:
        pytest.skip("gcc is not installed")
    units = [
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
        SRC / "intrinsic" / "index" / "chain.c",
        SRC / "intrinsic" / "index" / "build.c",
        SRC / "intrinsic" / "index" / "mint_pool.c",
        SRC / "intrinsic" / "index" / "fill.c",
        SRC / "intrinsic" / "index" / "take.c",
    ]
    with tempfile.TemporaryDirectory() as build_dir:
        binary = Path(build_dir) / "pool_mint"
        cmd = [
            gcc,
            *C11_FLAGS,
            f"-I{ROOT / 'src'}",
            str(HERE / "rxf_c" / "pool_mint.c"),
            *map(str, units),
            "-o",
            str(binary),
        ]
        done = subprocess.run(cmd, capture_output=True, text=True, check=False)
        assert done.returncode == 0, f"build failed:\n{done.stdout}\n{done.stderr}"
        run = subprocess.run([str(binary)], capture_output=True, text=True, check=False)
        assert run.returncode == 0, f"the pool mint seat failed:\n{run.stdout}\n{run.stderr}"
        assert "all samples pass" in run.stdout, run.stdout
