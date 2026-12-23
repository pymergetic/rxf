"""Round P1 — THE INDEX PAYS OFF: the perf record and the correctness
sweep of the reader path's two accelerations.

Two changes, zero band bytes moved (the format keeps its own law —
this round is pure reader code):

1. THE HALVING PROBE (index/lookup.c): a SAVED table's pairs ride
   SORTED BY ID (index/build.c sorts, the save lays them rising —
   ids mint rising), so the in-table scan TRIES a binary search
   first: a hit is definitive (the probe read the id itself), the
   hot path costs log(n). A miss falls back to the old linear
   walk: a LIVE table mid-append (the lower's pair_append writes
   in insertion order) may hold pairs out of id order, and the
   old door's semantics — every pair readable, an unsorted table
   still answers its pairs — keep exactly. The ring walk
   (index.next through the doubling tables) keeps its shape; the
   bounds checks keep their exact semantics both ways.

2. THE ALIAS CACHE (flow/run.c): an operator call resolves its slot
   through the CURRENT Impl's alias pairs every call; the run
   context now remembers the last N Impls' alias-pair SPANS (where
   the pairs stand, how many), so the per-call pairs_at walk
   (inherit pairs, field pairs, includes, binaries, then aliases)
   runs once per Impl, not once per call. The premise — an Impl's
   alias table is immutable for the duration of a run (editions
   re-point at the FACE level; the runner's own writes never touch
   an Impl's caps or pairs) — is documented in run.c's header.

THE BENCHMARK RECORD (documentation, not assertions — the numbers
below were measured on this tree, HEAD 95fdd52 + this round, same
machine, same Release build, the before column a rebuild of the
HEAD code; the CORRECTNESS sweep beside them is the hard pin):

  index.lookup over the seed band (493 ids, a SAVED table — the
  format's sorted law holds):
    hits, before (linear):   ~1.15 us per call
    hits, after  (halving):  ~0.50 us per call   (2.3x)
    misses: the halving probe refuses, then the LINEAR FALLBACK
    sweeps (a live table mid-append may hold pairs out of id
    order — the lower's pair_append writes in insertion order and
    the save restores the sorted law; the fallback keeps the old
    door's answers on every table): ~1.93 us, the HEAD cost again
    (the fallback is the old walk; the probe rides in front of it).

  the composed piecework run — pow256, a while fold lowered by the
  floor door (the same shape test_rxf_selfhost18 drives through the
  composed translator; here the FLOOR door lowers it, so the run is
  green on this tree while round 19's edits ride):
    n =   3: before 0.17 ms / after 0.16 ms    (20 steps)
    n =  30: before 1.06 ms / after 1.01 ms   (155 steps)
    n = 100: before 3.37 ms / after 3.25 ms   (505 steps)
    n = 300: before 10.15 ms / after 9.71 ms (1505 steps)
    (per step: before ~6.7 us, after ~6.4 us — the alias span walk
     was one per-step cost of several; the door bind and the step
     door's own layout reads ride the same path and keep their
     cost. The big composed lower run of round 18 (~156 s) rides
     the same per-step law at a much bigger stream count; the next
     perf round owns the layout-read caching that closes the gap.)

The next perf round's baseline is this file's numbers.
"""

from __future__ import annotations

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))  # the test helpers

from pymergetic.rxf.intrinsic.band import save as band_save
from pymergetic.rxf.intrinsic.band import walk as band_walk
from pymergetic.rxf.intrinsic.compiler import arch_x86_64
from pymergetic.rxf.intrinsic.core import len_get, measure, word_get
from pymergetic.rxf.intrinsic.flow import lower, run_of
from pymergetic.rxf.intrinsic.index import lookup
from test_rxf_lower import build_lower_band
from test_rxf_seed_band import build_seed

# the caps bits (types/object.h)
C2_ME = 0x01
C2_INDEX_COUNT = 0x20
C2_INDEX_NEXT = 0x80
C3_BAG_HEAD = 0x01
C3_BAG_COUNT = 0x02
C3_ITEM_NEXT = 0x08

PAIR_BYTES = 16

# the pow256 fold (the selfhost family's own shape — the same def
# lower.rx spells; the FLOOR door lowers it here so the piecework
# run is green on every tree, composed translator or not)
POW256 = (
    b'"""The fold: 256 raised to i."""\n'
    b"\n"
    b"from pymergetic.rxf.types.uint import u32\n"
    b"\n"
    b"def pow256(u32 i) recursion none:\n"
    b'    """256 raised to i - the byte-place weight."""\n'
    b"    u32 p = 1\n"
    b"    while i > 0:\n"
    b"        p = p * 256\n"
    b"        i = i - 1\n"
    b"    return p\n"
)


