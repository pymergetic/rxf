"""The door-shape round: the REAL floor units through the compiler.

Round 7 (plan.md — stage 5: the same sources run from the band as
intrinsics): the lexer skips comments and preprocessor lines, the
parser reads the door types (int, size_t, uint8_t — a pointer is
a u64, code.md), the pointer words (&slot, *slot, *slot = e) and
declarations without initialisers.

The proofs:
- parse: the REAL run/release.c unit reads (a door of the floor,
  not a test snippet)
- emit + execute: the door lowers to x86_64 and RUNS — the slot
  call rides the bridge, the out-parameter write lands, the
  answer matches the C original (tests/rxf_c/door_units.c, built
  and run as C11 and C++20)
- the aarch64 seat: the same unit cross-emits and runs under
  qemu — the door's answer stored at the data page comes back
  as the exit code
"""

from __future__ import annotations

import shutil
import subprocess
import tempfile
from collections.abc import Iterator
from pathlib import Path

import pytest

from pymergetic.rxf.intrinsic.compiler import arch_aarch64, arch_x86_64, emit, parse

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
SRC = ROOT / "src" / "pymergetic" / "rxf"
RELEASE_C = SRC / "intrinsic" / "run" / "release.c"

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
    SRC / "intrinsic" / "compiler" / "lex.c",
    SRC / "intrinsic" / "compiler" / "parse.c",
    SRC / "intrinsic" / "compiler" / "emit.c",
    # S6: emit.c's name resolution reads through the core doors
    SRC / "intrinsic" / "core" / "bytes_get.c",
]


def test_the_real_door_unit_parses() -> None:
    """The floor's own release.c — comments, includes, door types,
    the pointer words — reads through the grammar."""
    text = RELEASE_C.read_bytes()
    fn = parse(text)
    assert fn is not None, "the real unit must parse"
    assert fn["name"] == "pymergetic_rxf_intrinsic_run_release"
    assert len(fn["params"]) == 4
    assert len(fn["locals"]) == 1
    assert fn["nstmts"] == 5
    assert len(fn["calls"]) == 1
    assert fn["calls"][0] == "pymergetic_rxf_intrinsic_index_lookup"


def test_the_real_door_unit_emits() -> None:
    """The door lowers: x86_64 bytes, one alias slot."""
    assert parse(RELEASE_C.read_bytes()) is not None
    # the door calls: the bridge (a python callable) resolves the slot
    code = emit(RELEASE_C.read_bytes(), arch_x86_64, lambda *args: 0)
    assert code is not None
    assert len(code) > 0


def test_the_door_types_are_keywords() -> None:
    """int, size_t and the fixed widths name the same slot kind —
    a door that returns int or takes size_t parses."""
    assert parse(b"int f(int a, size_t b) { return a; }") is not None
    assert parse(b"size_t f(uint8_t *p, uint16_t q) { return q; }") is not None


def test_the_pointer_words_parse() -> None:
    """&slot, *slot and the pointer store are the round's grammar."""
    fn = parse(b"int f(uint64_t *out) { uint64_t v = 0; *out = v; return 0; }")
    assert fn is not None
    assert len(fn["locals"]) == 1


def test_the_comments_and_includes_skip() -> None:
    """The unit's furniture — block comment, line comment,
    preprocessor line — never reaches the grammar."""
    text = (
        b"/* the unit law: a door comment */\n"
        b"#include <stddef.h>\n"
        b"// a line comment\n"
        b"int f(int void_x) { return 0; }"
    )
    fn = parse(text)
    assert fn is not None


def test_the_refusals_stay() -> None:
    """What the door shape does not name still refuses."""
    assert parse(b"float f(float a) { return a; }") is None
    assert parse(b"struct s f(int a) { return a; }") is None


@pytest.fixture(scope="module")
def exec_harness() -> Iterator[Path]:
    gcc = shutil.which("gcc")
    assert gcc is not None, "gcc is not installed"
    with tempfile.TemporaryDirectory() as build_dir:
        binary = Path(build_dir) / "door_units"
        cmd = [
            gcc,
            *C11_FLAGS,
            f"-I{ROOT / 'src'}",
            str(HERE / "rxf_c" / "door_units.c"),
            *map(str, UNITS),
            "-o",
            str(binary),
        ]
        done = subprocess.run(cmd, capture_output=True, text=True, check=False)
        assert done.returncode == 0, f"build failed:\n{done.stderr}"
        yield binary


def test_the_door_runs_on_the_x86_seat(exec_harness: Path) -> None:
    """The C seat: parse + emit + execute against the real unit."""
    done = subprocess.run(
        [str(exec_harness), str(RELEASE_C)], capture_output=True, text=True, check=False
    )
    assert done.returncode == 0, f"the door seat failed:\n{done.stdout}\n{done.stderr}"
    assert "all samples pass" in done.stdout


def test_the_door_runs_on_the_cpp20_seat() -> None:
    """The C++ seat: the same proof through the namespaced faces."""
    gxx = shutil.which("g++")
    if gxx is None:
        pytest.skip("g++ is not installed")
    with tempfile.TemporaryDirectory() as build_dir:
        binary = Path(build_dir) / "door_units_cpp"
        cmd = [
            gxx,
            *CPP20_FLAGS,
            f"-I{ROOT / 'src'}",
            str(HERE / "rxf_c" / "door_units.c"),
            *map(str, UNITS),
            "-o",
            str(binary),
        ]
        done = subprocess.run(cmd, capture_output=True, text=True, check=False)
        assert done.returncode == 0, f"build failed:\n{done.stderr}"
        done = subprocess.run(
            [str(binary), str(RELEASE_C)], capture_output=True, text=True, check=False
        )
        assert done.returncode == 0, f"the door seat failed:\n{done.stdout}\n{done.stderr}"
        assert "all samples pass" in done.stdout


@pytest.mark.skipif(shutil.which("qemu-aarch64") is None, reason="qemu is not installed")
def test_the_door_runs_under_qemu() -> None:
    """The aarch64 seat: the same real unit cross-emits and runs —
    the out-parameter write lands on the data page and the exit
    code answers the stored u64 (7000 = 0x1B58 -> 88)."""
    gcc = shutil.which("gcc")
    assert gcc is not None
    with tempfile.TemporaryDirectory() as build_dir:
        d = Path(build_dir)
        driver = d / "aarch64_exec"
        cmd = [
            gcc,
            *C11_FLAGS,
            f"-I{ROOT / 'src'}",
            str(HERE / "rxf_c" / "aarch64_exec.c"),
            *map(str, UNITS),
            "-o",
            str(driver),
        ]
        done = subprocess.run(cmd, capture_output=True, text=True, check=False)
        assert done.returncode == 0, f"build failed:\n{done.stderr}"
        elf = d / "release.elf"
        done = subprocess.run(
            [str(driver), str(RELEASE_C), str(elf), "0", "16", "7", "0x405000", "3"],
            capture_output=True,
            text=True,
            check=False,
        )
        assert done.returncode == 0, done.stderr
        elf.chmod(0o755)
        run = subprocess.run([str(elf)], capture_output=True, check=False)
        got = run.returncode & 0xFF
        assert got == (7000 & 0xFF), f"the door under qemu: got {got}, want {7000 & 0xFF}"


def test_the_aarch64_cross_emit_of_the_door() -> None:
    """The door cross-emits for aarch64 (the same node stream)."""
    code = emit(RELEASE_C.read_bytes(), arch_aarch64, lambda *args: 0)
    assert code is not None
    assert len(code) % 4 == 0, "the aarch64 payload is a word stream"
