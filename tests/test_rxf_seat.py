"""The seat: the floor's own loader stub through the compiler.

Round 8 (intrinsics.md — Bootstrap: "the stub is the smallest
unit the floor has: find the magic, read the root, walk a few
names, jump — plain snippet-C (the canonical accessors, no
libc), PIC bytes like every binary"). The seat's source is a
normal source object; the floor's own compiler emits its
binaries — the same cross-emit as every intrinsic.

The proof: the emitted bytes find the band inside a packed
image. The scan folds 8-byte windows until the stamp matches,
then walks back 8-aligned candidates and VALIDATES each one —
the header walk in snippet-C (gate, extension chain, caps
bytes, small fields, words start, the caps-number-to-byte
mapping) — the candidate whose derived magic-word place IS the
stamp names the root. No false anchors: the greedy odd-byte
test alone would claim the stamp's own window.
"""

from __future__ import annotations

import ctypes
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
SRC = ROOT / "src" / "pymergetic" / "rxf"
SEAT_C = SRC / "intrinsic" / "bootstrap" / "seat.c"

sys.path.insert(0, str(HERE))  # the test helpers (build_init_band)

from pymergetic.rxf.intrinsic.compiler import arch_x86_64, emit, parse


def _mmap_exec(code: bytes) -> int:
    libc = ctypes.CDLL(None)
    libc.mmap.restype = ctypes.c_void_p
    addr = libc.mmap(
        ctypes.c_void_p(0),
        ctypes.c_size_t(8192),
        ctypes.c_int(1 | 2 | 4),
        ctypes.c_int(0x02 | 0x20),
        ctypes.c_int(-1),
        ctypes.c_size_t(0),
    )
    assert addr, "the executable page maps"
    ctypes.memmove(addr, code, len(code))
    return addr


def test_the_seat_parses() -> None:
    """The unit reads through the door-shape subset: comments,
    includes, the const image pointer, hex literals — no calls
    (the seat runs before the band, it resolves nothing)."""
    fn = parse(SEAT_C.read_bytes())
    assert fn is not None
    assert len(fn["params"]) == 3
    assert fn["calls"] == []


def test_the_seat_emits() -> None:
    code = emit(SEAT_C.read_bytes(), arch_x86_64)
    assert code is not None
    assert len(code) > 1000  # the honest scan is a few thousand bytes


def test_the_seat_finds_the_band() -> None:
    """The emitted bytes find the band inside a packed image —
    the seat's own law: [seat][band], the scan names the offset."""
    from test_rxf_bootstrap import build_init_band

    band, frontier, *_ = build_init_band()
    image = bytearray(4096)
    image[:64] = b"\xab" * 64  # the loader bytes
    image[64 : 64 + frontier] = band[:frontier]

    code = emit(SEAT_C.read_bytes(), arch_x86_64)
    assert code is not None
    addr = _mmap_exec(bytes(code))
    fn = ctypes.CFUNCTYPE(
        ctypes.c_int, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)
    )(addr)
    out = ctypes.c_size_t(0)
    rc = fn(bytes(image), len(image), ctypes.byref(out))
    assert rc == 0, "the seat answers the find"
    assert out.value == 64, f"the band sits behind the loader bytes, got {out.value}"


def test_the_seat_refuses_noise() -> None:
    """An image with no band answers -1."""
    code = emit(SEAT_C.read_bytes(), arch_x86_64)
    assert code is not None
    addr = _mmap_exec(bytes(code))
    fn = ctypes.CFUNCTYPE(
        ctypes.c_int, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)
    )(addr)
    out = ctypes.c_size_t(0)
    rc = fn(b"\xab" * 256, 256, ctypes.byref(out))
    assert rc == -1, "noise holds no band"


def test_the_seat_finds_the_band_at_zero() -> None:
    """A bare band (no loader bytes) sits at offset 0."""
    from test_rxf_bootstrap import build_init_band

    band, frontier, *_ = build_init_band()
    image = bytearray(4096)
    image[:frontier] = band[:frontier]

    code = emit(SEAT_C.read_bytes(), arch_x86_64)
    assert code is not None
    addr = _mmap_exec(bytes(code))
    fn = ctypes.CFUNCTYPE(
        ctypes.c_int, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)
    )(addr)
    out = ctypes.c_size_t(0)
    rc = fn(bytes(image), len(image), ctypes.byref(out))
    assert rc == 0
    assert out.value == 0
