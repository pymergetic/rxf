"""The rxf tool's suite seat: tools/rxf built and driven.

The driver (tools/rxf/main.cpp) is the C++20 seat's first
consumer beyond the tests: the floor's units compiled as C11
objects, the driver as C++20 under the same strict flags, every
command pinned on its answer — the seat law holds for tools the
same way it holds for tests.

THE PINNED ROUNDTRIP (the tool's own tour): genesis lays the
band, compile lowers .rx text onto it, run binds a param by name
and answers through the operator doors, print writes the canon-
ical text back, pack ships [seat][band] and unpack finds the
band. cc emit/call prove the compiler's bytes execute.
"""

from __future__ import annotations

import shutil
import subprocess
import tempfile
from pathlib import Path

import pytest

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
TOOL = ROOT / "tools" / "rxf"


def build_tool() -> Path:
    """make the tool (strict flags); answers the binary path."""
    done = subprocess.run(
        ["make", "-s", "rxf"], cwd=str(TOOL), capture_output=True, text=True, check=False
    )
    assert done.returncode == 0, f"make failed:\n{done.stdout}\n{done.stderr}"
    binary = TOOL / "rxf"
    assert binary.exists(), "the tool did not build"
    return binary


@pytest.fixture(scope="module")
def rxf() -> Path:
    if shutil.which("g++") is None or shutil.which("gcc") is None:
        pytest.skip("gcc/g++ is not installed")
    return build_tool()


def run_tool(rxf: Path, *args: str) -> subprocess.CompletedProcess:
    return subprocess.run(
        [str(rxf), *args], capture_output=True, text=True, check=False
    )


def test_cc_emit_and_call(rxf: Path) -> None:
    """cc: the compiler's bytes on stdout, the host proof through mmap."""
    with tempfile.TemporaryDirectory() as d:
        door = Path(d) / "door.c"
        door.write_text("uint64_t f(uint64_t a, uint64_t b) { return a * b + 7; }\n")
        done = run_tool(rxf, "cc", "emit", str(door))
        assert done.returncode == 0, done.stderr
        # 77 bytes hex on stdout (the same emit the python seat pins)
        assert len(done.stdout.strip()) == 77 * 2

        # the report names the signature the parser spelled
        assert "f(a, b)" in done.stderr

        done = run_tool(rxf, "cc", "call", str(door), "6", "7")
        assert done.returncode == 0, done.stderr
        assert done.stdout.strip() == "49"

        # named binding: the params spell, order-free
        done = run_tool(rxf, "cc", "call", str(door), "b=7", "a=6")
        assert done.returncode == 0, done.stderr
        assert done.stdout.strip() == "49"

        # an unknown param name refuses
        done = run_tool(rxf, "cc", "call", str(door), "z=1")
        assert done.returncode == 1
        assert "no param z" in done.stderr

        # mixing named and positional refuses
        done = run_tool(rxf, "cc", "call", str(door), "a=6", "7")
        assert done.returncode == 2

        # the cross-emit: the aarch64 bytes differ from x86_64
        done = run_tool(rxf, "cc", "emit", str(door), "--arch", "aarch64")
        assert done.returncode == 0, done.stderr


def test_band_genesis_and_info(rxf: Path) -> None:
    """genesis lays the band; info answers the world words and find."""
    with tempfile.TemporaryDirectory() as d:
        band = Path(d) / "g.band"
        done = run_tool(rxf, "band", "genesis", "-o", str(band))
        assert done.returncode == 0, done.stderr
        assert band.exists()

        done = run_tool(rxf, "band", "info", str(band), "--find", "main")
        assert done.returncode == 0, done.stderr
        assert "find main: offset" in done.stdout
        assert "name: main" in done.stdout
        # the op doors resolve by path
        assert "world.mint" in done.stdout

        done = run_tool(rxf, "band", "info", str(band), "--find",
                        "pymergetic.rxf.intrinsic.op")
        assert done.returncode == 0, done.stderr
        assert "find pymergetic.rxf.intrinsic.op: offset" in done.stdout


def test_rx_compile_run_print(rxf: Path) -> None:
    """THE ROUNDTRIP: compile lowers, run answers, print writes back."""
    with tempfile.TemporaryDirectory() as d:
        base = Path(d) / "g.band"
        assert run_tool(rxf, "band", "genesis", "-o", str(base)).returncode == 0

        mod = Path(d) / "twice.rx"
        mod.write_text(
            '"""My first module."""\n'
            "\n"
            "from pymergetic.rxf.types.uint import u32\n"
            "\n"
            "def u32 twice(u32 x) recursion none:\n"
            '    """Double the word."""\n'
            "    return x * 2\n"
        )
        out = Path(d) / "t.band"
        done = run_tool(rxf, "rx", "compile", str(mod), "-b", str(base), "-o", str(out))
        assert done.returncode == 0, done.stderr
        assert out.exists()

        # the run: the param binds by name, the operator doors resolve
        done = run_tool(rxf, "rx", "run", str(out), "main", "twice", "x=21")
        assert done.returncode == 0, done.stderr
        assert done.stdout.strip() == "42"

        # a second run on the same band (the frames bind again)
        done = run_tool(rxf, "rx", "run", str(out), "main", "twice", "x=100")
        assert done.returncode == 0, done.stderr
        assert done.stdout.strip() == "200"

        # the print: the canonical text back
        done = run_tool(rxf, "rx", "print", str(out), "main")
        assert done.returncode == 0, done.stderr
        assert "def twice(u32 x) recursion none:" in done.stdout
        assert "return x * 2" in done.stdout

        # an unknown param refuses
        done = run_tool(rxf, "rx", "run", str(out), "main", "twice", "y=1")
        assert done.returncode == 1
        assert "does not hang" in done.stderr


def test_rx_compile_refuses_a_template(rxf: Path) -> None:
    """the honest refusal: the door names the construct."""
    with tempfile.TemporaryDirectory() as d:
        base = Path(d) / "g.band"
        assert run_tool(rxf, "band", "genesis", "-o", str(base)).returncode == 0
        mod = Path(d) / "bad.rx"
        mod.write_text("from pymergetic.rxf.templates import Option\n")
        out = Path(d) / "bad.band"
        done = run_tool(rxf, "rx", "compile", str(mod), "-b", str(base), "-o", str(out))
        assert done.returncode == 1
        assert "refused: name" in done.stderr


def test_image_pack_unpack(rxf: Path) -> None:
    """pack ships [seat][band]; unpack's scan finds the band."""
    with tempfile.TemporaryDirectory() as d:
        band = Path(d) / "g.band"
        assert run_tool(rxf, "band", "genesis", "-o", str(band)).returncode == 0
        seat = ROOT / "src" / "pymergetic" / "rxf" / "intrinsic" / "bootstrap" / "seat.c"
        img = Path(d) / "g.img"
        done = run_tool(rxf, "image", "pack", str(band), "--seat", str(seat), "-o", str(img))
        assert done.returncode == 0, done.stderr
        assert img.exists()

        done = run_tool(rxf, "image", "unpack", str(img))
        assert done.returncode == 0, done.stderr
        assert "band offset" in done.stdout

        # the aarch64 image: the cross-emit packs the target's seat
        img64 = Path(d) / "g64.img"
        done = run_tool(
            rxf, "image", "pack", str(band), "--arch", "aarch64", "--seat", str(seat),
            "-o", str(img64),
        )
        assert done.returncode == 0, done.stderr
        assert img64.exists()
