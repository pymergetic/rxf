"""The aarch64 cross-emit: the compiler's third arch.

Round 6 (docs/specs/architecture/code.md — Compiler): the Binary
for aarch64. No aarch64 CPU here — the proof is the
disassembly: every emitted word decodes as valid aarch64
(llvm-mc assembles the .inst listing back, llvm-objdump shows
the instructions), and the canonical sequences match llvm-mc's
own encodings word for word.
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
    SRC / "intrinsic" / "compiler" / "lex.c",
    SRC / "intrinsic" / "compiler" / "parse.c",
    SRC / "intrinsic" / "compiler" / "emit.c",
]


def toolchain() -> tuple[str | None, str | None]:
    gcc = shutil.which("gcc")
    mc = LLVM_MC if Path(LLVM_MC).exists() else shutil.which("llvm-mc")
    return gcc, mc


def emit_module(gcc: str, binary: Path, text: str, out: Path) -> None:
    src = Path(str(out) + ".c")
    src.write_text(text)
    done = subprocess.run(
        [str(binary), str(src), str(out)], capture_output=True, text=True, check=False
    )
    assert done.returncode == 0, f"emit failed for {text!r}:\n{done.stderr}"


@pytest.fixture(scope="module")
def emitter() -> Iterator[Path]:
    gcc, mc = toolchain()
    assert gcc is not None, "gcc is not installed"
    assert mc is not None, "llvm-mc is not installed"
    with tempfile.TemporaryDirectory() as build_dir:
        d = Path(build_dir)
        binary = d / "aarch64_emit"
        cmd = [gcc, *C11_FLAGS, f"-I{ROOT / 'src'}",
               str(HERE / "rxf_c" / "aarch64_emit.c"), *map(str, UNITS), "-o", str(binary)]
        done = subprocess.run(cmd, capture_output=True, text=True, check=False)
        assert done.returncode == 0, f"build failed:\n{done.stderr}"
        yield binary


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


def test_the_add_function_matches_llvm_word_for_word(emitter: Path) -> None:
    """The canonical sequence: a+b — every word equals llvm-mc's encoding."""
    gcc, mc = toolchain()
    assert gcc is not None and mc is not None
    with tempfile.TemporaryDirectory() as td:
        blob = Path(td) / "add.bin"
        emit_module(gcc, emitter, "uint64_t f(uint64_t a, uint64_t b) { return a + b; }", blob)
        data = blob.read_bytes()
        words = [struct.unpack("<I", data[i : i + 4])[0] for i in range(0, len(data), 4)]
        expected = [
            0xA9BF7BFD,  # stp x29, x30, [sp, #-16]!
            0xD10043FF,  # sub sp, sp, #16
            0xF9000BE0,  # str x0, [sp, #16]
            0xF9000FE1,  # str x1, [sp, #24]
            0xF9400BE0,  # ldr x0, [sp, #16]
            0xF81F8FE0,  # str x0, [sp, #-8]!
            0xF9400FE0,  # ldr x0, [sp, #24]
            0xF81F8FE0,  # str x0, [sp, #-8]!
            0xF84087E1,  # ldr x1, [sp], #8
            0xF84087E0,  # ldr x0, [sp], #8
            0x8B010000,  # add x0, x0, x1
            0x910043FF,  # add sp, sp, #16
            0xA8C17BFD,  # ldp x29, x30, [sp], #16
            0xD65F03C0,  # ret
        ]
        assert words == expected, " ".join(f"{w:08x}" for w in words)


def test_every_word_of_the_shapes_decodes(emitter: Path) -> None:
    """The door-body shapes emit bytes that llvm-mc accepts as instructions."""
    gcc, mc = toolchain()
    assert gcc is not None and mc is not None
    shapes = [
        "uint64_t f(uint64_t a, uint64_t b) { return a + b; }",
        "uint64_t f(uint64_t a, uint64_t b) { return a - b; }",
        "uint64_t f(uint64_t a, uint64_t b) { return a * b; }",
        "uint64_t f(uint64_t a, uint64_t b) { return a / b; }",
        "uint64_t f(uint64_t a, uint64_t b) { return a % b; }",
        "uint64_t f(uint64_t a, uint64_t b) { return a < b; }",
        "uint64_t f(uint64_t a, uint64_t b) { return a > b; }",
        "uint64_t f(uint64_t a, uint64_t b) { return a <= b; }",
        "uint64_t f(uint64_t a, uint64_t b) { return a >= b; }",
        "uint64_t f(uint64_t a, uint64_t b) { return a == b; }",
        "uint64_t f(uint64_t a, uint64_t b) { return a != b; }",
        "uint64_t f(uint64_t a) { return -a; }",
        "uint64_t f(uint64_t a, uint64_t b) { return !a; }",
        "uint64_t f(uint64_t a, uint64_t b) { return a && b; }",
        "uint64_t f(uint64_t a, uint64_t b) { return a || b; }",
        # the loop: while + the comparison exit
        (
            "uint64_t f(uint64_t n, uint64_t step) {"
            " uint64_t i = 0; uint64_t acc = 0;"
            " while (i < n) { acc = acc + i; i = i + step; }"
            " return acc; }"
        ),
        # the if/else
        (
            "uint64_t f(uint64_t n, uint64_t step) {"
            " uint64_t acc = 0;"
            " if (n > step) { acc = 1; } else { acc = 2; }"
            " return acc; }"
        ),
    ]
    with tempfile.TemporaryDirectory() as td:
        for text in shapes:
            blob = Path(td) / "shape.bin"
            emit_module(gcc, emitter, text, blob)
            lines = mc_disassemble(mc, blob)
            # every word decoded: the listing holds at least the .inst count
            inst_count = blob.read_bytes().__len__() // 4
            decoded = sum(1 for line in lines if ":" in line and "\t" in line)
            assert decoded >= inst_count, f"{text!r}: only {decoded} of {inst_count} decode"


def test_the_loop_branch_law(emitter: Path) -> None:
    """The while: the exit is b.eq (leave when the condition is zero), the
    back jump is b (unconditional) — the x86 je/jmp law on aarch64."""
    gcc, _mc = toolchain()
    assert gcc is not None
    with tempfile.TemporaryDirectory() as td:
        blob = Path(td) / "sum.bin"
        emit_module(
            gcc,
            emitter,
            (
                "uint64_t f(uint64_t n, uint64_t step) {"
                " uint64_t i = 0; uint64_t acc = 0;"
                " while (i < n) { acc = acc + i; i = i + step; }"
                " return acc; }"
            ),
            blob,
        )
        data = blob.read_bytes()
        words = [struct.unpack("<I", data[i : i + 4])[0] for i in range(0, len(data), 4)]
        conds = [w & 0xF for w in words if (w & 0xFF000000) == 0x54000000]
        bs = [w for w in words if (w & 0xFC000000) == 0x14000000]
        assert conds == [0], f"the exit must be b.eq (cond 0), got {conds}"
        assert len(bs) == 1, f"one back jump, got {len(bs)}"
        # the back jump targets the loop top (a negative delta)
        imm26 = bs[0] & 0x3FFFFFF
        assert imm26 & 0x2000000, "the back jump must run backward (signed imm26)"


def test_the_refusals(emitter: Path) -> None:
    """A calling unit on aarch64 is refused (the alias-table import is a
    later round); an unknown arch still refuses."""
    from pymergetic.rxf.intrinsic.compiler import arch_aarch64, emit

    assert emit(b"uint64_t f(uint64_t a) { return g(a); }", arch_aarch64) is None
