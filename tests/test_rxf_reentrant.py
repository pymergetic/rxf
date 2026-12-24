"""Round N1 — the floor goes reentrant: lower and deflate lose
their statics.

The two doors the owner's list named (rust-seat.md's Known limits)
kept their working state in static room; the seats serialized with
locks. This round the floor pays its debt:

- flow.lower: parse/build state on the CALL STACK (parse ~35 KiB,
  lines 1.2 KiB, build ~80 B, module facts ~15 KiB — the door's
  whole life is one call deep)
- compress.deflate: the hash chain + token buffer (~656 KiB) in a
  CALLER-PROVIDED context struct — the door's signature grew the
  ctx pointer, pymergetic_rxf_intrinsic_compress_deflate_room()
  names the size

The proofs here:

1. the C seat — tests/rxf_c/reentrant.c: two LOWERINGS in PARALLEL
   PTHREADS over different texts/bands (byte-identical to the
   serial answers), two DEFLATES in parallel through two contexts
   (byte-identical, both round-trip through inflate). Built in C11
   and C++20 under the strict flags; pthreads, not C11 threads
   (the seats' -std=c11 -Wpedantic flags and glibc's threading
   law — the honest set the runners link everywhere).
2. the python seat — ctypes over the floor's own units (compress
   has no nanobind binding, intrinsics.md — the viewer's own
   path): two compressions in PARALLEL PYTHON THREADS (ctypes
   releases the GIL in the call) over different texts, each with
   its own context, byte-identical to the serial answers.
"""

from __future__ import annotations

import ctypes
import shutil
import subprocess
import tempfile
import threading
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
    "-pthread",
]
CPP20_FLAGS = [
    "-std=c++20",
    "-Wall",
    "-Wextra",
    "-Werror",
    "-Wconversion",
    "-Wshadow",
    "-Wpedantic",
    "-pthread",
]

# the floor units the proof links — the same set
# tests/test_rxf_lower_c.py builds (the whole flow + the tree
# doors the lowering walks)
UNITS = [
    SRC / "intrinsic" / "core" / "measure.c",
    SRC / "intrinsic" / "core" / "word_get.c",
    SRC / "intrinsic" / "core" / "word_set.c",
    SRC / "intrinsic" / "core" / "len_get.c",
    SRC / "intrinsic" / "core" / "bytes_get.c",
    SRC / "intrinsic" / "core" / "bytes_set.c",
    SRC / "intrinsic" / "core" / "find.c",
    SRC / "intrinsic" / "core" / "make.c",
    SRC / "intrinsic" / "band" / "open.c",
    SRC / "intrinsic" / "band" / "walk.c",
    SRC / "intrinsic" / "band" / "write.c",
    SRC / "intrinsic" / "band" / "save.c",
    SRC / "intrinsic" / "index" / "lookup.c",
    SRC / "intrinsic" / "index" / "chain.c",
    SRC / "intrinsic" / "index" / "next.c",
    SRC / "intrinsic" / "index" / "build.c",
    SRC / "intrinsic" / "bootstrap" / "pack.c",
    SRC / "intrinsic" / "bootstrap" / "unpack.c",
    SRC / "intrinsic" / "bootstrap" / "setup.c",
    SRC / "intrinsic" / "compiler" / "lex.c",
    SRC / "intrinsic" / "compiler" / "parse.c",
    SRC / "intrinsic" / "compiler" / "emit.c",
    SRC / "intrinsic" / "compiler" / "compile.c",
    SRC / "intrinsic" / "compiler" / "tier.c",
    SRC / "intrinsic" / "flow" / "value.c",
    SRC / "intrinsic" / "flow" / "compose.c",
    SRC / "intrinsic" / "flow" / "step.c",
    SRC / "intrinsic" / "flow" / "run.c",
    SRC / "intrinsic" / "flow" / "lower.c",
    SRC / "intrinsic" / "flow" / "print.c",
    SRC / "intrinsic" / "edition" / "make.c",
    SRC / "intrinsic" / "edition" / "move.c",
    SRC / "intrinsic" / "edition" / "release.c",
    SRC / "intrinsic" / "op" / "__init__.c",
    SRC / "intrinsic" / "op" / "word_add.c",
    SRC / "intrinsic" / "op" / "word_sub.c",
    SRC / "intrinsic" / "op" / "word_mul.c",
    SRC / "intrinsic" / "op" / "word_div.c",
    SRC / "intrinsic" / "op" / "word_mod.c",
    SRC / "intrinsic" / "op" / "word_lt.c",
    SRC / "intrinsic" / "op" / "word_gt.c",
    SRC / "intrinsic" / "op" / "word_le.c",
    SRC / "intrinsic" / "op" / "word_ge.c",
    SRC / "intrinsic" / "op" / "word_eq.c",
    SRC / "intrinsic" / "op" / "word_ne.c",
    SRC / "intrinsic" / "op" / "word_not.c",
    SRC / "intrinsic" / "op" / "word_neg.c",
    SRC / "intrinsic" / "op" / "field_get.c",
    SRC / "intrinsic" / "op" / "field_set.c",
    SRC / "intrinsic" / "op" / "value_copy.c",
    SRC / "intrinsic" / "compress" / "pack.c",
    SRC / "intrinsic" / "compress" / "unpack.c",
    SRC / "intrinsic" / "compress" / "deflate.c",
    SRC / "intrinsic" / "compress" / "inflate.c",
]

