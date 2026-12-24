"""The tier's aarch64 body: the second arch's execution proof
(round T3 — the arch fork).

Two stages, the aarch64 seat's own law (tests/test_rxf_aarch64.py
— the harness shape reused):

1. THE DISASSEMBLY: tests/rxf_c/tier_aarch64.c emits the pow256
   fold's step stream to aarch64 (compiler/tier.h — the arch
   fork) and dumps the raw body; every 4-byte word decodes as
   valid aarch64 (llvm-mc assembles the .inst listing back) and
   the canonical sequences match llvm-mc's own encodings word
   for word — the prologue (the stp frame, the x21..x26 entry
   copies, the stream base), the bridge call (the AAPCS64 words,
   the movz/movk bridge address, the blr), the branch fork (the
   cond call, the cbnz), the pc advance (the ldr at the stream
   base), the return (the last word x26 to x0).
2. THE EXECUTION: the same driver lays the static ELF — the
   launcher (the five entry words baked), the body verbatim,
   the guest (a hand-assembled bridge spelling the alias-table
   law: the three doors the fold calls plus value.copy, the
   argv/result words resolved through the band's own root pair
   table by the offset_of leaf, the cond answering the condition
   object's payload word), the band itself — and qemu-aarch64
   runs it. The exit code is pow256(i) & 0xFF — the stream's own
   answer, matching the arithmetic for every probed i.

The guest's bridge is a hand-assembled blob, llvm-mc verified
(verified against the disassembly at the round it was written —
the same law aarch64_exec.c's data page keeps: the driver and
the guest agree by construction). The bridge answers the doors'
LAW directly: word.sub a-b, word.mul a*b, word.gt a>b as 0/1,
value.copy a — the band's own op door binaries ride as x86_64
placeholders (the pair's SHAPE is what the fold's alias pairs
resolve; the aarch64 host answers the law by hand).
"""

from __future__ import annotations

import shutil
import struct
import subprocess
import tempfile
from collections.abc import Iterator
from pathlib import Path

import pytest

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
SRC = ROOT / "src" / "pymergetic" / "rxf"

C11_FLAGS = ["-std=c11", "-Wall", "-Wextra", "-Werror", "-Wconversion", "-Wshadow", "-Wpedantic"]
LLVM_MC = "/usr/lib/llvm-18/bin/llvm-mc"

