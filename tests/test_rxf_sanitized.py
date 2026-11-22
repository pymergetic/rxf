"""The core on bytes nobody chose, under the address and undefined-behaviour sanitizers.

tests/rxf_c/rxf_fuzz.c feeds the core random bytes, random forms, random arenas
(with makes, releases, moves and finds) and arenas with damaged objects, in
buffers of exactly the size the core may look at. It is built with every C
compiler of the machine, together with the C file of the arena, and run: a read
or write outside a buffer, a shift or a conversion that is undefined, or a law
that does not hold ends it with an error.

Every section and every seed is a test of its own, so that a machine with many
cores runs them side by side.
"""

from __future__ import annotations

import os
import shutil
import subprocess
from pathlib import Path

import pytest

HERE = Path(__file__).resolve().parent
SRC = HERE.parent / "src"

COMPILERS = [name for name in ("gcc", "clang") if shutil.which(name)]
OPTIMISATIONS = ["-O1", "-O2"]
SECTIONS = ["layout", "forms", "arena", "damage", "sections"]
# a night run asks for more: RXF_FUZZ_SEEDS=500 pytest tests/test_rxf_sanitized.py -n 88
SEEDS = range(int(os.environ.get("RXF_FUZZ_SEEDS", "6")))

pytestmark = pytest.mark.skipif(not COMPILERS, reason="no C compiler")


@pytest.fixture(
    scope="module",
    params=[(c, o) for c in COMPILERS for o in OPTIMISATIONS],
    ids=[f"{c}{o}" for c in COMPILERS for o in OPTIMISATIONS],
)
def fuzzer(
    request: pytest.FixtureRequest, tmp_path_factory: pytest.TempPathFactory
) -> Path:
    compiler, optimisation = request.param
    exe = tmp_path_factory.mktemp("fuzz") / "rxf_fuzz"
    build = subprocess.run(
        [
            compiler, "-std=c11", optimisation, "-g", "-fsanitize=address,undefined",
            "-fno-sanitize-recover=all", "-Wall", "-Wextra", "-Werror", "-Wconversion",
            "-Wshadow", f"-I{SRC}", str(HERE / "rxf_c" / "rxf_fuzz.c"),
            str(SRC / "pymergetic" / "rxf" / "arena" / "__impl__.c"), "-o", str(exe),
        ],
        capture_output=True, text=True, check=False,
    )  # fmt: skip
    assert build.returncode == 0, build.stderr
    return exe


@pytest.mark.parametrize("seed", SEEDS)
@pytest.mark.parametrize("section", SECTIONS)
def test_the_core_is_clean_on_bytes_nobody_chose(
    fuzzer: Path, section: str, seed: int
) -> None:
    run = subprocess.run(
        [str(fuzzer), section, str(seed)],
        capture_output=True,
        text=True,
        check=False,
        timeout=600,
    )
    assert run.returncode == 0, run.stdout + run.stderr
    assert run.stdout.strip() == "ok"
