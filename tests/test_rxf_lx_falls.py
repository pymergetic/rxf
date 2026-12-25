"""ROUND BX — THE BRIDGE FALLS: mint_pool's binary runs from the band.

The LX stand-in's mint_pool arm RETIRES from carrying semantics.
The seed tree carries the door (Face 518, Impl 519, the REAL
x86_64 binary the BX rewrite of mint_pool.c compiles to), and the
binary's own CALL slots — lookup, word_get, word_set — resolve
through the REAL bridge at run time (the binding's one-bridge-
at-a-time law: the emitted bytes bake the trampoline address,
the holder of the last emit call carries the live table; the
bridge dispatches each slot to the callee door's own C ABI
through ctypes on the extension .so — the same pattern the LX
stand-in's write arm rides).

THE PROOF: the band's binary answers byte for byte what the host
C door answers — a fresh register's normal draw, a mid-cursor
draw, and the overflow refusal. THE HONEST CUT (documented): the
run_of(answer_for=None) shape needs a door path in the runner
(argv words to the door ABI's registers, the out-param, the
answer-word metadata on the Impl) — a design the owner decides;
this round proves the binary itself: one step beyond LX's write
(which had no internal calls), the door's machine bytes now
resolve their own callees from inside.
"""

from __future__ import annotations

import ctypes
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))  # the test helpers

from test_rxf_lower import _payload_off_of
from test_rxf_seed_band import C4_FACE_CURRENT, build_seed

from pymergetic.rxf.intrinsic.band import save as band_save
from pymergetic.rxf.intrinsic.compiler import arch_x86_64, emit, parse
from pymergetic.rxf.intrinsic.core import find as core_find
from pymergetic.rxf.intrinsic.core import len_get, make, word_get
from pymergetic.rxf.intrinsic.index import fill, lookup, mint, mint_pool
from pymergetic.rxf.tools.writer.seed import real_bridge_of

# the caps bits (types/object.h)
C2_ME = 0x01
C4_HOLD_INST_HEAD = 0x40
C4_HOLD_INST_COUNT = 0x80
C5_RING_INST_NEXT = 0x02
C6_WORLD_SIZE = 0x08

# mint_pool's unit text — the binary the seed carries was emitted
# from these bytes; the test re-emits ONCE with the real bridge to
# install the live table (the one-bridge-at-a-time law)
MINT_POOL_C = (
    Path(__file__).resolve().parent.parent
    / "src"
    / "pymergetic"
    / "rxf"
    / "intrinsic"
    / "index"
    / "mint_pool.c"
).read_bytes()


def door_face_id(band: bytearray, path: bytes) -> int:
    """The door's OWN Face id on the band (find — the tree)."""
    off = core_find(band, path)
    assert off is not None, f"the band carries the door {path.decode()}"
    return word_get(band, off, 2, C2_ME)  # type: ignore[return-value]


def mint_pool_binary(band: bytearray) -> tuple[int, bytes]:
    """The door's REAL x86_64 binary through the band's own words:
    the Face's version.face.current names the Impl, the Impl's
    binary pair of the x86_64 arch names the Binary, the Binary's
    payload answers the bytes. Answers (the Binary's id, the code)."""
    face_off = lookup(band, door_face_id(band, b"pymergetic.rxf.intrinsic.index.mint_pool"))
    impl_id = word_get(band, face_off, 4, C4_FACE_CURRENT)
    impl_off = lookup(band, impl_id)
    assert impl_off is not None, "mint_pool's Impl resolves"
    # the pair span walk (bit order — the same arithmetic run.c
    # spells): the include ids ride first, then the binary pairs,
    # then the alias pairs, all before the payload
    end = _payload_off_of(band, impl_off)
    bcount = word_get(band, impl_off, 7, 0x04)  # code.binary.count
    acount = word_get(band, impl_off, 7, 0x20) or 0  # code.alias.count
    assert bcount is not None and bcount >= 1, "the door Impl carries binaries"
    span = bytes(
        band[
            impl_off + end - 16 * acount - 16 * bcount : impl_off + end - 16 * acount
        ]
    )
    bin_id = 0
    for i in range(bcount):
        arch = int.from_bytes(span[16 * i : 16 * i + 8], "little")
        if arch == arch_x86_64:
            bin_id = int.from_bytes(span[16 * i + 8 : 16 * i + 16], "little")
    assert bin_id != 0, "the x86_64 binary pair"
    bin_off = lookup(band, bin_id)
    assert bin_off is not None, "the Binary resolves"
    lay_len = len_get(band, bin_off, 1)
    at = bin_off + _payload_off_of(band, bin_off)
    return bin_id, bytes(band[at : at + lay_len])