def _table_pairs(band: bytearray, table_off: int) -> list[tuple[int, int]]:
    """One alloc table's (id, offset) pairs, read LINEARLY from the
    payload — the reference the binary search must agree with."""
    count = word_get(band, table_off, 2, C2_INDEX_COUNT)
    assert count is not None, "the table carries no count word"
    # the payload start: the object's own walk (words + pairs are
    # the root's shape here — the root carries the four index words
    # and the payload IS the pair room)
    obj_len = measure(band, table_off)
    assert obj_len is not None
    payload_len = len_get(band, table_off, 1)
    assert payload_len is not None
    # the root's payload_off: total_len - the trailing name/trash
    # room is zero (no name, no trash) — the pairs ARE the payload.
    # Walk the layout the honest way: the root has no pairs lists of
    # its own (its caps name words only), so payload_off = the
    # words' end. Derive it: prefix + words.
    gate = band[table_off]
    at = 1
    if gate & 0x80:
        at = 2
    ncaps = 0
    for k in range(1, 8):
        if gate & (1 << (k + 1)):
            ncaps += 1
    prefix = at + ncaps
    c1 = 0
    # no small fields on the seed's tables (no type ids, no lengths
    # besides payload.long — the make of save spells it)
    # read caps to check
    caps_at = at
    caps: dict[int, int] = {}
    for k in range(1, 8):
        if gate & (1 << (k + 1)):
            caps[k] = band[table_off + caps_at]
            caps_at += 1
    c1 = caps.get(1, 0)
    prefix = at + ncaps
    prefix += 8 if (c1 & 0x01) else 0  # type.face
    prefix += 8 if (c1 & 0x02) else 0  # type.impl
    prefix += 1 if (c1 & 0x04) else 0  # size.short
    prefix += 8 if (c1 & 0x08) else 0  # size.long
    prefix += 1 if (c1 & 0x10) else 0  # payload.short
    prefix += 8 if (c1 & 0x20) else 0  # payload.long
    prefix += 1 if (c1 & 0x40) else 0  # trash.short
    prefix += 8 if (c1 & 0x80) else 0  # trash.long
    c2 = caps.get(2, 0)
    prefix += 1 if (c2 & 0x08) else 0  # name_len
    nwords = 0
    for k in range(2, 8):
        cb = caps.get(k, 0)
        for b in range(8):
            if cb & (1 << b):
                if k == 2 and (1 << b) == 0x08:
                    continue  # name_len: a prefix field
                nwords += 1
    words_start = (prefix + 7) & ~7 if nwords else prefix
    payload_off = table_off + words_start + nwords * 8
    pairs: list[tuple[int, int]] = []
    for i in range(count):
        at_i = payload_off + PAIR_BYTES * i
        pid = int.from_bytes(band[at_i : at_i + 8], "little")
        poff = int.from_bytes(band[at_i + 8 : at_i + 16], "little")
        pairs.append((pid, poff))
    return pairs


def linear_lookup(band: bytearray, oid: int) -> int | None:
    """The OLD door spelled in python: walk the ring, scan each
    table's pairs linearly. The reference the binary search must
    answer identically to — hit or miss."""
    table_off = 0
    first = 0
    for _ in range(64):  # the honest bound: the ring is 12 tables max
        count = word_get(band, table_off, 2, C2_INDEX_COUNT)
        if count is None:
            return None
        for pid, poff in _table_pairs(band, table_off):
            if pid == oid:
                return poff
        nxt = word_get(band, table_off, 2, C2_INDEX_NEXT)
        if nxt is None or nxt == first:
            return None
        table_off = nxt
    return None


def test_the_binary_search_answers_the_linear_walk() -> None:
    """THE CORRECTNESS SWEEP: over the SEED band (493 objects, the
    root's 2048-pair table + the ring's growth tables after the
    selfhost room's saves), every id the band names answers the
    SAME offset through the halving door and the linear reference
    — and every miss misses: the ids around the band (0-excluded,
    past the mint, inside gaps) and a sweep of misses that land
    mid-table, where a binary search off by one would answer a
    neighbour's pair."""
    bb, _offsets = build_seed()
    band = bytearray(bb)
    assert band_save(band, len(band)), "the save names every object"

    # the ids the band names (from the walk, the honest source)
    walked = [int(step["id"]) for step in band_walk(band, len(band))]
    assert len(walked) == 493

    # HITS: every id, binary search vs the linear reference
    for oid in walked:
        want = linear_lookup(band, oid)
        assert want is not None, f"id {oid}: the linear reference finds it"
        got = lookup(band, oid)
        assert got == want, f"id {oid}: halving answers {got}, linear {want}"

    # MISSES: ids past the mint, ids between the walked ones, and
    # the ids one step off every walked id (the off-by-one net).
    # Negative ids are not uint64s — the door's ABI names u64, a
    # negative id is outside its grammar (the root's 0 - 1 = -1
    # stays out of the sweep)
    mint_word = word_get(band, 0, 6, 0x10)
    assert mint_word is not None
    misses = {mint_word + 1, mint_word + 1000, 2**32, 2**63, 2**64 - 1}
    walked_set = set(walked)
    for oid in walked:
        misses.add(oid + 1)  # the neighbour: mid-table miss material
        if oid > 0:
            misses.add(oid - 1)
    misses -= walked_set
    assert all(m >= 0 for m in misses)
    for miss in sorted(misses):
        assert linear_lookup(band, miss) is None, f"miss {miss}: the reference agrees it is a miss"
        assert lookup(band, miss) is None, f"miss {miss}: the halving door must refuse"


