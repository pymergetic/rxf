"""The C seat of Stage 6: tests/rxf_c/living_band.c built and run in C11.

The living band against the docs (tests/rxf_c/living_band.c): the edition
ring (make/move/release), the run law (make/park/resume/grow), the
allocation (the hole search, compact, the weight arithmetic), the LZ4
round trip — under the strict flags.

Round S1 adds the payload seal (tests/rxf_c/seal.c): the 16-byte
header (magic RXFLZ4__ + original_len u64 LE) in front of the LZ4
block stream, the plain-payload law, the refuse laws.
"""

from __future__ import annotations

import shutil
import subprocess
import tempfile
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

UNIT_DIRS = [
    "intrinsic/core",
    "intrinsic/band",
    "intrinsic/index",
    "intrinsic/bootstrap",
    "intrinsic/compiler",
    "intrinsic/edition",
    "intrinsic/alloc",
    "intrinsic/run",
    "intrinsic/compress",
]
UNITS = sorted(p for d in UNIT_DIRS for p in (SRC / d).glob("*.c"))


def test_the_living_band_c11_seat() -> None:
    """Stage 6: the edition ring, the run law, the allocation, LZ4."""
    gcc = shutil.which("gcc")
    if gcc is None:
        pytest.skip("gcc is not installed")
    with tempfile.TemporaryDirectory() as build_dir:
        binary = Path(build_dir) / "living_band"
        cmd = [
            gcc,
            *C11_FLAGS,
            f"-I{ROOT / 'src'}",
            str(HERE / "rxf_c" / "living_band.c"),
            *map(str, UNITS),
            "-o",
            str(binary),
        ]
        done = subprocess.run(cmd, capture_output=True, text=True, check=False)
        assert done.returncode == 0, (
            f"{' '.join(cmd)} failed:\n{done.stdout}\n{done.stderr}"
        )
        run = subprocess.run([str(binary)], capture_output=True, text=True, check=False)
        assert run.returncode == 0, (
            f"the living band failed:\n{run.stdout}\n{run.stderr}"
        )
        assert "all samples pass" in run.stdout, run.stdout


def test_the_payload_seal_c11_seat() -> None:
    """Round S1 (intrinsics.md — Compression): the seal's byte layout —
    magic 'RXFLZ4__' (8 bytes) + original_len (u64 LE) + the LZ4 block
    stream — round-trips byte-identical; a non-magic payload is plain
    (the seal is opt-in); a lying header is refused."""
    gcc = shutil.which("gcc")
    if gcc is None:
        pytest.skip("gcc is not installed")
    with tempfile.TemporaryDirectory() as build_dir:
        binary = Path(build_dir) / "seal"
        cmd = [
            gcc,
            *C11_FLAGS,
            f"-I{ROOT / 'src'}",
            str(HERE / "rxf_c" / "seal.c"),
            *map(str, UNITS),
            "-o",
            str(binary),
        ]
        done = subprocess.run(cmd, capture_output=True, text=True, check=False)
        assert done.returncode == 0, (
            f"{' '.join(cmd)} failed:\n{done.stdout}\n{done.stderr}"
        )
        run = subprocess.run([str(binary)], capture_output=True, text=True, check=False)
        assert run.returncode == 0, (
            f"the seal sample failed:\n{run.stdout}\n{run.stderr}"
        )
        assert "all samples pass" in run.stdout, run.stdout
