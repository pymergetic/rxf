"""The rust seat through the house suite: cargo test as a seat the
suite holds, not a side build.

The rust seat's proof is tests/seat.rs (cargo test): the band
reader laws, the flow tour (lower + print round trip + the
pure-band swap run), and the live bind — the same text, the same
answers the C11/C++20/nanobind/python seats prove. This bridge
runs the whole cargo test suite as a subprocess and asserts it
exits 0 — so `pytest tests` holds the fifth seat like the others.

cargo absent (the honest skip, the brief's law): a machine without
a rust toolchain reports the seat as skipped, never as failed.
"""

from __future__ import annotations

import shutil
import subprocess
from pathlib import Path

import pytest

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent


def test_the_rust_seat_proves_the_tour() -> None:
    """cargo test proves the seat; the suite holds it."""
    cargo = shutil.which("cargo")
    if cargo is None:
        pytest.skip("cargo is not installed")
    done = subprocess.run(
        [cargo, "test"],
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=False,
    )
    assert done.returncode == 0, f"the rust seat failed:\n{done.stdout}\n{done.stderr}"
    # the tour tests ran (the seat's law, not just an empty suite):
    # round H1's nachzug grew the seat 11 -> 21 (the housekeeping
    # families beside the tour), round K1's compress pair grew it
    # to 22, round N1's reentrancy proofs grew it to 24 — the pin
    # says twenty-four now.
    assert "running 24 tests" in done.stdout, "the seat's twenty-four tests must run"


def test_the_rust_seat_lints_clean() -> None:
    """clippy -D warnings and fmt --check hold the seat's style."""
    cargo = shutil.which("cargo")
    if cargo is None:
        pytest.skip("cargo is not installed")
    clippy = subprocess.run(
        [cargo, "clippy", "--all-targets", "--", "-D", "warnings"],
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=False,
    )
    assert clippy.returncode == 0, f"clippy refused:\n{clippy.stdout}\n{clippy.stderr}"
    fmt = subprocess.run(
        [cargo, "fmt", "--check"],
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=False,
    )
    assert fmt.returncode == 0, f"rustfmt refused:\n{fmt.stdout}\n{fmt.stderr}"
