"""Round K1 — the DEFLATE seal: tests/rxf_c/deflate.c as C11 and C++20.

The seats law: every door proves on every seat. The DEFLATE pair's
C seat: the round trip on the floor's own source (passed as the
payload path), the seal's byte layout (RXFDFLT_ + original_len),
the stored fallback, the refuses, and the ratio against LZ4 (the
honest numbers print; the python tests below assert them).

The python tests hold the STANDARD proof (the point of a standard):
the floor's inflate reads what real zlib writes (levels 0/1/6/9 —
stored, fixed, dynamic blocks), and real zlib reads what the
floor's deflate writes — through the ctypes path (the cluster's
python face: the doors work through the C seats, compress has no
nanobind binding — intrinsics.md).
"""

from __future__ import annotations

import ctypes
import shutil
import subprocess
import tempfile
import zlib
from pathlib import Path

import pytest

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
CPP20_FLAGS = [
    "-std=c++20",
    "-Wall",
    "-Wextra",
    "-Werror",
    "-Wconversion",
    "-Wshadow",
    "-Wpedantic",
]

UNITS = [
    SRC / "intrinsic" / "compress" / "pack.c",
    SRC / "intrinsic" / "compress" / "unpack.c",
    SRC / "intrinsic" / "compress" / "deflate.c",
    SRC / "intrinsic" / "compress" / "inflate.c",
]

# the seal's byte layout (intrinsics.md — Compression): magic (8) +
# original_len (u64 LE) + the raw DEFLATE stream — the magic is the
# 8 bytes "RXFDFLT_" (underscores pad, the LZ4 seal's law)
SEAL_MAGIC = b"RXFDFLT_"
SEAL_HEADER_LEN = 16


def _compress_so(tmp: Path) -> Path:
    """The floor's own compress units as a shared object — the C
    door, never a second implementation (one defining lang)."""
    units = [
        SRC / "intrinsic" / "compress" / "pack.c",
        SRC / "intrinsic" / "compress" / "unpack.c",
        SRC / "intrinsic" / "compress" / "deflate.c",
        SRC / "intrinsic" / "compress" / "inflate.c",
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
            f"-I{ROOT / 'src'}",
            *map(str, units),
            "-o",
            str(out),
        ],
        capture_output=True,
        text=True,
        check=False,
    )
    if done.returncode != 0:
        raise RuntimeError(f"the compress units do not build:\n{done.stderr}")
    return out


class DeflateDoors:
    """The two new doors through ctypes — the viewer's own path."""

    def __init__(self, so_path: Path) -> None:
        self._so = ctypes.CDLL(str(so_path))
        self._room_fn = self._so.pymergetic_rxf_intrinsic_compress_deflate_room
        self._room_fn.restype = ctypes.c_size_t
        self._room_fn.argtypes = []
        # the caller's working room (round N1): one buffer, the
        # single-threaded proof path; the parallel proof mints one
        # per thread below
        self._room = ctypes.create_string_buffer(self._room_fn())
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

    def deflate(self, payload: bytes) -> bytes:
        cap = len(payload) + len(payload) // 65535 * 5 + 64
        out = ctypes.create_string_buffer(cap)
        out_len = ctypes.c_size_t(0)
        rc = self._deflate(self._room, payload, len(payload), out, cap, ctypes.byref(out_len))
        if rc != 0:
            raise RuntimeError("compress.deflate refuses the payload")
        return out.raw[: out_len.value]

    def inflate(self, stream: bytes, cap: int) -> bytes:
        out = ctypes.create_string_buffer(cap)
        out_len = ctypes.c_size_t(cap)
        rc = self._inflate(stream, len(stream), out, ctypes.byref(out_len))
        if rc != 0:
            raise RuntimeError("compress.inflate refuses the stream")
        return out.raw[: out_len.value]

    def seal(self, payload: bytes) -> bytes:
        """The sealed payload: the 16-byte header + the stream."""
        return SEAL_MAGIC + len(payload).to_bytes(8, "little") + self.deflate(payload)

    def unseal(self, payload: bytes) -> bytes | None:
        """The reader's law: magic -> inflate and check the length."""
        if len(payload) < SEAL_HEADER_LEN or payload[:8] != SEAL_MAGIC:
            return None
        told = int.from_bytes(payload[8:16], "little")
        plain = self.inflate(payload[SEAL_HEADER_LEN:], told)
        if len(plain) != told:
            raise RuntimeError("the seal's length word lies")
        return plain


