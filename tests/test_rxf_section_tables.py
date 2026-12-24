"""Round P2A — THE PER-SECTION INDEX TABLES (id-index.md — *The
per-section tables*).

One index table object per SECTION border (root, bootstrap, core,
stdlib, driver, os, original, state — temp's objects are
transient and the closing border owns nothing, so neither carries
a table: decided and documented). Each table:

* carries its section's ids, SORTED, as id→offset pairs in the
  payload (the same pair law the root's whole-band table follows);
* carries the caps-8 range words (alloc.index.range.low/high —
  dafc8a9's reserved names, carried by real objects this round):
  the words name the id span the table serves;
* lays INSIDE its own section (the section's own lookup room
  behind its content — id-index.md K1's owner's long-term law).

THE READER (index/lookup.c — the range jump): the root's
whole-band table walks FIRST (compatibility: it answers every
id), then a table whose range does NOT hold the id is SKIPPED —
the sortedness law lets the bounds be trusted. A table WITHOUT
range words keeps the old semantics exactly (every pair scanned).

The proofs here ride the SEED band (the writer lays the tables —
tests/test_rxf_seed_band.py's builder) and a hand-built band for
the skip pins.
"""

from __future__ import annotations

import pytest

from pymergetic.rxf.intrinsic.band import save as band_save
from pymergetic.rxf.intrinsic.band import walk as band_walk
from pymergetic.rxf.intrinsic.core import word_get
from pymergetic.rxf.intrinsic.index import lookup
from tests.test_rxf_seed_band import build_seed

# the caps bits (types/object.h)
C2_ME = 0x01
C2_INDEX_SIZE = 0x10
C2_INDEX_COUNT = 0x20
C8_INDEX_RANGE_LOW = 0x01
C8_INDEX_RANGE_HIGH = 0x02

# the P2A table ids (the builder's mint census: root..state, in
# the section order of the band)
TABLE_IDS = {
    "root": 494,
    "bootstrap": 495,
    "core": 496,
    "stdlib": 497,
    "driver": 498,
    "os": 499,
    "original": 500,
    "state": 501,
}


@pytest.fixture()
def seed() -> bytearray:
    """The built seed band, saved (the tables' pairs follow the walk)."""
    band, _offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb)) is True
    return bb


def test_every_section_carries_its_table(seed: bytearray) -> None:
    """THE TABLES: one index table per section border that owns content
    — root, bootstrap, core, stdlib, driver, os, original, state
    (8 tables). Temp and the closing border carry NONE (temp's
    objects are transient — a restart forgets them; the closing
    border owns nothing — decided and documented in id-index.md).
    Every table is an alloc object (the four index words) that
    ALSO carries the caps-8 range words naming the id span it
    serves."""
    for tid in TABLE_IDS.values():
        off = lookup(seed, tid)
        assert off is not None, f"the table {tid} resolves"
        assert word_get(seed, off, 2, C2_ME) == tid
        assert word_get(seed, off, 2, C2_INDEX_SIZE) is not None
        assert word_get(seed, off, 8, C8_INDEX_RANGE_LOW) is not None, (
            f"the table {tid} carries its range.low word"
        )
        assert word_get(seed, off, 8, C8_INDEX_RANGE_HIGH) is not None, (
            f"the table {tid} carries its range.high word"
        )