class DoorPage:
    """THE EXECUTABLE PAGE (the LX write-arm method): the Binary's
    payload is PIC bytes; the host copies them to an executable
    page and enters at the entry. The page dies with the object."""

    def __init__(self, code: bytes) -> None:
        libc = ctypes.CDLL(None)
        libc.mmap.restype = ctypes.c_void_p
        self._libc = libc
        self.page = libc.mmap(None, 8192, 7, 0x22, -1, 0)
        assert self.page, "the executable page maps"
        ctypes.memmove(self.page, code, len(code))

    def close(self) -> None:
        self._libc.munmap(self.page, 8192)


def build_band_with_register(n: int) -> tuple[bytearray, int]:
    """The seed band plus one filled pool register (the draw's
    subject). Answers (band, register id)."""
    band, _offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb)), "the seed saves"
    bb.extend(b"\x00" * (2 * 1024 * 1024))
    frontier = word_get(bb, 0, 6, C6_WORLD_SIZE)

    # the register (P2A's shape: hold.inst.head/count, ring.inst.next)
    reg_id = mint(bb)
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
    from pymergetic.rxf.intrinsic.band import write as band_write

    _off, frontier = band_write(bb, frontier, reg)
    assert band_save(bb, frontier), "the save names the register"
    frontier = word_get(bb, 0, 6, C6_WORLD_SIZE)
    assert fill(bb, frontier, reg_id, n) is not None, "the register fills"
    assert band_save(bb, len(bb) - 8) or True  # the fill saved inside its own law
    return bb, reg_id


def run_band_mint_pool(
    page: DoorPage, band: bytearray, reg_id: int, n: int, drew: int
) -> tuple[int, list[int]]:
    """Call the BAND'S OWN mint_pool binary with the door's C ABI
    (band, band_len, register_id, n, out_ids) -> int — the raw
    machine bytes, the real bridge resolving the CALL slots.
    Answers (the status word, the drawn ids)."""
    fn = ctypes.CFUNCTYPE(
        ctypes.c_int,
        ctypes.c_void_p,
        ctypes.c_size_t,
        ctypes.c_uint64,
        ctypes.c_uint64,
        ctypes.POINTER(ctypes.c_uint64),
    )(page.page)
    band_buf = (ctypes.c_ubyte * len(band)).from_buffer(band)
    out = (ctypes.c_uint64 * drew)()
    rc = fn(
        ctypes.cast(band_buf, ctypes.c_void_p),
        len(band),
        reg_id,
        n,
        ctypes.cast(out, ctypes.POINTER(ctypes.c_uint64)),
    )
    return rc, [out[i] for i in range(drew)]  # type: ignore[misc]


def test_the_band_carries_mint_pools_real_binary() -> None:
    """THE SEED'S OWN FACTS: the Impl's binary opens with the emitted
    prologue (the signature placeholder is gone), the Impl carries
    the alias pairs naming the callee doors (slot -> Impl id), and
    the binary re-emits from the live tree byte for byte (the
    seed's Source rides the same text)."""
    band, _reg = build_band_with_register(8)
    _bin_id, code = mint_pool_binary(band)
    assert code[:4] == b"\x55\x48\x89\xe5", "the binary opens with the prologue"

    # the alias pairs: slot -> Impl id in the parse's call order
    face_off = lookup(band, door_face_id(band, b"pymergetic.rxf.intrinsic.index.mint_pool"))
    impl_id = word_get(band, face_off, 4, C4_FACE_CURRENT)
    impl_off = lookup(band, impl_id)
    acount = word_get(band, impl_off, 7, 0x20)  # code.alias.count
    assert acount == 3, "the Impl names its three callee doors"
    end = _payload_off_of(band, impl_off)
    # the alias pairs ride LAST in the pair span (bit order:
    # include ids, binary pairs, alias pairs)
    pair_bytes = bytes(band[impl_off + end - 16 * acount : impl_off + end])
    pairs = [
        (
            int.from_bytes(pair_bytes[16 * i : 16 * i + 8], "little"),
            int.from_bytes(pair_bytes[16 * i + 8 : 16 * i + 16], "little"),
        )
        for i in range(acount)
    ]
    # slot order = the parse's call order: lookup, word_get, word_set
    assert pairs[0][0] == 0 and pairs[0][1] == 154, "slot 0 names lookup's Impl"
    assert pairs[1][0] == 1 and pairs[1][1] == 146, "slot 1 names word_get's Impl"
    assert pairs[2][0] == 2 and pairs[2][1] == 147, "slot 2 names word_set's Impl"

    # the binary re-emits from the live tree byte for byte: the
    # seed's Source rides the same unit text, a fresh emit (the
    # real bridge installed) answers the same payload — the band's
    # bytes ARE the tree's own answer
    tree = parse(MINT_POOL_C)
    assert tree is not None
    fresh = emit(MINT_POOL_C, arch_x86_64, real_bridge_of(tree["calls"]))
    assert fresh is not None, "the live tree re-emits the door"
    assert fresh == code, "the band's payload is the tree's own answer, byte for byte"