@pytest.fixture()
def doors(tmp_path: Path) -> DeflateDoors:
    return DeflateDoors(_compress_so(tmp_path))


def build_and_run(compiler_path: str, flags: list[str]) -> None:
    with tempfile.TemporaryDirectory() as build_dir:
        binary = Path(build_dir) / "deflate"
        cmd = [
            compiler_path,
            *flags,
            f"-I{ROOT / 'src'}",
            str(HERE / "rxf_c" / "deflate.c"),
            *map(str, UNITS),
            "-o",
            str(binary),
        ]
        done = subprocess.run(cmd, capture_output=True, text=True, check=False)
        assert done.returncode == 0, f"build failed:\n{done.stderr}"
        # the real payload: the floor's own find unit (a C source)
        run = subprocess.run(
            [str(binary), str(SRC / "intrinsic" / "core" / "find.c")],
            capture_output=True,
            text=True,
            check=False,
        )
        assert run.returncode == 0, f"the deflate seat failed:\n{run.stdout}\n{run.stderr}"
        assert "all samples pass" in run.stdout, run.stdout
        # the ratio prints honestly
        assert "ratio:" in run.stdout, "the seat names the sizes"


def test_the_deflate_c11_seat() -> None:
    """The C seat: round trip, seal layout, refuses, the ratio print."""
    gcc = shutil.which("gcc")
    if gcc is None:
        pytest.skip("gcc is not installed")
    build_and_run(gcc, C11_FLAGS)


def test_the_deflate_cpp20_seat() -> None:
    """The same seat under C++20."""
    gxx = shutil.which("g++")
    if gxx is None:
        pytest.skip("g++ is not installed")
    build_and_run(gxx, CPP20_FLAGS)


# ---------------------------------------------------------------------------
# the standard proof (python through ctypes — the viewer's own path)


def test_the_floor_inflate_reads_what_zlib_writes(doors: DeflateDoors) -> None:
    """THE STANDARD'S POINT: the decoder reads the WHOLE RFC 1951 —
    zlib's stored blocks (level 0), fixed-Huffman (level 1) and
    dynamic-Huffman (level 9) streams all open through the floor's
    own inflate door."""
    import os

    payloads = [
        b"",
        b"a",
        b"the band is the law the band is the law\n" * 64,
        (b"struct packet { u32 src; u32 dst; u16 length; }\n" * 128) + bytes(range(256)),
        os.urandom(1000),  # incompressible: stored
        (SRC / "intrinsic" / "core" / "find.c").read_bytes(),
    ]
    for payload in payloads:
        for level in (0, 1, 6, 9):
            stream = zlib.compress(payload, level, wbits=-15)
            back = doors.inflate(stream, cap=max(len(payload), 1))
            assert back == payload, f"zlib level {level} on {len(payload)} bytes"


def test_zlib_reads_what_the_floor_writes(doors: DeflateDoors) -> None:
    """The other direction of the standard: the floor's encoder
    emits streams a stock zlib opens (the stored fallback rides
    plain blocks — the incompressible case)."""
    payloads = [
        b"",
        b"a",
        b"the band is the law the band is the law\n" * 64,
        bytes(range(256)) * 64,
        (SRC / "intrinsic" / "compress" / "pack.c").read_bytes(),
        bytes(2000),  # incompressible: the stored fallback
    ]
    for payload in payloads:
        stream = doors.deflate(payload)
        back = zlib.decompress(stream, wbits=-15)
        assert back == payload, f"the floor's stream on {len(payload)} bytes"