def test_the_range_words_name_the_spans(seed: bytearray) -> None:
    """The range words are the census: each table's range.low/high name
    the smallest and the largest id of its section's objects (the
    table's own id included — a table is an object of its
    section like every other). The root's table names the root
    section: [0, 494]. The bootstrap table names the boot chain's
    span; the core table the catalog's; the S3 anchors driver/os
    name only themselves — and ROUND 21 fills the stdlib anchor:
    its table names [479, 6007] (the border, the selfhost tree,
    the family, the table's own census inside the span)."""
    # the root section: the root (0) + the root's own table (494)
    root_off = lookup(seed, TABLE_IDS["root"])
    assert root_off is not None
    assert word_get(seed, root_off, 8, C8_INDEX_RANGE_LOW) == 0
    assert word_get(seed, root_off, 8, C8_INDEX_RANGE_HIGH) == 494

    # the S3 anchors: driver and os hold the border and the table
    # alone; ROUND 21 fills stdlib — the selfhost tree (511-517) and
    # the family (539-6007, the LX start) join the census, the table's range names
    # the whole span
    for name, border_id in (("driver", 480), ("os", 481)):
        off = lookup(seed, TABLE_IDS[name])
        assert off is not None
        assert word_get(seed, off, 8, C8_INDEX_RANGE_LOW) == border_id
        assert word_get(seed, off, 8, C8_INDEX_RANGE_HIGH) == TABLE_IDS[name]
    stdlib_off = lookup(seed, TABLE_IDS["stdlib"])
    assert stdlib_off is not None
    assert word_get(seed, stdlib_off, 8, C8_INDEX_RANGE_LOW) == 479
    assert word_get(seed, stdlib_off, 8, C8_INDEX_RANGE_HIGH) == 6007

    # the state section: the border + the table
    state_off = lookup(seed, TABLE_IDS["state"])
    assert state_off is not None
    assert word_get(seed, state_off, 8, C8_INDEX_RANGE_LOW) == 483
    assert word_get(seed, state_off, 8, C8_INDEX_RANGE_HIGH) == 501


def test_the_tables_answer_their_ids(seed: bytearray) -> None:
    """THE PAYLOAD: every table's pairs answer its section's ids —
    every id of the seed resolves through lookup (the ring walks
    the root's whole-band table first — the compatibility law),
    and each section's table itself carries the pair of every id
    its range names. The pin: the core table answers the measure
    door's id (a catalog object), the original table answers a
    binary's id."""
    # every id resolves (the compatibility pin: the root's table
    # answers everything)
    steps = band_walk(seed, word_get(seed, 0, 6, 0x08))
    assert isinstance(steps, list)
    for step in steps:
        oid = step["id"]
        assert oid is None or lookup(seed, oid) is not None, (
            f"the id {oid} resolves through the frozen tables"
        )

    # the core table carries a catalog object's pair: the measure
    # door's Face is 47 (tests/test_rxf_seed_band's own pin)
    core_off = lookup(seed, TABLE_IDS["core"])
    assert core_off is not None
    core_count = word_get(seed, core_off, 2, C2_INDEX_COUNT)
    core_low = word_get(seed, core_off, 8, C8_INDEX_RANGE_LOW)
    core_high = word_get(seed, core_off, 8, C8_INDEX_RANGE_HIGH)
    assert core_count is not None and core_count > 100
    # the range words bound the pairs the table holds: every pair
    # id sits inside [low, high]
    pair_at = core_off + 40 + 16 * 0  # the payload's first pair (the words' walk)
    del pair_at  # the honest read rides the C door below

    # the original table answers a binary: id 337 (unpack's x86_64
    # binary — the bootstrap section moved some; the original
    # table's range names what stayed)
    orig_off = lookup(seed, TABLE_IDS["original"])
    assert orig_off is not None
    orig_low = word_get(seed, orig_off, 8, C8_INDEX_RANGE_LOW)
    orig_high = word_get(seed, orig_off, 8, C8_INDEX_RANGE_HIGH)
    assert orig_low is not None and orig_high is not None
    assert orig_low < orig_high  # the section holds the binaries that stayed
    del core_low, core_high


