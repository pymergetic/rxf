"""The caps bytes of an object, one mini struct per byte.

C leaves the order of bit-fields to the compiler, so each program below is
built with every C compiler of the machine and run:

- caps_bits.c sets each field of each caps byte alone and reads the byte back
- lock_race.c: eight threads take, use and give back the lock of a gate, 4000 rounds each (built plain, and under the
  thread sanitizer, which is run without address space randomisation, `setarch -R`)
- caps_access.c puts caps bytes into an object with the setters, for every
  combination of the bytes 1 to 5, takes and gives back the lock, builds chains of extension bytes, and reads
  them back with the getters
"""

from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

HERE = Path(__file__).resolve().parent
SRC = HERE.parent / "src"

COMPILERS = [name for name in ("gcc", "clang") if shutil.which(name)]
PROGRAMS = ["caps_bits.c", "caps_access.c"]


@pytest.mark.skipif(not COMPILERS, reason="no C compiler")
@pytest.mark.parametrize("program", PROGRAMS)
@pytest.mark.parametrize("compiler", COMPILERS)
def test_the_caps_bytes_hold(compiler: str, program: str, tmp_path: Path) -> None:
    exe = tmp_path / program.removesuffix(".c")
    build = subprocess.run(
        [
            compiler,
            "-std=c11",
            "-Wall",
            "-Wextra",
            "-Werror",
            f"-I{SRC}",
            str(HERE / "rxf_c" / program),
            "-o",
            str(exe),
        ],
        capture_output=True,
        text=True,
        check=False,
    )
    assert build.returncode == 0, build.stderr
    run = subprocess.run([str(exe)], capture_output=True, text=True, check=False)
    assert run.returncode == 0 and run.stdout.strip() == "ok", run.stdout + run.stderr


@pytest.mark.skipif(shutil.which("g++") is None, reason="no C++ compiler")
def test_the_cpp_views_compile() -> None:
    header = SRC / "pymergetic" / "rxf" / "object" / "__init__.hpp"
    build = subprocess.run(
        [
            "g++",
            "-std=c++20",
            "-Wall",
            "-Wextra",
            "-Werror",
            f"-I{SRC}",
            "-fsyntax-only",
            "-x",
            "c++",
            str(header),
        ],
        capture_output=True,
        text=True,
        check=False,
    )
    assert build.returncode == 0, build.stderr


@pytest.mark.skipif(not COMPILERS, reason="no C compiler")
@pytest.mark.parametrize("sanitize", [False, True], ids=["plain", "thread-sanitizer"])
@pytest.mark.parametrize("compiler", COMPILERS)
def test_the_lock_of_the_gate_is_mutual_exclusion(
    compiler: str, sanitize: bool, tmp_path: Path
) -> None:
    exe = tmp_path / "lock_race"
    flags = ["-O1", "-g", "-fsanitize=thread"] if sanitize else ["-O2"]
    build = subprocess.run(
        [compiler, "-std=c11", "-pthread", *flags, "-Wall", "-Wextra", "-Werror", f"-I{SRC}",
         str(HERE / "rxf_c" / "lock_race.c"), "-o", str(exe)],
        capture_output=True, text=True, check=False,
    )  # fmt: skip
    assert build.returncode == 0, build.stderr
    command = [str(exe)]
    if sanitize:
        # The thread sanitizer maps its shadow memory at fixed addresses, and a kernel with a wide address space
        # randomisation (`vm.mmap_rnd_bits` 32) puts other mappings there in most runs ("unexpected memory mapping",
        # or a plain SIGSEGV). It is no load problem: it is the randomisation, so the run is made without it.
        if shutil.which("setarch") is None:
            pytest.skip(
                "the thread sanitizer needs `setarch -R` (no address space randomisation)"
            )
        command = ["setarch", "-R", *command]
    run = subprocess.run(command, capture_output=True, text=True, check=False)
    assert run.returncode == 0 and run.stdout.startswith("ok"), run.stdout + run.stderr