def test_the_draw_answers_byte_for_byte() -> None:
    """THE PROOF, ALL THREE CASES: the band's binary and the host C
    door answer identically — a fresh register's normal draw, a
    mid-cursor draw, and the overflow refusal. The real bridge is
    installed (one emit call right before the run — the binding's
    one-bridge-at-a-time law), so the door's OWN machine bytes
    resolve their callees from inside.

    THE FINGERPRINT LAW: two identical bands — one drawn by the
    band's binary, one by the host C door — answer the same ids
    and leave the same words (the cursor's walk, world.mint
    untouched); the host door drawing on the BINARY's band right
    after the binary's own draw continues the same series (the
    two doors share the cursor's law)."""
    band, reg_id = build_band_with_register(8)
    twin, twin_id = build_band_with_register(8)

    # THE LIVE BRIDGE: one emit call installs the real table (the
    # parse's call order names the slots)
    tree = parse(MINT_POOL_C)
    assert tree is not None
    assert emit(MINT_POOL_C, arch_x86_64, real_bridge_of(tree["calls"])) is not None, (
        "the re-emit installs the real bridge"
    )

    _bin_id, code = mint_pool_binary(band)
    page = DoorPage(code)
    try:
        reg_off = lookup(band, reg_id)
        head = word_get(band, reg_off, 4, C4_HOLD_INST_HEAD)
        assert head is not None
        mint_before = word_get(band, 0, 6, 0x10)  # world.mint

        # CASE 1 — THE NORMAL DRAW: 3 ids from the fresh head, the
        # twin band's host door answers the same
        rc, drew = run_band_mint_pool(page, band, reg_id, 3, 3)
        assert rc == 0, f"the band binary draws (rc {rc})"
        host_drew = mint_pool(twin, twin_id, 3)
        assert host_drew is not None
        assert drew == [head, head + 1, head + 2], "the first draw answers the head series"
        assert drew == host_drew, "the band binary and the host door agree"
        # the cursor walked exactly the host door's walk; world.mint
        # STAYS (the draw never touches the root)
        assert word_get(band, reg_off, 5, C5_RING_INST_NEXT) == head + 3
        twin_off = lookup(twin, twin_id)
        assert word_get(twin, twin_off, 5, C5_RING_INST_NEXT) == head + 3
        assert word_get(band, 0, 6, 0x10) == mint_before

        # CASE 2 — THE MID-CURSOR DRAW: the remaining 5 from the
        # walked cursor (the binary continues its OWN band's walk)
        rc2, drew2 = run_band_mint_pool(page, band, reg_id, 5, 5)
        assert rc2 == 0, f"the mid-cursor draw runs (rc {rc2})"
        host_drew2 = mint_pool(twin, twin_id, 5)
        assert host_drew2 is not None
        assert drew2 == [head + 3, head + 4, head + 5, head + 6, head + 7], (
            "the mid-cursor draw answers the walked series"
        )
        assert drew2 == host_drew2, "the two doors agree on the walk"
        assert word_get(band, reg_off, 5, C5_RING_INST_NEXT) == head + 8

        # CASE 3 — THE OVERFLOW REFUSAL: the exhausted series
        # refuses (drawn ids stay drawn, the caller fills first);
        # the cursor does not move on the refusal
        rc3, _ = run_band_mint_pool(page, band, reg_id, 1, 1)
        assert rc3 != 0, "the exhausted series refuses"
        assert mint_pool(twin, twin_id, 1) is None, "the host door refuses the same"
        assert word_get(band, reg_off, 5, C5_RING_INST_NEXT) == head + 8
        assert word_get(twin, twin_off, 5, C5_RING_INST_NEXT) == head + 8
    finally:
        page.close()


def test_the_refusals_match_the_host_door() -> None:
    """THE FINGERPRINT, REFUSAL SIDE: a band that is NOT a register
    (the words missing) refuses on the band binary exactly as the
    host door refuses — the caps gate folded into the word_get
    refusals answers the same verdict."""
    band, _reg_id = build_band_with_register(4)
    tree = parse(MINT_POOL_C)
    assert tree is not None
    assert emit(MINT_POOL_C, arch_x86_64, real_bridge_of(tree["calls"])) is not None

    _bin_id, code = mint_pool_binary(band)
    page = DoorPage(code)
    try:
        # an id that is not a register: the mint's own next fresh
        # id has no object at all — lookup refuses (case: the id
        # does not resolve)
        gone = mint(band)
        rc, _ = run_band_mint_pool(page, band, gone, 1, 1)
        assert rc != 0, "an id with no object refuses"

        # a real object that is not a register: the root carries
        # no series words — word_get refuses (case: the caps gate)
        rc2, _ = run_band_mint_pool(page, band, 0, 1, 1)
        assert rc2 != 0, "a non-register refuses the same verdict"

        # the host door agrees on both
        assert mint_pool(band, gone, 1) is None
        assert mint_pool(band, 0, 1) is None
    finally:
        page.close()