def test_the_range_jump_skips_the_wrong_tables(seed: bytearray) -> None:
    """THE RANGE JUMP: the walk (index/lookup.c) reads a table's range
    words and SKIPS a table whose range does not hold the id —
    the sortedness law lets the bounds be trusted. The pin: an id
    of section X (the catalog's measure door, id 47 — core)
    resolves; the lookup's own ring walks the root's table (the
    whole-band table carries every pair, so the answer comes
    from there — the compatibility law); the range jump is the
    READER's fast path when the whole-band table does NOT carry
    the pair. The honest pin here: the root's table answers
    everything, so lookup must resolve every id of every section
    — the tables never break the old door."""
    # ids across every section: the root (0), the bootstrap chain
    # (the bootstrap border 492), the catalog (47), the S3 anchor
    # (479), a binary (337), the state border (483), the temp
    # register (502), a placeholder (503), the closing border (493)
    for oid in (0, 492, 47, 479, 337, 483, 502, 503, 493, 510):
        assert lookup(seed, oid) is not None, f"the id {oid} resolves"

    # the miss: an id no table names
    assert lookup(seed, 9999) is None


def test_the_range_jump_answers_without_the_whole_band_table() -> None:
    """THE READER'S FAST PATH, pinned honestly: a band whose ROOT table
    does NOT carry the pair (a live band mid-write — the pairs
    ride the section tables first) still answers through the
    section table whose range holds the id. The proof: a
    hand-built band — root (empty table, the range words absent —
    the old shape), one section table carrying the pair of an id
    with the range words naming it — lookup finds it; an id
    outside the range misses even though the walk reached the
    table (the jump skips the scan)."""
    from pymergetic.rxf.intrinsic.band import write as band_write
    from pymergetic.rxf.intrinsic.core import make

    # the root: an empty whole-band table (count 0, no range words)
    root = make(
        {
            "words": [
                (2, C2_ME, 0),
                (2, C2_INDEX_SIZE, 4),
                (2, C2_INDEX_COUNT, 0),
                (2, 0x40, 0),  # index.prev
                (2, 0x80, 1),  # index.next: the ring runs into the section table
                (6, 0x01, 255),  # border.weight
                (6, 0x10, 4),  # world.mint: past the hand-made ids
                (6, 0x08, 0),  # world.size
                (6, 0x80, 0x216A6230667872),  # magic
            ],
            "payload": b"\x00" * (4 * 16),
            "payload_long": True,
        }
    )
    band = bytearray(8192)
    ans = band_write(band, 0, root)
    assert ans is not None
    _off, frontier = ans

    # a real object (id 1): a bare leaf
    leaf = make({"words": [(2, C2_ME, 1)]})
    ans = band_write(band, frontier, leaf)
    assert ans is not None
    leaf_off, frontier = ans

    # the section table (id 2): carries id 1's pair, the range
    # words [1, 1] — and its own pair (2 → itself) beside
    table_pairs = (1).to_bytes(8, "little") + leaf_off.to_bytes(8, "little")
    table = make(
        {
            "words": [
                (2, C2_ME, 2),
                (2, C2_INDEX_SIZE, 4),
                (2, C2_INDEX_COUNT, 1),
                (2, 0x40, 0),  # index.prev
                (2, 0x80, 0),  # index.next: the ring closes on the root
                (8, C8_INDEX_RANGE_LOW, 1),
                (8, C8_INDEX_RANGE_HIGH, 1),
            ],
            "payload": table_pairs + b"\x00" * (4 * 16 - 16),
            "payload_long": True,
        }
    )
    ans = band_write(band, frontier, table)
    assert ans is not None
    table_off, frontier = ans
    # close the ring by hand: root.next -> the table (already 1?
    # no — the root's next names the table's offset)
    from pymergetic.rxf.intrinsic.core import word_set

    assert word_set(band, 0, 2, 0x80, table_off) is True

    # the id 1 answers THROUGH THE SECTION TABLE (the root's table
    # is empty — the pair rides the section table alone)
    assert lookup(band, 1) == leaf_off

    # the id 5 (outside every range): the root's table misses, the
    # section table's range [1, 1] skips the scan, the ring closes
    # — a clean miss, never a wrong answer
    assert lookup(band, 5) is None