COMPRESS_UNITS = [
    SRC / "intrinsic" / "compress" / "pack.c",
    SRC / "intrinsic" / "compress" / "unpack.c",
    SRC / "intrinsic" / "compress" / "deflate.c",
    SRC / "intrinsic" / "compress" / "inflate.c",
]


def _compress_so(tmp: Path) -> Path:
    """The floor's own compress units as a shared object — the C
    door, never a second implementation (one defining lang)."""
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
            *map(str, COMPRESS_UNITS),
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


def build_and_run(compiler_path: str, flags: list[str]) -> None:
    with tempfile.TemporaryDirectory() as build_dir:
        binary = Path(build_dir) / "reentrant"
        cmd = [
            compiler_path,
            *flags,
            f"-I{ROOT / 'src'}",
            str(HERE / "rxf_c" / "reentrant.c"),
            *map(str, UNITS),
            "-o",
            str(binary),
        ]
        done = subprocess.run(cmd, capture_output=True, text=True, check=False)
        assert done.returncode == 0, f"build failed:\n{done.stderr}"
        run = subprocess.run([str(binary)], capture_output=True, text=True, check=False)
        assert run.returncode == 0, f"the reentrant seat failed:\n{run.stdout}\n{run.stderr}"
        assert "all samples pass" in run.stdout, run.stdout


def test_the_reentrant_c11_seat() -> None:
    """Two lowerings + two deflates in parallel pthreads (C11)."""
    gcc = shutil.which("gcc")
    if gcc is None:
        pytest.skip("gcc is not installed")
    build_and_run(gcc, C11_FLAGS)


def test_the_reentrant_cpp20_seat() -> None:
    """The same proof under C++20."""
    gxx = shutil.which("g++")
    if gxx is None:
        pytest.skip("g++ is not installed")
    build_and_run(gxx, CPP20_FLAGS)


# ---------------------------------------------------------------------------
# the python seat: two compressions in parallel THREADS over ctypes
# (ctypes releases the GIL while the C door runs — the door races
# nothing, so the threads honestly overlap; the C seat above
# proves the same without any interpreter)


class _ParallelDeflate:
    """The deflate door through ctypes, one context per call."""

    def __init__(self, so_path: Path) -> None:
        self._so = ctypes.CDLL(str(so_path))
        self._room_fn = self._so.pymergetic_rxf_intrinsic_compress_deflate_room
        self._room_fn.restype = ctypes.c_size_t
        self._room_fn.argtypes = []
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

    def deflate(self, payload: bytes) -> bytes:
        """One call, one fresh context: the honest per-call room."""
        ctx = ctypes.create_string_buffer(self._room_fn())
        cap = len(payload) + len(payload) // 65535 * 5 + 64
        out = ctypes.create_string_buffer(cap)
        out_len = ctypes.c_size_t(0)
        rc = self._deflate(ctx, payload, len(payload), out, cap, ctypes.byref(out_len))
        if rc != 0:
            raise RuntimeError("compress.deflate refuses the payload")
        return out.raw[: out_len.value]


def test_two_deflates_in_parallel_threads_match_the_serial_answers(tmp_path: Path) -> None:
    """ROUND N1 — two compressions in PARALLEL PYTHON THREADS over
    different texts, each through its own context: byte-identical
    to the serial answers and both open through zlib (the standard
    proof)."""
    door = _ParallelDeflate(_compress_so(tmp_path))
    text_a = b"the band is the law, the band is the answer; " * 128
    text_b = bytes((i % 11) + (i % 3) for i in range(6000))

    want_a = door.deflate(text_a)
    want_b = door.deflate(text_b)

    results: dict[str, bytes] = {}
    errors: dict[str, BaseException] = {}

    def run(key: str, payload: bytes) -> None:
        try:
            results[key] = door.deflate(payload)
        except RuntimeError as exc:  # pragma: no cover - the failure path
            errors[key] = exc

    ta = threading.Thread(target=run, args=("a", text_a))
    tb = threading.Thread(target=run, args=("b", text_b))
    ta.start()
    tb.start()
    ta.join()
    tb.join()

    assert not errors, f"the parallel deflates refused: {errors}"
    assert results["a"] == want_a, "parallel A is byte-identical to serial"
    assert results["b"] == want_b, "parallel B is byte-identical to serial"
    # the standard's other direction: zlib opens both streams
    assert zlib.decompress(results["a"], wbits=-15) == text_a
    assert zlib.decompress(results["b"], wbits=-15) == text_b


def test_many_deflates_in_parallel_threads_stay_honest(tmp_path: Path) -> None:
    """The harder proof: EIGHT threads, each deflating its own
    pattern, racing the same door — every answer byte-identical
    to its serial twin (the static room would have corrupted
    these; the context struct holds)."""
    door = _ParallelDeflate(_compress_so(tmp_path))
    payloads = {
        i: bytes((j % (i + 3)) for j in range(2000 + i * 137)) for i in range(8)
    }
    want = {i: door.deflate(p) for i, p in payloads.items()}

    results: dict[int, bytes] = {}
    lock = threading.Lock()

    def run(key: int, payload: bytes) -> None:
        got = door.deflate(payload)
        with lock:
            results[key] = got

    threads = [
        threading.Thread(target=run, args=(i, payloads[i])) for i in range(8)
    ]
    for t in threads:
        t.start()
    for t in threads:
        t.join()

    for i in range(8):
        assert results[i] == want[i], f"thread {i} is byte-identical to serial"
