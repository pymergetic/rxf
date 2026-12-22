"""The payload seal, unsealed for display — the viewer's read side.

The seal law (intrinsics.md — Compression): a sealed payload starts
with 16 header bytes — the magic ``RXFLZ4__`` then ``original_len``
u64 little endian — then the compress.pack stream. The floor's own
unpack door does the work (one defining lang — this is the same
ctypes path tools/viewer/build_sample.py's Seal rides, split out so
serve.py can share it).
"""

from __future__ import annotations

import ctypes
import shutil
import subprocess
import tempfile
from pathlib import Path

MAGIC = b"RXFLZ4__"

_so_cache: ctypes.CDLL | None = None


def _compress_so() -> ctypes.CDLL:
    global _so_cache
    if _so_cache is not None:
        return _so_cache
    root = Path(__file__).resolve().parents[2]
    units = [
        root / "src" / "pymergetic" / "rxf" / "intrinsic" / "compress" / "pack.c",
        root / "src" / "pymergetic" / "rxf" / "intrinsic" / "compress" / "unpack.c",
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
    return _so_cache


def sealed_len(payload: bytes) -> int | None:
    """The original length the seal names, or None when not sealed."""
    if len(payload) < 16 or payload[:8] != MAGIC:
        return None
    return int.from_bytes(payload[8:16], "little")


def unseal(payload: bytes) -> bytes | None:
    """The sealed payload's original bytes; None when not sealed.

    The S1 seal is two named layers (intrinsics.md — Compression):
    the 16-byte header (RXFLZ4__ + original_len) rides in front of
    compress.pack's stream, and the STREAM itself opens with the
    door's own 4-byte 'lz40' seal. The unpack door takes the whole
    STREAM (header bytes 16..), so the 16-byte header is stripped
    here and the door's seal check does the rest.
    """
    want = sealed_len(payload)
    if want is None:
        return None
    so = _compress_so()
    room = ctypes.create_string_buffer(max(want, 1))
    got = ctypes.c_size_t(want)  # io_out_len: the cap in, the answer out
    rc = so._rxf_unpack(payload[16:], len(payload) - 16, room, ctypes.byref(got))  # type: ignore[attr-defined]
    if rc != 0 or got.value != want:
        return None  # a lying length: show the sealed bytes, never guess
    return room.raw[: got.value]
