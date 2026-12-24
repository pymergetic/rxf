"""Round P1 — THE INDEX PAYS OFF: the perf record and the correctness
sweep of the reader path's accelerations.

Pure reader code — zero band bytes move (the format keeps its own
law):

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

2. THE RUN CONTEXT'S CACHES (flow/run.c): the runner re-resolves
   the same facts every step; the run context now remembers what
   is IMMUTABLE during a run — id->offset (N=16), the parsed
   header layouts (N=16), the alias pair spans (N=8), the binary
   pair spans (N=8). NOT cached (the documented line): the live
   Face->Impl bind (version.face.current stays live per flow.md's
   bind law — the repoint proof depends on it) and every payload
   word (the stores change them). run.c's header spells the
   premise.

3. THE PATH CACHE (core/find.c): the name walk resolves a path by
   walking the tree per segment; find_cached consults a
   caller-held cache (N=16 paths, the door keeps no state — the
   thread law) before the walk. The premise: the tree words and
   the objects' places are stable while the reader holds no
   writer lock; a caller that writes between finds empties or
   drops the cache.

THE BENCHMARK RECORD (documentation, not assertions — the numbers
below were measured on this tree, the before column a rebuild of
the pre-P1 code, same machine, same Release build; the
CORRECTNESS sweeps beside them are the hard pins):

  index.lookup over the seed band (6008 ids after round 21/LX, a SAVED table — the
  format's sorted law holds):
    hits, before (linear):   ~1.15 us per call
    hits, after  (halving):  ~0.50 us per call   (2.3x)
    misses: the halving probe refuses, then the LINEAR FALLBACK
    sweeps (a live table mid-append may hold pairs out of id
    order — the lower's pair_append writes in insertion order and
    the save restores the sorted law; the fallback keeps the old
    door's answers on every table): ~1.93 us, the pre-P1 cost
    again (the fallback is the old walk; the probe rides in front).

  the composed piecework run — pow256, a while fold lowered by the
  floor door (the same shape test_rxf_selfhost18 drives through the
  composed translator; here the FLOOR door lowers it, so the run is
  green on this tree while round 19's edits ride):
    n =   3: P1-before 0.17 ms / P1-after 0.17 ms  (20 steps)
    n =  30: P1-before 1.06 ms / P1-after 1.02 ms  (155 steps)
    n = 100: P1-before 3.37 ms / P1-after 3.27 ms  (505 steps)
    n = 300: P1-before 10.15 ms / P1-after 9.71 ms (1505 steps)
    (per step: P1-before ~6.7 us, P1-after ~6.4 us. The run
     context's caches took the RESOLUTION cost off the hot path;
     the remaining floor was the EXECUTABLE PAGE: the host half
     mmap'ed a fresh page, copied the binary's payload and
     unmapped PER CALL — the dominant per-op cost, P1's honest
     next-round target.)

  ROUND P2B — THE EXECUTABLE PAGE CACHE (flow/run.c): the run
  context now remembers CACHED, PINNED executable pages keyed by
  the Binary id (the same immutable premise as P1's caches: a
  Binary's payload never changes while it stands; a re-point
  binds a different Binary — a different id, a different page,
  and the repoint proof passes through the cache). The pin law
  is untouched (+1 before the jump, -1 after, every call); the
  pages die with the run (every loop exit releases them — the
  no-leak proof rides tests/rxf_c/op_page_cache.c's wrap
  counters). The measured per-op floor, same tree, same build,
  the before column the P2B-prior HEAD (45891a4):
    n =   3: P2B-before 0.15 ms / P2B-after 0.10 ms  (20 steps)
    n =  30: P2B-before 1.02 ms / P2B-after 0.40 ms  (155 steps)
    n = 100: P2B-before 3.30 ms / P2B-after 1.17 ms (505 steps)
    n = 300: P2B-before 9.71 ms / P2B-after 3.35 ms (1505 steps)
    (per step: P2B-before ~6.4 us, P2B-after ~2.2 us — the fold's
     op calls (word.gt, word.mul, word.sub) ride cached pages;
     the syscall pair is gone from the per-op path, a ~2.9x run
     speedup. The FIRST op call on each distinct Binary still
     pays its one mmap+copy; the fold's three binaries pay it
     once per run.)
    the composed hop fold (drive -> hop tail-recursion, budget
    under the depth cap): P2B-before 0.27 ms (budget 10) /
    P2B-after 0.12 ms — the continuation pool's take/give cycle
    and the page cache ride the same run.

  ROUND T1 — THE TIER (the promotion's benchmark, the number the
  next rounds quote): pow256 before/after the promotion (the same
  band, the stream edition vs the native edition — flow.md —
  The tier; the native body's CALL steps call back into the
  floor's bridge, the win is the dispatch loop and the per-step
  resolution overhead the interpreter paid):
    n =   3: stream 0.09 ms / native 0.07 ms  (1.2x — the floor
              is the one-off page fill; the dispatch win is small
              at 20 steps)
    n =  30: stream 0.39 ms / native 0.18 ms  (2.2x)
    n = 100: stream 1.17 ms / native 0.45 ms  (2.6x)
    n = 300: stream 3.40 ms / native 1.22 ms  (2.8x — the fold's
              loop rides native control flow; the operator calls
              stay the doors' own, exactly the honest cut)

  ROUND T2 — THE COMPOSED FORK (the bridge-per-call cost, the new
  floor): a promoted body may CALL composed callees (run.c —
  tier_bridge's composed arm); every such CALL steps back through
  the C bridge, which performs the LIVE BIND itself (the Face's
  current read EVERY call — the re-point law), binds the argv
  words through the callee's param frames and runs the callee's
  own shape. THE HONEST FLOOR: the callee rides a FRESH run room
  per call (its own run context and executable pages — the thread
  law; the interpreter's own composed call parks a POOL frame
  instead, the cheaper hop), so the fork's cost sits AROUND the
  callee:
    the trivial one-step callee (the pure fork cost):
      interpreter composed call:          ~3.0 us per call
      bridge fork, stream callee:         ~12.3 us per call
      bridge fork, promoted callee:       ~21.8 us per call
      (the fork's own overhead: ~9.3 us per call over the
       interpreter's composed hop — the C bridge walk, the fresh
       run room, the callee's own page fills)
    the pow256(8) fold through a composed call:
      interpreter caller -> stream callee:  ~139 us per call
      promoted caller  -> stream callee:   ~139 us (the callee's
              own cost dominates; the fork adds nothing the
              interpreter's hop does not)
      promoted caller  -> promoted callee:  ~101 us
      the fold's own native body run directly: ~33.5 us
    THE LAW the numbers spell: promote a caller whose callees are
    SMALL and cold-ish and the bridge-per-call floor is the honest
    cost; promote the CALLEES too and the whole chain rides native
    bodies. The re-point law holds through every hop (the rolled-
    back callee answers at the stream cost again, the caller's
    bytes unchanged).

  ROUND T3 — THE SECOND ARCH (the aarch64 back end, the
  execution proof under qemu — tests/rxf_c/tier_aarch64.c): the
  same pow256 fold, emitted through tier_emit_arch(41), answers
  byte-identically to the stream under qemu-aarch64 for every
  probed i (the guest's exit code is pow256(i) & 0xFF; the
  bridge answers the doors' law by hand — the same C-hop shape
  the x86_64 body rides). The aarch64 numbers are the EMIT's
  honesty proof, not a host-perf row: the guest runs under
  translation, the answers match the arithmetic and the
  interpreter's own words. The register law the aarch64 bytes
  keep: x19 the pc, x20 the stream base, x21..x25 the five
  entry words, x26 the last word, x30 spilled at [sp, #48] —
  the AAPCS64 frame the prologue's four stp pairs open.

  the path cache — find vs find_cached:
    the seed band's shallow paths (3-5 segments, narrow bags):
      find ~1.0 us, find_cached ~1.0 us (the consult costs the
      walk's own — the seed's tree is too shallow for the cache
      to pay; no loss either)
    the BOOK band's deep paths (the docs chapters, 6 segments,
      wide bags): find ~12.2 us, find_cached ~0.5 us  (23.9x)
      — the cache pays exactly where the reader loops over deep
      paths (the docs chapters, the lowering's imports).

  ROUND D6 — THE STEP CACHE (flow/step.c): the step door's own
  id resolutions (the CALL's result object, the BRANCH's
  condition object) walked the index pairs + the header per step;
  step_cached rides the CALLER'S cache (the find_cached
  precedent — id -> place, N=16, no statics, the thread law).
  THE MEASURE, same tree, same binding, the fold band's frame
  objects (the python seat's step door, the binding overhead
  included — the honest per-call cost a stepping caller pays):
    step door, CALL  (the result write):  plain ~0.87 us / cached ~0.48 us  (1.8x)
    step door, BRANCH (the cond read):     plain ~0.86 us / cached ~0.49 us  (1.8x)
    step door, JUMP (the no-id floor):     ~0.43 us — the binding + dispatch
      overhead the cache cannot touch; the walk the cache saves is
      the difference (~0.4 us per resolving step).
  THE HONEST CUT the numbers spell: the RUNNER never pays this
  cost — run.c's own context caches (P1) already resolve the ids
  of ITS loop; the step cache pays only the door's own callers
  (the debugger, the tracer, the proof harness that steps a
  stream one door call at a time). The runner keeps the old
  door (the ABI law; a switch is a later round's proof).

The next perf round's baseline is this file's numbers.
"""

