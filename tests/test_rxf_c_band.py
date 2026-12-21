"""The C seats of the band reader: tests/rxf_c/band_reader.{c,cpp} built as C11 and as C++20.

The same doc samples the python seat proves
(tests/test_rxf_band_reader.py), here through the C faces —
`pymergetic_rxf_intrinsic_{band,core}_*` and the C++ namespaces
`pymergetic::rxf::intrinsic::{band,core}` — under the strict flags.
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
    SRC / "intrinsic" / "core" / "measure.c",
    SRC / "intrinsic" / "core" / "word_get.c",
    SRC / "intrinsic" / "core" / "word_set.c",
    SRC / "intrinsic" / "core" / "len_get.c",
    SRC / "intrinsic" / "core" / "bytes_get.c",
    SRC / "intrinsic" / "core" / "bytes_set.c",
    SRC / "intrinsic" / "core" / "find.c",
    SRC / "intrinsic" / "band" / "open.c",
    SRC / "intrinsic" / "band" / "walk.c",
]


def build_and_run(compiler_path: str, flags: list[str], source: Path) -> None:
    with tempfile.TemporaryDirectory() as build_dir:
        binary = Path(build_dir) / "band_reader"
        cmd = [
            compiler_path,
            *flags,
            f"-I{ROOT / 'src'}",
            str(source),
            *map(str, UNITS),
            "-o",
            str(binary),
        ]
        done = subprocess.run(cmd, capture_output=True, text=True, check=False)
        assert done.returncode == 0, (
            f"{' '.join(cmd)} failed:\n{done.stdout}\n{done.stderr}"
        )
        run = subprocess.run([str(binary)], capture_output=True, text=True, check=False)
        assert run.returncode == 0, f"the reader failed:\n{run.stdout}\n{run.stderr}"
        assert "all samples pass" in run.stdout, run.stdout


def test_the_c11_seat() -> None:
    """The C face: pymergetic_rxf_intrinsic_band_*."""
    gcc = shutil.which("gcc")
    if gcc is None:
        pytest.skip("gcc is not installed")
    build_and_run(gcc, C11_FLAGS, HERE / "rxf_c" / "band_reader.c")


def test_the_cpp20_seat() -> None:
    """The C++ face: pymergetic::rxf::intrinsic::band."""
    gxx = shutil.which("g++")
    if gxx is None:
        pytest.skip("g++ is not installed")
    build_and_run(gxx, CPP20_FLAGS, HERE / "rxf_c" / "band_reader.cpp")