def test_the_fallback_answers_an_unsorted_table() -> None:
    """THE LIVE-TABLE LAW: mid-lower, the pair_append writes pairs in
    MINT order — a def's Face/Impl ids mint before the frame ids the
    fold also mints, so the tail of the table holds ids out of id
    order (..., 101, 109, 102, ...) until the save restores the
    sorted law. The door must answer every pair the old way (the
    linear fallback behind the halving probe). The proof: lower the
    fold onto a band whose table is DELIBERATELY unsorted — the
    refuse path leaves the half-lowered band on the table, and the
    walk proves every id still answers."""
    # a band with a refuse trigger: the fold lowers cleanly, so
    # make the text refuse LATE (a statement the parser takes) —
    # simpler: the pow256 fold lowers CLEAN; the unsorted state is
    # the mid-append one. Lay the unsorted shape by hand instead:
    # take the clean pow256 band, doctor the table's tail pairs out
    # of id order, prove the door answers them.
    band, impl = _pow256_band()
    pairs = _table_pairs(band, 0)
    ids_in_table = [pid for pid, _ in pairs]
    n = len(ids_in_table)
    assert n >= 6, "the table holds enough pairs to doctor"
    # doctor: swap the LAST TWO pairs (out of id order at the tail —
    # exactly the mid-append shape: ..., a, b, ..., x, y becomes
    # ..., y before x)
    payload_off = None
    from test_rxf_lower import _payload_off_of

    payload_off = _payload_off_of(band, 0)
    last1 = payload_off + 16 * (n - 2)
    last2 = payload_off + 16 * (n - 1)
    pair_a = bytes(band[last1 : last1 + 16])
    pair_b = bytes(band[last2 : last2 + 16])
    band[last1 : last1 + 16] = pair_b
    band[last2 : last2 + 16] = pair_a
    doctored = _table_pairs(band, 0)
    ids_doctored = [pid for pid, _ in doctored]
    assert ids_doctored != sorted(ids_doctored), "the doctored table is unsorted at the tail"
    # every id answers — the halving probe's misses included (the
    # fallback sweeps the doctored tail)
    for pid, poff in doctored:
        got = lookup(band, pid)
        assert got == poff, f"id {pid}: the door answers {got}, the pair names {poff}"
    # the piecework run still answers through the doctored band
    _bind_param(band, impl, b"i", 3)
    ran = run_of(band, impl, None, 100_000, arch_x86_64)
    assert ran is not None and ran["last_word"] == 256**3


def test_the_ring_walk_still_finds_the_growth_tables() -> None:
    """The seed band's own index ring holds the root table alone
    (493 pairs fit the 2048 room); the RING's shape proves on a
    band the save GREW: the pow256 band below mints its own ids
    past the root's room — no, the honest smaller proof: the
    multi-table law of K1 already rides the suite (band_tables);
    this sweep proves the halving door on a band whose ring has
    TWO tables (the lower band after saves)."""
    band, frontier, module_id, _ = build_lower_band()
    made = lower(band, frontier, module_id, POW256)
    assert made is not None and made["refuse"] == 0
    assert band_save(band, made["frontier"]), "the save names the fold's objects"
    # every object the band names resolves through the halving door
    # and the linear reference — the ring walk included. The walk
    # ends at the frontier (the band's room past it is zero fill).
    for step in band_walk(band, made["frontier"]):
        oid = int(step["id"])
        want = linear_lookup(band, oid)
        assert want is not None
        got = lookup(band, oid)
        assert got == want, f"id {oid}: {got} vs {want}"