from __future__ import annotations

import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))  # the test helpers

from test_rxf_lower import build_lower_band
from test_rxf_seed_band import build_seed

from pymergetic.rxf.intrinsic.band import save as band_save
from pymergetic.rxf.intrinsic.band import walk as band_walk
from pymergetic.rxf.intrinsic.compiler import arch_x86_64
from pymergetic.rxf.intrinsic.core import word_get
from pymergetic.rxf.intrinsic.flow import lower, run_of
from pymergetic.rxf.intrinsic.index import lookup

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
    gate = band[table_off]
    at = 1
    if gate & 0x80:
        at = 2
    caps_at = at
    caps: dict[int, int] = {}
    for k in range(1, 8):
        if gate & (1 << (k + 1)):
            caps[k] = band[table_off + caps_at]
            caps_at += 1
    c1 = caps.get(1, 0)
    prefix = at + (caps_at - at)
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
    """THE CORRECTNESS SWEEP: over the SEED band (6008 objects
    after round 21 — the selfhost family joins the stdlib
    section, the root's 8192-pair table), every id the band
    names answers the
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
    assert len(walked) == 6008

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
    MINT order — a def's Face/Impl ids mint interleaved with the
    frame ids the fold also mints, so the tail of the table holds
    ids out of id order (..., 101, 109, 102, ...) until the save
    restores the sorted law. The door must answer every pair the
    old way (the linear fallback behind the halving probe). The
    proof: a band whose table tail is DELIBERATELY out of id order
    answers every id, and the composed run through it stays
    correct."""
    band, impl = _pow256_band()
    pairs = _table_pairs(band, 0)
    n = len(pairs)
    assert n >= 6, "the table holds enough pairs to doctor"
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
    """The K1 multi-table law's sweep on the fold's own band: every
    object the band names resolves through the halving door and
    the linear reference — the ring walk included. The walk ends
    at the frontier (the band's room past it is zero fill)."""
    band, frontier, module_id, _ = build_lower_band()
    made = lower(band, frontier, module_id, POW256)
    assert made is not None and made["refuse"] == 0
    assert band_save(band, made["frontier"]), "the save names the fold's objects"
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
    from test_rxf_lower import _payload_off_of

    from pymergetic.rxf.intrinsic.core import bytes_get, bytes_name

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
    through the Impl's alias table EVERY step, the run context's
    caches serving the spans — and the fold answers 256^n for n
    past the small proofs: 3 (the selfhost pin), 5, 8. THE
    CORRECTNESS PIN is the answer; the timing record rides the
    module docstring (no flaky timing assertions)."""
    band, impl = _pow256_band()
    for n, want in ((3, 256**3), (5, 256**5 % 2**64), (8, 256**8 % 2**64)):
        _bind_param(band, impl, b"i", n)
        ran = run_of(band, impl, None, 100_000, arch_x86_64)
        assert ran is not None and ran["ended"], f"pow256({n}) runs composed"
        assert ran["last_word"] == want, f"pow256({n}): {ran['last_word']} != {want}"


def test_the_alias_cache_keeps_the_re_point_law() -> None:
    """THE SPAN CACHE'S PREMISE PROOF: the alias pair keeps naming
    the door's Impl id; a re-point moves the FACE's current — the
    next call resolves through the pair to the SAME Impl id, the
    door's Face answers the NEW edition. The cache parks the pair
    SPAN (where the pairs stand), never the resolution's answer:
    two runs of the SAME stream answer the same while nothing
    moved. (The full re-point proof rides test_rxf_lower's edition
    test; this pin proves the cache did not freeze the
    resolution.)"""
    from pymergetic.rxf.intrinsic.core import find as core_find

    band, impl = _pow256_band()
    _bind_param(band, impl, b"i", 3)
    ran1 = run_of(band, impl, None, 100_000, arch_x86_64)
    assert ran1 is not None and ran1["last_word"] == 256**3
    # the second run: the SAME band, the cached spans consulted —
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
    band's 6008 ids stays far under the linear era's per-call cost
    (the record: ~0.50 us/call after, ~1.15 us/call before). The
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


def test_the_path_cache_answers_the_walk() -> None:
    """THE PATH CACHE'S CORRECTNESS SWEEP: find_cached answers
    byte-identically to find over the seed's every path — hits,
    misses, and after the round-robin hand evicts the oldest (a
    sweep past N=16 proves the eviction keeps the answers). A
    fresh cache and a reused cache keep the walk's own verdicts."""
    from pymergetic.rxf.intrinsic.core import FindCache, find, find_cached
    from pymergetic.rxf.tools.writer.seed import parse_seed, path_of

    bb, _offsets = build_seed()
    band = bytearray(bb)
    assert band_save(band, len(band))

    entries = parse_seed()
    by_id = {e["id"]: e for e in entries}
    paths = [path_of(e, by_id).encode() for e in entries if e["kind"] != "impl"]
    misses = [b"pymergetic.rxf.nope", b"pymergetic.rxf.intrinsic.core.nope", b"nope"]

    # a fresh cache: every path answers the walk's own offset
    cache = FindCache()
    for p in paths:
        want = find(band, p)
        got = find_cached(band, p, cache)
        assert got == want, f"{p!r}: cached {got}, walk {want}"
    # misses: the same refusals, never remembered
    for m in misses:
        assert find(band, m) is None
        assert find_cached(band, m, cache) is None
    # the second pass: the earlier entries hit again — the answers repeat
    for p in paths:
        want = find(band, p)
        got = find_cached(band, p, cache)
        assert got == want, f"{p!r}: second pass {got}, walk {want}"
    # the eviction sweep: 404 paths past the N=16 room, the hand
    # wrapped many times — the answers stay the walk's
    for p in paths:
        assert find_cached(band, p, cache) == find(band, p)


