"""The C seats of the core doors: tests/rxf_c/core_doors.c built as C11 and as C++20.

The same doc samples the python seat proves (tests/test_rxf_core_doors.py),
here through the C faces — `pymergetic_rxf_intrinsic_core_*` and the C++
namespace `pymergetic::rxf::intrinsic::core` — under the strict flags
(-Wall -Wextra -Werror -Wconversion -Wshadow -Wpedantic).
"""

from __future__ import annotations

import shutil
import subprocess
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
SRC = ROOT / "src" / "pymergetic" / "rxf" / "intrinsic" / "core"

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
    SRC / "measure.c",
    SRC / "word_get.c",
    SRC / "word_set.c",
    SRC / "len_get.c",
    SRC / "bytes_get.c",
    SRC / "bytes_set.c",
]


def compiler(name: str) -> str | None:
    found = shutil.which(name)
    return found


def build_and_run(compiler_path: str, flags: list[str], source: Path) -> None:
    with tempfile.TemporaryDirectory() as build_dir:
        binary = Path(build_dir) / "doors"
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
        assert run.returncode == 0, f"the doors failed:\n{run.stdout}\n{run.stderr}"
        assert "all samples pass" in run.stdout, run.stdout


def test_the_c11_seat() -> None:
    """The C face: pymergetic_rxf_intrinsic_core_*."""
    gcc = compiler("gcc")
    if gcc is None:
        import pytest

        pytest.skip("gcc is not installed")
    build_and_run(gcc, C11_FLAGS, HERE / "rxf_c" / "core_doors.c")


def test_the_cpp20_seat() -> None:
    """The C++ face: pymergetic::rxf::intrinsic::core."""
    gxx = compiler("g++")
    if gxx is None:
        import pytest

        pytest.skip("g++ is not installed")
    build_and_run(gxx, CPP20_FLAGS, HERE / "rxf_c" / "core_doors.cpp")
