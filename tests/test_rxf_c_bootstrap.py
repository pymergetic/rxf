"""The C seats of the bootstrap: tests/rxf_c/bootstrap.{c,cpp} built as C11 and as C++20.

The same chain the python seat proves (tests/test_rxf_bootstrap.py):
loader bytes → unpack → setup → init — under the strict flags.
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
    SRC / "intrinsic" / "core" / "make.c",
    SRC / "intrinsic" / "core" / "call.c",
    SRC / "intrinsic" / "core" / "init.c",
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
]


def build_and_run(compiler_path: str, flags: list[str], source: Path) -> None:
    with tempfile.TemporaryDirectory() as build_dir:
        binary = Path(build_dir) / "bootstrap"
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
        # the C seat proof reads the seat's own source (round 9: the caller
        # feeds pack_seated the bytes a source object would carry) — run from
        # the package root so the relative path holds
        run = subprocess.run(
            [str(binary)], capture_output=True, text=True, check=False, cwd=str(ROOT)
        )
        assert run.returncode == 0, f"the bootstrap failed:\n{run.stdout}\n{run.stderr}"
        assert "all samples pass" in run.stdout, run.stdout


def test_the_c11_seat() -> None:
    """The C face: the whole chain."""
    gcc = shutil.which("gcc")
    if gcc is None:
        pytest.skip("gcc is not installed")
    build_and_run(gcc, C11_FLAGS, HERE / "rxf_c" / "bootstrap.c")


def test_the_cpp20_seat() -> None:
    """The C++ face: the same chain through the namespaces."""
    gxx = shutil.which("g++")
    if gxx is None:
        pytest.skip("g++ is not installed")
    build_and_run(gxx, CPP20_FLAGS, HERE / "rxf_c" / "bootstrap.cpp")