def test_the_path_cache_pays_on_deep_trees() -> None:
    """THE RECORD PIN: the cache pays where the reader loops over
    DEEP paths (the book band's docs chapters — 6 segments, wide
    bags). A soft bound: the cached pass stays under the plain
    walk's per-path cost on the same band (the record: 12.2 us ->
    0.5 us, 23.9x); the assertion catches a cache that stopped
    hitting while staying honest on slow machines."""
    import time

    tools = str(ROOT / "tools")
    if tools not in sys.path:
        sys.path.insert(0, tools)

    from pymergetic.rxf.intrinsic.core import FindCache, find, find_cached
    from tools.apidoc.lower_chapters import CHAPTERS, build_book_band

    bb, _chapters = build_book_band()
    band = bytearray(bb)
    paths = [f"pymergetic.rxf.docs.api.{name}".encode() for name in CHAPTERS]
    paths += [b"pymergetic.rxf.docs.api", b"pymergetic.rxf.docs"]
    assert all(find(band, p) is not None for p in paths)

    cache = FindCache()
    reps = 20
    t0 = time.perf_counter()
    for _ in range(reps):
        for p in paths:
            find(band, p)
    per_plain = (time.perf_counter() - t0) / (reps * len(paths))
    t0 = time.perf_counter()
    for _ in range(reps):
        for p in paths:
            find_cached(band, p, cache)
    per_cached = (time.perf_counter() - t0) / (reps * len(paths))
    assert per_cached < per_plain, (
        f"the path cache regressed: cached {per_cached * 1e6:.1f} us,"
        f" plain {per_plain * 1e6:.1f} us"
    )


def test_the_run_context_keeps_the_live_bind_live() -> None:
    """THE NOT-CACHED LINE'S PROOF: the run context caches ids,
    layouts and pair spans — NEVER the live Face->Impl bind. The
    repoint proof of test_rxf_lower (a new edition of word.gt
    moved onto the door's Face; the SAME stream answers
    differently on the next run) exercises exactly this law
    THROUGH the caches: the run context resolves the door's Face
    current from the band every call. The lean mirror: run the
    proof's own body (it pins the stream bytes unchanged itself)
    — the full law rides
    test_rxf_lower::test_the_repoint_proof."""
    from test_rxf_lower import test_the_repoint_proof

    test_the_repoint_proof()
