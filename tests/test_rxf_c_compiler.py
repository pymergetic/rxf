"""The C seats of the compiler: tests/rxf_c/compiler.{c,cpp} built and run.

The same stages and machine proof the python seat proves
(tests/test_rxf_compiler.py), here through the C faces under the
strict flags. The C++ seat compiles the floor units with gcc as C
(they are C units — the header faces carry both languages) and
links them to the C++ test.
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

UNIT_DIRS = [
    "intrinsic/core",
    "intrinsic/band",
    "intrinsic/index",
    "intrinsic/bootstrap",
    "intrinsic/compiler",
]
UNITS = sorted(p for d in UNIT_DIRS for p in (SRC / d).glob("*.c"))


def build_and_run(compiler_path: str, flags: list[str], source: Path) -> None:
    with tempfile.TemporaryDirectory() as build_dir:
        binary = Path(build_dir) / "compiler"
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
        assert run.returncode == 0, f"the compiler failed:\n{run.stdout}\n{run.stderr}"
        assert "all samples pass" in run.stdout, run.stdout


def test_the_c11_seat() -> None:
    """The C face: the stages and the machine proof."""
    gcc = shutil.which("gcc")
    if gcc is None:
        pytest.skip("gcc is not installed")
    build_and_run(gcc, C11_FLAGS, HERE / "rxf_c" / "compiler.c")


def test_the_round2_c11_seat() -> None:
    """Round 2: the subset a real door body needs — loops, locals,
    comparisons, byte loads/stores — compiled and executed."""
    gcc = shutil.which("gcc")
    if gcc is None:
        pytest.skip("gcc is not installed")
    build_and_run(gcc, C11_FLAGS, HERE / "rxf_c" / "compiler_round2.c")


def test_the_round3_c11_seat() -> None:
    """Round 3: the call through the alias table (the re-point proof),
    the logic words, div/mod, neg — compiled and executed."""
    gcc = shutil.which("gcc")
    if gcc is None:
        pytest.skip("gcc is not installed")
    build_and_run(gcc, C11_FLAGS, HERE / "rxf_c" / "compiler_round3.c")


def test_the_cpp20_seat() -> None:
    """The C++ face: the namespace faces over C-compiled units."""
    gxx = shutil.which("g++")
    gcc = shutil.which("gcc")
    if gxx is None or gcc is None:
        pytest.skip("g++ is not installed")
    with tempfile.TemporaryDirectory() as build_dir:
        # the floor units compile as C11 objects (they are C units)
        objs = []
        for unit in UNITS:
            obj = Path(build_dir) / (unit.stem + ".o")
            done = subprocess.run(
                [gcc, "-std=c11", f"-I{ROOT / 'src'}", "-c", str(unit), "-o", str(obj)],
                capture_output=True,
                text=True,
                check=False,
            )
            assert done.returncode == 0, f"{unit} failed:\n{done.stderr}"
            objs.append(str(obj))
        # the test compiles as C++20 and links the objects
        binary = Path(build_dir) / "compiler_cpp"
        cmd = [
            gxx,
            *CPP20_FLAGS,
            f"-I{ROOT / 'src'}",
            str(HERE / "rxf_c" / "compiler.cpp"),
            *objs,
            "-o",
            str(binary),
        ]
        done = subprocess.run(cmd, capture_output=True, text=True, check=False)
        assert done.returncode == 0, (
            f"{' '.join(cmd)} failed:\n{done.stdout}\n{done.stderr}"
        )
        run = subprocess.run([str(binary)], capture_output=True, text=True, check=False)
        assert run.returncode == 0, f"the compiler failed:\n{run.stdout}\n{run.stderr}"
        assert "all samples pass" in run.stdout, run.stdout
