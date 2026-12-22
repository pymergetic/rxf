"""The payload seal, unsealed for display — the viewer's read side.

The seal law (intrinsics.md — Compression): a sealed payload starts
with 16 header bytes — a magic that names the compression law,
then ``original_len`` u64 little endian — then the law's stream.
Two magics (round K1): ``RXFLZ4__`` names the LZ4 block stream
(``compress.pack``/``unpack``, the round-S1 seal), ``RXFDFLT_``
names the raw DEFLATE stream (``compress.deflate``/``inflate``,
RFC 1951 — the default for Source/Header payloads). The floor's
own doors do the work (one defining lang — this is the same
ctypes path tools/viewer/build_sample.py's Seal rides, split out
so serve.py can share it).
"""

from __future__ import annotations

import ctypes
import shutil
import subprocess
import tempfile
from pathlib import Path

MAGIC_LZ4 = b"RXFLZ4__"
MAGIC_DEFLATE = b"RXFDFLT_"

_so_cache: ctypes.CDLL | None = None


def _compress_so() -> ctypes.CDLL:
    global _so_cache
    if _so_cache is not None:
        return _so_cache
    root = Path(__file__).resolve().parents[2]
    units = [
        root / "src" / "pymergetic" / "rxf" / "intrinsic" / "compress" / "pack.c",
        root / "src" / "pymergetic" / "rxf" / "intrinsic" / "compress" / "unpack.c",
        root / "src" / "pymergetic" / "rxf" / "intrinsic" / "compress" / "deflate.c",
        root / "src" / "pymergetic" / "rxf" / "intrinsic" / "compress" / "inflate.c",
    ]
    tmp = tempfile.mkdtemp(prefix="rxf_viewer_unseal_")
    out = Path(tmp) / "rxf_compress.so"
    done = subprocess.run(
        [
            shutil.which("gcc") or "gcc",
            "-std=c11", "-Wall", "-Wextra", "-Werror", "-fPIC", "-shared",
            f"-I{root / 'src'}",
            *map(str, units),
            "-o", str(out),
        ],
        capture_output=True, text=True, check=False,
    )
    if done.returncode != 0:
        raise RuntimeError(f"the compress units do not build:\n{done.stderr}")
    _so_cache = ctypes.CDLL(str(out))
    unpack = _so_cache.pymergetic_rxf_intrinsic_compress_unpack
    unpack.restype = ctypes.c_int
    unpack.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_char_p,
                       ctypes.POINTER(ctypes.c_size_t)]
    _so_cache._rxf_unpack = unpack  # type: ignore[attr-defined]
    inflate = _so_cache.pymergetic_rxf_intrinsic_compress_inflate
    inflate.restype = ctypes.c_int
    inflate.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_char_p,
                        ctypes.POINTER(ctypes.c_size_t)]
    _so_cache._rxf_inflate = inflate  # type: ignore[attr-defined]
    return _so_cache


def sealed_len(payload: bytes) -> int | None:
    """The original length the seal names, or None when not sealed
    (either magic — both carry the same length word)."""
    if len(payload) < 16 or payload[:8] not in (MAGIC_LZ4, MAGIC_DEFLATE):
        return None
    return int.from_bytes(payload[8:16], "little")


def unseal(payload: bytes) -> bytes | None:
    """The sealed payload's original bytes; None when not sealed.

    The magic names the law (intrinsics.md — Compression):
    ``RXFLZ4__`` opens through compress.unpack (the stream itself
    rides the door's own 'lz40' seal), ``RXFDFLT_`` opens through
    compress.inflate (a raw RFC 1951 stream). A length word that
    lies refuses — show the sealed bytes, never guess.
    """
    want = sealed_len(payload)
    if want is None:
        return None
    so = _compress_so()
    room = ctypes.create_string_buffer(max(want, 1))
    got = ctypes.c_size_t(max(want, 1))  # io_out_len: the cap in, the answer out
    if payload[:8] == MAGIC_LZ4:
        rc = so._rxf_unpack(payload[16:], len(payload) - 16, room, ctypes.byref(got))  # type: ignore[attr-defined]
    else:
        rc = so._rxf_inflate(payload[16:], len(payload) - 16, room, ctypes.byref(got))  # type: ignore[attr-defined]
    if rc != 0 or got.value != want:
        return None  # a lying length: show the sealed bytes, never guess
    return room.raw[: got.value]
