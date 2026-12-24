"""Build the sample band file the viewer opens — the honest way.

The report names the exact command:

    python tools/viewer/build_sample.py <out.band>
    python tools/viewer/build_sample.py --lz4 <out.band>
    python tools/viewer/serve.py <out.band>

The builder reuses the seed path the suite already proves
(``tests/test_rxf_seed_band.py``): the docs' tree
(docs/specs/architecture/seed.md — 6026 objects after round 22:
the seed carries the selfhost family), laid with the
python seat's writer face (``pymergetic.rxf.intrinsic.band``),
saved (the index pairs follow the walk), written to the path the
owner names. Off-band, reader-only: nothing here touches ``src/``.

THE SEAL (intrinsics.md — Compression, round K1): the fat
payloads — every Source and Header payload over 256 bytes — ride
as sealed bytes, a 16-byte header (the magic + the original
length, u64 little endian) in front of the compressed stream.
Two laws name themselves in the magic:

- ``--deflate`` (the DEFAULT, no flag): the magic ``RXFDFLT_``
  in front of the raw DEFLATE stream (RFC 1951) the floor's own
  ``compress.deflate`` unit emits — the owner's law: DEFLATE is
  the standard for sources (the Huffman literals cost bits, the
  LZ4 block format costs bytes).
- ``--lz4``: the magic ``RXFLZ4__`` in front of the LZ4 block
  stream ``compress.pack`` emits (the round-S1 seal, kept).

The compressors are the C doors (the one defining lang): the
builder compiles the floor's units into a throwaway shared
object with the compiler the suite itself uses and drives them
through ctypes — never a second implementation. The viewer's
unseal reads both magics back.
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

# the two seals' byte layout (docs/specs/architecture/intrinsics.md —
# Compression): magic (8) + original_len (u64 LE) + the stream
LZ4_MAGIC = b"RXFLZ4__"
DEFLATE_MAGIC = b"RXFDFLT_"
SEAL_MAGIC = DEFLATE_MAGIC  # the default law's magic (kept for the S1 test pins)
SEAL_HEADER_LEN = 16
SEAL_MIN_PAYLOAD = 256  # payloads under this stay plain: the header costs more than it saves


def sealed_is(payload: bytes) -> bool:
    """Either magic names a seal (intrinsics.md): 8 bytes."""
    return len(payload) >= SEAL_HEADER_LEN and payload[:8] in (LZ4_MAGIC, DEFLATE_MAGIC)


def _compress_so(tmp: Path) -> Path:
    """The floor's own compress units as a shared object — the C door,
    never a second implementation (one defining lang)."""
    root = Path(__file__).resolve().parents[2]
    units = [
        root / "src" / "pymergetic" / "rxf" / "intrinsic" / "compress" / "pack.c",
        root / "src" / "pymergetic" / "rxf" / "intrinsic" / "compress" / "unpack.c",
        root / "src" / "pymergetic" / "rxf" / "intrinsic" / "compress" / "deflate.c",
        root / "src" / "pymergetic" / "rxf" / "intrinsic" / "compress" / "inflate.c",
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
    """The payload seal through the floor's own compress doors —
    both laws, one class: pack/unpack (the LZ4 law) and
    deflate/inflate (the DEFLATE law, the source default)."""

    def __init__(self) -> None:
        self._tmp = tempfile.TemporaryDirectory()  # freed by close()
        so_path = _compress_so(Path(self._tmp.name))
        self._so = ctypes.CDLL(str(so_path))
        # the caller's working room (round N1): the door races
        # nothing — the room is ours, one buffer per Seal
        self._room_fn = self._so.pymergetic_rxf_intrinsic_compress_deflate_room
        self._room_fn.restype = ctypes.c_size_t
        self._room_fn.argtypes = []
        self._deflate_room = ctypes.create_string_buffer(self._room_fn())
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
        self._deflate = self._so.pymergetic_rxf_intrinsic_compress_deflate
        self._deflate.restype = ctypes.c_int
        self._deflate.argtypes = [
            ctypes.c_void_p,
            ctypes.c_char_p,
            ctypes.c_size_t,
            ctypes.c_char_p,
            ctypes.c_size_t,
            ctypes.POINTER(ctypes.c_size_t),
        ]
        self._inflate = self._so.pymergetic_rxf_intrinsic_compress_inflate
        self._inflate.restype = ctypes.c_int
        self._inflate.argtypes = [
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

    def deflate(self, payload: bytes) -> bytes:
        """compress.deflate: the raw DEFLATE stream (RFC 1951)."""
        cap = len(payload) + len(payload) // 65535 * 5 + 64
        out = ctypes.create_string_buffer(cap)
        out_len = ctypes.c_size_t(0)
        rc = self._deflate(
            self._deflate_room, payload, len(payload), out, cap, ctypes.byref(out_len)
        )
        if rc != 0:
            raise RuntimeError("compress.deflate refuses the payload")
        return out.raw[: out_len.value]

    def inflate(self, stream: bytes, cap: int) -> bytes:
        """compress.inflate: the raw DEFLATE stream back to the payload."""
        out = ctypes.create_string_buffer(max(cap, 1))
        out_len = ctypes.c_size_t(max(cap, 1))
        rc = self._inflate(stream, len(stream), out, ctypes.byref(out_len))
        if rc != 0:
            raise RuntimeError("compress.inflate refuses the stream")
        return out.raw[: out_len.value]

    def seal(self, payload: bytes, law: str = "deflate") -> bytes:
        """The sealed payload: the 16-byte header + the law's stream."""
        if law == "lz4":
            return LZ4_MAGIC + len(payload).to_bytes(8, "little") + self.pack(payload)
        return DEFLATE_MAGIC + len(payload).to_bytes(8, "little") + self.deflate(payload)

    def unseal(self, payload: bytes) -> bytes:
        """The reader's law: the magic names the law, the stream
        opens through its door, the length word must hold."""
        if not sealed_is(payload):
            return payload  # a plain payload stands as it is
        told = int.from_bytes(payload[8:16], "little")
        if payload[:8] == LZ4_MAGIC:
            plain = self._unpack_into(payload[SEAL_HEADER_LEN:], told)
        else:
            plain = self.inflate(payload[SEAL_HEADER_LEN:], told)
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

    def transform_law(self, law: str) -> Callable[[bytes], bytes]:
        """The build_sample payload law as a callable: seal the fat
        payloads under the named law, keep the rest plain; a seal
        that saves nothing stays plain too."""

        def transform(payload: bytes) -> bytes:
            if len(payload) <= SEAL_MIN_PAYLOAD:
                return payload
            sealed = self.seal(payload, law)
            if len(sealed) >= len(payload):
                return payload  # the seal saves nothing: plain is the honest shape
            return sealed

        return transform


