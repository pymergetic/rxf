"""Build the sample band file the viewer opens — the honest way.

The report names the exact command:

    python tools/viewer/build_sample.py <out.band>
    python tools/viewer/build_sample.py --lz4 <out.band>
    python tools/viewer/serve.py <out.band>

The builder reuses the seed path the suite already proves
(``tests/test_rxf_seed_band.py``): the docs' tree
(docs/specs/architecture/seed.md — 369 objects), laid with the
python seat's writer face (``pymergetic.rxf.intrinsic.band``),
saved (the index pairs follow the walk), written to the path the
owner names. Off-band, reader-only: nothing here touches ``src/``.

``--lz4`` seals the fat payloads (intrinsics.md — Compression, the
S1 seal): every Source and Header payload over 256 bytes rides as
sealed bytes — a 16-byte header (the magic ``RXFLZ4__`` + the
original length, u64 little endian) in front of the LZ4 block
stream the floor's own ``compress.pack`` unit emits. The
compressor is the C door (the one defining lang): the builder
compiles the floor's units into a throwaway shared object with the
compiler the suite itself uses and drives them through ctypes —
never a second implementation. The viewer shows sealed payloads
as bytes this round; a follow-up can teach the page to unpack for
display.
"""

from __future__ import annotations

import ctypes
import shutil
import subprocess
import sys
import tempfile
from collections.abc import Callable
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))

from pymergetic.rxf.intrinsic.band import save as band_save
from tests.test_rxf_seed_band import build_seed

# the seal's byte layout (docs/specs/architecture/intrinsics.md —
# Compression): magic (8) + original_len (u64 LE) + the LZ4 stream
SEAL_MAGIC = b"RXFLZ4__"
SEAL_HEADER_LEN = 16
SEAL_MIN_PAYLOAD = 256  # payloads under this stay plain: the header costs more than it saves


def sealed_is(payload: bytes) -> bool:
    """The magic names the seal (intrinsics.md): 8 bytes 'RXFLZ4__'."""
    return len(payload) >= SEAL_HEADER_LEN and payload[:8] == SEAL_MAGIC


def _compress_so(tmp: Path) -> Path:
    """The floor's own compress units as a shared object — the C door,
    never a second implementation (one defining lang)."""
    root = Path(__file__).resolve().parents[2]
    units = [
        root / "src" / "pymergetic" / "rxf" / "intrinsic" / "compress" / "pack.c",
        root / "src" / "pymergetic" / "rxf" / "intrinsic" / "compress" / "unpack.c",
    ]
    out = tmp / "rxf_compress.so"
    done = subprocess.run(
        [
            shutil.which("gcc") or "gcc",
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            "-fPIC",
            "-shared",
            f"-I{root / 'src'}",
            *map(str, units),
            "-o",
            str(out),
        ],
        capture_output=True,
        text=True,
        check=False,
    )
    if done.returncode != 0:
        raise RuntimeError(f"the compress units do not build:\n{done.stdout}\n{done.stderr}")
    return out


class Seal:
    """The payload seal through the floor's own LZ4 doors."""

    def __init__(self) -> None:
        self._tmp = tempfile.TemporaryDirectory()  # freed by close()
        so_path = _compress_so(Path(self._tmp.name))
        self._so = ctypes.CDLL(str(so_path))
        self._pack = self._so.pymergetic_rxf_intrinsic_compress_pack
        self._pack.restype = ctypes.c_int
        self._pack.argtypes = [
            ctypes.c_char_p,
            ctypes.c_size_t,
            ctypes.c_char_p,
            ctypes.c_size_t,
            ctypes.POINTER(ctypes.c_size_t),
        ]
        self._unpack = self._so.pymergetic_rxf_intrinsic_compress_unpack
        self._unpack.restype = ctypes.c_int
        self._unpack.argtypes = [
            ctypes.c_char_p,
            ctypes.c_size_t,
            ctypes.c_char_p,
            ctypes.POINTER(ctypes.c_size_t),
        ]

    def close(self) -> None:
        self._tmp.cleanup()

    def pack(self, payload: bytes) -> bytes:
        """compress.pack: the LZ4 block stream (the 'lz40' seal inside)."""
        cap = len(payload) + len(payload) // 255 + 16
        out = ctypes.create_string_buffer(cap)
        out_len = ctypes.c_size_t(0)
        rc = self._pack(payload, len(payload), out, cap, ctypes.byref(out_len))
        if rc != 0:
            raise RuntimeError("compress.pack refuses the payload")
        return out.raw[: out_len.value]

    def unpack(self, stream: bytes) -> bytes:
        """compress.unpack: the LZ4 block stream back to the payload."""
        cap = len(stream) * 8 + 64
        out = ctypes.create_string_buffer(cap)
        out_len = ctypes.c_size_t(cap)
        rc = self._unpack(stream, len(stream), out, ctypes.byref(out_len))
        if rc != 0:
            raise RuntimeError("compress.unpack refuses the stream")
        return out.raw[: out_len.value]

    def seal(self, payload: bytes) -> bytes:
        """The sealed payload: the 16-byte header + the LZ4 stream."""
        stream = self.pack(payload)
        return SEAL_MAGIC + len(payload).to_bytes(8, "little") + stream

    def unseal(self, payload: bytes) -> bytes:
        """The reader's law: magic -> unpack and check the length word."""
        if not sealed_is(payload):
            return payload  # a plain payload stands as it is
        told = int.from_bytes(payload[8:16], "little")
        plain = self._unpack_into(payload[SEAL_HEADER_LEN:], told)
        if len(plain) != told:
            raise RuntimeError("the seal's length word lies")
        return plain

    def _unpack_into(self, stream: bytes, cap: int) -> bytes:
        """compress.unpack into a buffer of the named cap."""
        out = ctypes.create_string_buffer(cap)
        out_len = ctypes.c_size_t(cap)
        rc = self._unpack(stream, len(stream), out, ctypes.byref(out_len))
        if rc != 0:
            raise RuntimeError("compress.unpack refuses the stream")
        return out.raw[: out_len.value]

    def transform(self, payload: bytes) -> bytes:
        """The build_sample payload law: seal the fat payloads, keep the
        rest plain; a seal that saves nothing stays plain too."""
        if len(payload) <= SEAL_MIN_PAYLOAD:
            return payload
        sealed = self.seal(payload)
        if len(sealed) >= len(payload):
            return payload  # the seal saves nothing: plain is the honest shape
        return sealed


def main(argv: list[str] | None = None) -> int:
    args = sys.argv[1:] if argv is None else argv
    lz4 = "--lz4" in args
    args = [a for a in args if a != "--lz4"]
    if len(args) != 1:
        print(
            "usage: python tools/viewer/build_sample.py [--lz4] <out.band>",
            file=sys.stderr,
        )
        return 2
    out = Path(args[0])
    seal: Seal | None = None
    transform: Callable[[bytes], bytes] | None = None
    if lz4:
        seal = Seal()
        transform = seal.transform
    try:
        band, _offsets = build_seed(transform)
        bb = bytearray(band)
    finally:
        if seal is not None:
            seal.close()
    assert band_save(bb, len(bb)) is True, "the save freezes the seed"
    out.write_bytes(bb)
    print(f"the sample band: {out} ({len(bb)} bytes, 369 objects)", file=sys.stderr)
    if lz4:
        print(
            f"the seal: Source/Header payloads over {SEAL_MIN_PAYLOAD} bytes "
            f"ride sealed (magic {SEAL_MAGIC!r})",
            file=sys.stderr,
        )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