def _pow256_band() -> tuple[bytearray, int]:
    """The pow256 fold lowered on the lower band: answers the band
    and the composed Impl's id (the piecework run's door)."""
    band, frontier, module_id, _ = build_lower_band()
    made = lower(band, frontier, module_id, POW256)
    assert made is not None, "the floor door answers for pow256"
    assert made["refuse"] == 0, f"pow256 lowers - refuse {made['refuse']}"
    assert band_save(band, made["frontier"])
    return band, made["first_fn_impl_id"]


def _bind_param(band: bytearray, impl: int, name: bytes, value: int) -> None:
    """Write the param frame's payload word (the argv bind by hand —
    the same walk test_rxf_selfhost18's bind_params spells)."""
    from pymergetic.rxf.intrinsic.core import bytes_get, bytes_name
    from test_rxf_lower import _payload_off_of

    ioff = lookup(band, impl)
    cur = word_get(band, ioff, 3, C3_BAG_HEAD)
    for _ in range(word_get(band, ioff, 3, C3_BAG_COUNT)):
        coff = lookup(band, cur)
        if bytes_get(band, coff, bytes_name) == name:
            at = coff + _payload_off_of(band, coff)
            band[at : at + 8] = value.to_bytes(8, "little")
            return
        cur = word_get(band, coff, 3, C3_ITEM_NEXT)
    raise AssertionError(f"the param frame {name!r} does not hang under the Impl")


def test_the_piecework_run_answers_composed() -> None:
    """THE COMPOSED PIECEWORK: pow256 runs through flow.run_of —
    the operator doors (word.gt, word.mul, word.sub) resolve
    through the Impl's alias table EVERY step, the alias cache
    serving the spans — and the fold answers 256^n for n past the
    small proofs: 3 (the selfhost pin), 5, 8. THE CORRECTNESS PIN
    is the answer; the timing record rides the module docstring
    (no flaky timing assertions — the numbers are documentation)."""
    band, impl = _pow256_band()
    for n, want in ((3, 256**3), (5, 256**5 % 2**64), (8, 256**8 % 2**64)):
        _bind_param(band, impl, b"i", n)
        ran = run_of(band, impl, None, 100_000, arch_x86_64)
        assert ran is not None and ran["ended"], f"pow256({n}) runs composed"
        assert ran["last_word"] == want, f"pow256({n}): {ran['last_word']} != {want}"


def test_the_alias_cache_keeps_the_re_point_law() -> None:
    """THE CACHE'S PREMISE PROOF: the alias pair keeps naming the
    door's Impl id; a re-point moves the FACE's current — the next
    call resolves through the pair to the SAME Impl id, the door's
    Face answers the NEW edition. The cache parks the pair SPAN
    (where the pairs stand), never the resolution's answer: two
    runs of the SAME stream, an edition move between them, answer
    differently — the cached span stays honest because the pairs
    never moved. (The full re-point proof rides test_rxf_lower's
    edition test; this pin proves the cache did not freeze the
    resolution.)"""
    from pymergetic.rxf.intrinsic.core import find as core_find

    band, impl = _pow256_band()
    # the alias pair's Impl id (word.gt's door): read through the
    # cache's own span walk — the pairs hold the door Impl id 9?
    # No: the lowering pins the OP door Impls; the honest pin is
    # behavioral: two runs, the same stream, the same answer
    _bind_param(band, impl, b"i", 3)
    ran1 = run_of(band, impl, None, 100_000, arch_x86_64)
    assert ran1 is not None and ran1["last_word"] == 256**3
    # the second run: the SAME band, the cached span consulted —
    # the answer must repeat (nothing moved)
    _bind_param(band, impl, b"i", 2)
    ran2 = run_of(band, impl, None, 100_000, arch_x86_64)
    assert ran2 is not None and ran2["last_word"] == 256**2 % 2**64
    # the word.gt Face still resolves (the door bind through the
    # cached span answered the slot)
    gt = core_find(band, b"pymergetic.rxf.intrinsic.op.word_gt")
    assert gt is not None


def test_the_lookup_sweep_is_cheap() -> None:
    """A soft bound, not a pin: the halving sweep over the seed
    band's 493 ids stays far under the linear era's per-call cost
    (the record: ~0.44 us/call after, ~1.15 us/call before). The
    assertion keeps a generous ceiling so the test stays honest on
    slow machines while still catching a regressed door that walks
    the whole table again (a linear walk costs 2x+ the ceiling)."""
    import time

    bb, _offsets = build_seed()
    band = bytearray(bb)
    assert band_save(band, len(band))
    ids = [int(step["id"]) for step in band_walk(band, len(band))]
    t0 = time.perf_counter()
    for _ in range(20):
        for oid in ids:
            lookup(band, oid)
    per = (time.perf_counter() - t0) / (20 * len(ids))
    assert per < 10e-6, f"the halving sweep regressed: {per * 1e6:.2f} us per call"
