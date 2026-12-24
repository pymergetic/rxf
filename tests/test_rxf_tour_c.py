"""The FULL TOUR on the C seats: tests/rxf_c/lower_tour.c built as
C11 and as C++20 (the seats law — every door proves on every
seat).

The round 16 proofs the C seat runs (the same law
tests/test_rxf_tour.py proves on the python seat): the driver-fed
echo.rx equivalent lowers, the struct lays with its layout words,
checksum's while loop answers the Fletcher-16 style value through
the branch back, flags_of's elif chain answers per branch,
length_of refuses TooLong past the MTU, hop's tail recursion
answers the budget riding the continuation — all pure band — and
the print mirror prints the constructs back with the round trip
holding on the objects.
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

C11_FLAGS = ["-std=c11", "-Wall", "-Wextra", "-Werror", "-Wconversion", "-Wshadow", "-Wpedantic"]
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
    SRC / "intrinsic" / "flow" / "lower.c",
    SRC / "intrinsic" / "flow" / "print.c",
    SRC / "intrinsic" / "flow" / "value.c",
    SRC / "intrinsic" / "flow" / "compose.c",
    SRC / "intrinsic" / "flow" / "step.c",
    SRC / "intrinsic" / "flow" / "run.c",
    SRC / "intrinsic" / "edition" / "make.c",
    SRC / "intrinsic" / "edition" / "move.c",
    SRC / "intrinsic" / "edition" / "release.c",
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
]


def build_and_run(compiler_path: str, flags: list[str]) -> None:
    with tempfile.TemporaryDirectory() as build_dir:
        binary = Path(build_dir) / "lower_tour"
        cmd = [
            compiler_path,
            *flags,
            f"-I{ROOT / 'src'}",
            str(HERE / "rxf_c" / "lower_tour.c"),
            *map(str, UNITS),
            "-o",
            str(binary),
        ]
        done = subprocess.run(cmd, capture_output=True, text=True, check=False)
        assert done.returncode == 0, f"build failed:\n{done.stderr}"
        run = subprocess.run([str(binary)], capture_output=True, text=True, check=False)
        assert run.returncode == 0, f"the lower_tour seat failed:\n{run.stdout}\n{run.stderr}"
        assert "all samples pass" in run.stdout


def test_the_c11_seat() -> None:
    gcc = shutil.which("gcc")
    if gcc is None:
        pytest.skip("gcc is not installed")
    build_and_run(gcc, C11_FLAGS)


def test_the_cpp20_seat() -> None:
    gxx = shutil.which("g++")
    if gxx is None:
        pytest.skip("g++ is not installed")
    build_and_run(gxx, CPP20_FLAGS)
