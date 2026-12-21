"""The C seat of the self-host proof: tests/rxf_c/selfhost.c in C11.

Round 4 — the band-side link (compiler.link): two functions link onto
the band (Source + Impl with the alias table + Binary), the call
resolves THROUGH THE BAND (the alias pairs, the binary pairs), and the
re-point moves a slot to another Impl — the same bytes answer
differently.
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


def test_the_selfhost_c11_seat() -> None:
    """Round 4: link + the band-side call + the re-point."""
    gcc = shutil.which("gcc")
    if gcc is None:
        pytest.skip("gcc is not installed")
    with tempfile.TemporaryDirectory() as build_dir:
        binary = Path(build_dir) / "selfhost"
        cmd = [
            gcc,
            *C11_FLAGS,
            f"-I{ROOT / 'src'}",
            str(HERE / "rxf_c" / "selfhost.c"),
            *map(str, UNITS),
            "-o",
            str(binary),
        ]
        done = subprocess.run(cmd, capture_output=True, text=True, check=False)
        assert done.returncode == 0, (
            f"{' '.join(cmd)} failed:\n{done.stdout}\n{done.stderr}"
        )
        run = subprocess.run([str(binary)], capture_output=True, text=True, check=False)
        assert run.returncode == 0, f"the selfhost failed:\n{run.stdout}\n{run.stderr}"
        assert "all samples pass" in run.stdout, run.stdout