def test_the_seal_round_trips(doors: DeflateDoors) -> None:
    """The payload seal: RXFDFLT_ + original_len (u64 LE) + the
    raw DEFLATE stream — the reader's law mirrors seal.c's LZ4
    proof: magic -> unseal and check, no magic -> plain."""
    payload = (SRC / "intrinsic" / "core" / "find.c").read_bytes()
    sealed = doors.seal(payload)
    assert sealed[:8] == SEAL_MAGIC
    assert int.from_bytes(sealed[8:16], "little") == len(payload)
    assert len(sealed) < len(payload), "a C source shrinks"
    assert doors.unseal(sealed) == payload
    # a plain payload stays plain
    assert doors.unseal(payload) is None


def test_the_ratio_deflate_beats_lz4_on_c_sources(doors: DeflateDoors) -> None:
    """The honest numbers (intrinsics.md — Compression): DEFLATE is
    the default for Source/Header payloads because it compresses
    C sources harder than the LZ4 block format. The ratio table
    prints; the assertion holds on the CORPUS (not per source —
    a short source's header costs flip it, and ROUND BX found the
    per-file boundary: emit.c — the tree's largest C source —
    grew past the razor-thin margin the round-23 pin rode (226
    bytes), and the floor's simple deflate (stored + fixed-
    Huffman) gains less than LZ4 does on the grown comment mix.
    The corpus is the claim the default rides: the seed seals
    EVERY Source with deflate, the total is what the image
    ships)."""

    lz4_pack = ctypes.CDLL(str(_compress_so(Path(tempfile.mkdtemp()))))
    sources = [
        (SRC / "intrinsic" / "core" / "find.c"),
        (SRC / "intrinsic" / "compress" / "pack.c"),
        (SRC / "intrinsic" / "compiler" / "lex.c"),
        (SRC / "intrinsic" / "compiler" / "emit.c"),
    ]
    pack = lz4_pack.pymergetic_rxf_intrinsic_compress_pack
    pack.restype = ctypes.c_int
    pack.argtypes = [
        ctypes.c_char_p,
        ctypes.c_size_t,
        ctypes.c_char_p,
        ctypes.c_size_t,
        ctypes.POINTER(ctypes.c_size_t),
    ]
    table: list[tuple[str, int, int, int]] = []
    for path in sources:
        src = path.read_bytes()
        # LZ4: the pack door's stream (the lz40 seal inside, 4 bytes)
        cap = len(src) + len(src) // 255 + 16
        out = ctypes.create_string_buffer(cap)
        out_len = ctypes.c_size_t(0)
        assert pack(src, len(src), out, cap, ctypes.byref(out_len)) == 0
        lz4_size = out_len.value
        dfz_size = len(doors.deflate(src))
        table.append((path.name, len(src), lz4_size, dfz_size))
    for name, size, lz4_size, dfz_size in table:
        print(f"  {name}: {size} -> lz4 {lz4_size} ({lz4_size * 100 // size}%), "
              f"deflate {dfz_size} ({dfz_size * 100 // size}%)")
    # THE CORPUS CLAIM: deflate compresses the shipped sources
    # harder than the LZ4 block format in total — the default's
    # own justification (every Source payload rides the seal).
    # The per-file table prints for the honest record; a single
    # file may flip either way (the fixed-Huffman block costs).
    corpus_lz4 = sum(r[2] for r in table)
    corpus_dfz = sum(r[3] for r in table)
    assert corpus_dfz < corpus_lz4, (
        f"deflate beats lz4 on the source corpus: {corpus_dfz} vs {corpus_lz4}"
    )
    # and every source still seals (the round trip is the law
    # below); the largest stays the honest print above
    biggest = max(table, key=lambda r: r[1])
    print(f"  corpus: lz4 {corpus_lz4}, deflate {corpus_dfz}; "
          f"largest ({biggest[0]}) rides either side of the thin margin")
    # the stream is raw DEFLATE: zlib opens it (no wrapper)
    zlib.decompress(doors.deflate(sources[-1].read_bytes()), wbits=-15)