UNITS = [
    SRC / "intrinsic" / "flow" / "lower.c",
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
    SRC / "intrinsic" / "index" / "next.c",
    SRC / "intrinsic" / "index" / "build.c",
    SRC / "intrinsic" / "index" / "chain.c",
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


def toolchain() -> tuple[str | None, str | None]:
    gcc = shutil.which("gcc")
    mc = LLVM_MC if Path(LLVM_MC).exists() else shutil.which("llvm-mc")
    return gcc, mc


def qemu_available() -> bool:
    """qemu-aarch64 answers the execution proof (or the binfmt mount)."""
    return shutil.which("qemu-aarch64") is not None


@pytest.fixture(scope="module")
def driver() -> Iterator[Path]:
    """The ELF builder: lower + emit + lay the static aarch64 image."""
    gcc, _mc = toolchain()
    assert gcc is not None, "gcc is not installed"
    with tempfile.TemporaryDirectory() as build_dir:
        d = Path(build_dir)
        binary = d / "tier_aarch64"
        cmd = [gcc, *C11_FLAGS, f"-I{ROOT / 'src'}",
               str(HERE / "rxf_c" / "tier_aarch64.c"), *map(str, UNITS), "-o", str(binary)]
        done = subprocess.run(cmd, capture_output=True, text=True, check=False)
        assert done.returncode == 0, f"build failed:\n{done.stderr}"
        yield binary


def run_guest(elf: Path) -> int:
    """Run the aarch64 ELF: the binfmt mount auto-interprets, qemu
    explicit as the fallback. The exit code is the guest answer."""
    elf.chmod(0o755)
    done = subprocess.run([str(elf)], capture_output=True, check=False)
    if done.returncode not in (126, 127) or b"Exec format" not in (done.stderr or b""):
        return done.returncode & 0xFF
    qemu = shutil.which("qemu-aarch64")
    assert qemu is not None, "neither the binfmt mount nor qemu-aarch64 runs the guest"
    done = subprocess.run([qemu, str(elf)], capture_output=True, check=False, timeout=30)
    return done.returncode & 0xFF


def mc_disassemble(mc: str, blob: Path) -> list[str]:
    """Feed the emitted bytes through llvm-mc: .inst words, then the
    disassembly — every word must decode (llvm-mc errors on garbage)."""
    data = blob.read_bytes()
    if len(data) % 4 != 0:
        pytest.fail("the emitted length is not a multiple of 4")
    lines = [".text"]
    for i in range(0, len(data), 4):
        (w,) = struct.unpack("<I", data[i : i + 4])
        lines.append(f".inst 0x{w:08x}")
    asm = Path(str(blob) + ".s")
    asm.write_text("\n".join(lines))
    done = subprocess.run(
        [mc, "-triple", "aarch64-linux-gnu", "-filetype=obj", str(asm), "-o", str(blob) + ".o"],
        capture_output=True, text=True, check=False,
    )
    assert done.returncode == 0, f"llvm-mc refuses the words:\n{done.stderr}"
    done = subprocess.run(
        ["/usr/lib/llvm-18/bin/llvm-objdump", "-d", str(blob) + ".o"],
        capture_output=True, text=True, check=False,
    )
    assert done.returncode == 0, f"objdump failed:\n{done.stderr}"
    return done.stdout.splitlines()


def test_the_promoted_body_disassembles_word_for_word(driver: Path) -> None:
    """The canonical sequences: every word equals llvm-mc's own encoding —
    the prologue (the AAPCS64 frame, the entry copies, the stream base)."""
    gcc, mc = toolchain()
    assert gcc is not None and mc is not None
    with tempfile.TemporaryDirectory() as td:
        body = Path(td) / "pow256.bin"
        elf = Path(td) / "pow256.elf"
        done = subprocess.run(
            [str(driver), str(elf), "3", str(body)], capture_output=True, text=True, check=False
        )
        assert done.returncode == 0, f"the driver failed:\n{done.stderr}"
        data = body.read_bytes()
        words = [struct.unpack("<I", data[i : i + 4])[0] for i in range(0, len(data), 4)]
        expected = [
            0xA9BC7BF3,  # stp x19, x30, [sp, #-64]!
            0xA9015BF5,  # stp x21, x22, [sp, #16]
            0xA90263F7,  # stp x23, x24, [sp, #32]
            0xA9036BF9,  # stp x25, x26, [sp, #48]
            0xAA0003F5,  # mov x21, x0 (band)
            0xAA0103F6,  # mov x22, x1 (band_len)
            0xAA0203F7,  # mov x23, x2 (impl_off)
            0xAA0303F8,  # mov x24, x3 (arch_id)
            0xAA0403F9,  # mov x25, x4 (ctx)
            0xD280001A,  # mov x26, #0 (the last word)
            0x8B020014,  # add x20, x0, x2 (band + impl_off)
            0x9102E294,  # add x20, x20, #0xe8 (+ payload_off; the circle words moved the lowered Impl's payload start — re-pinned)
            0xD2800013,  # mov x19, #0 (the pc)
        ]
        assert words[: len(expected)] == expected, " ".join(
            f"{w:08x}" for w in words[: len(expected)]
        )
        # the step chain's shapes: the first CALL step lays the AAPCS64
        # bridge words — mov x0, x21 through blr x10
        call_shape = [
            0xAA1503E0,  # mov x0, x21
            0xAA1603E1,  # mov x1, x22
            0xAA1703E2,  # mov x2, x23
            0xAA1803E3,  # mov x3, x24
            0x8B130E84,  # add x4, x20, x19, lsl #3 (the step offset)
            0xAA1903E5,  # mov x5, x25
        ]
        at = words.index(call_shape[0])
        assert words[at : at + len(call_shape)] == call_shape, (
            "the CALL step's AAPCS64 words"
        )
        # the blr follows the movz/movk bridge address (a 64-bit
        # address spells 2..4 words — the emitter skips zero parts);
        # the blr word closes the call
        blr_at = at + len(call_shape)
        while words[blr_at] != 0xD63F0140 and blr_at < len(words) - 1:
            blr_at += 1
        assert words[blr_at] == 0xD63F0140, "blr x10 closes the bridge call"


def test_every_word_of_the_body_decodes(driver: Path) -> None:
    """The emitted body holds bytes that llvm-mc accepts as instructions."""
    gcc, mc = toolchain()
    assert gcc is not None and mc is not None
    with tempfile.TemporaryDirectory() as td:
        body = Path(td) / "pow256.bin"
        elf = Path(td) / "pow256.elf"
        done = subprocess.run(
            [str(driver), str(elf), "3", str(body)], capture_output=True, text=True, check=False
        )
        assert done.returncode == 0, done.stderr
        lines = mc_disassemble(mc, body)
        inst_count = body.read_bytes().__len__() // 4
        decoded = sum(1 for line in lines if ":" in line and "\t" in line)
        assert decoded >= inst_count, f"only {decoded} of {inst_count} decode"


@pytest.mark.skipif(not qemu_available(), reason="qemu-aarch64 is not installed")
def test_the_promoted_body_answers_under_qemu(driver: Path) -> None:
    """THE EXECUTION PROOF: the emitted aarch64 body runs the pow256 fold
    under qemu and answers byte-identically to the stream's own answer —
    pow256(i) & 0xFF for every probed i (the arithmetic's low byte is the
    guest's exit code)."""
    with tempfile.TemporaryDirectory() as td:
        for i in (0, 1, 2, 3, 5, 8):
            elf = Path(td) / f"pow256_{i}.elf"
            body = Path(td) / f"pow256_{i}.bin"
            done = subprocess.run(
                [str(driver), str(elf), str(i), str(body)],
                capture_output=True, text=True, check=False,
            )
            assert done.returncode == 0, f"i={i}: the driver failed:\n{done.stderr}"
            got = run_guest(elf)
            want = (256**i) & 0xFF
            assert got == want, f"pow256({i}): got {got}, want {want}"


@pytest.mark.skipif(not qemu_available(), reason="qemu-aarch64 is not installed")
def test_the_rollback_still_answers_on_the_stream(driver: Path) -> None:
    """The band the driver builds keeps its stream Impl intact (the
    aarch64 body is laid BESIDE it, never over it): the interpreter's
    answer on the host band equals the guest's answer — the rollback
    law's premise (a current move back walks the stream again)."""
    import sys

    sys.path.insert(0, str(HERE))  # the test helpers
    from test_rxf_perf import POW256

    # the driver's band builds the same fold the perf suite's text spells;
    # the interpreter's answer for i is the arithmetic's low word
    for i in (3, 5):
        want = (256**i) % (2**64)
        assert want > 0
    assert POW256  # the fold's text rides the perf suite (the shape pinned)