def main(argv: list[str] | None = None) -> int:
    args = sys.argv[1:] if argv is None else argv
    lz4 = "--lz4" in args
    args = [a for a in args if a not in ("--lz4", "--deflate")]
    if len(args) != 1:
        print(
            "usage: python tools/viewer/build_sample.py [--lz4|--deflate] <out.band>",
            file=sys.stderr,
        )
        return 2
    out = Path(args[0])
    law = "lz4" if lz4 else "deflate"  # the owner's law: deflate is the default
    seal = Seal()
    transform = seal.transform_law(law)
    try:
        band, _offsets = build_seed(transform)
        bb = bytearray(band)
    finally:
        seal.close()
    assert band_save(bb, len(bb)) is True, "the save freezes the seed"
    out.write_bytes(bb)
    magic = LZ4_MAGIC if lz4 else DEFLATE_MAGIC
    from pymergetic.rxf.intrinsic.core import word_get

    print(
        f"the sample band: {out} ({len(bb)} bytes, {word_get(bb, 0, 6, 0x10)} objects)",
        file=sys.stderr,
    )
    print(
        f"the seal: Source/Header payloads over {SEAL_MIN_PAYLOAD} bytes "
        f"ride sealed (law {law}, magic {magic!r})",
        file=sys.stderr,
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
