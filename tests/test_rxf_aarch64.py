"""The aarch64 cross-emit: the compiler's third arch.

Round 6 (docs/specs/architecture/code.md — Compiler): the Binary
for aarch64. The proof runs in two stages:

1. the disassembly: every emitted word decodes as valid aarch64
   (llvm-mc assembles the .inst listing back, llvm-objdump shows
   the instructions), and the canonical sequences match llvm-mc's
   own encodings word for word.
2. the execution: the driver builds a static ELF whose .text holds
   the emitted bytes verbatim; qemu-aarch64 (the binfmt mount)
   runs it — the exit code is the semantic proof. The slot calls
   ride a bridge the test repoints between two laws on the SAME
   bytes: the alias-table law (code.md — the binary holds only the
   slot number).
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
    # S6: emit.c's name resolution reads through the core doors
    SRC / "intrinsic" / "core" / "bytes_get.c",
]


def toolchain() -> tuple[str | None, str | None]:
    gcc = shutil.which("gcc")
    mc = LLVM_MC if Path(LLVM_MC).exists() else shutil.which("llvm-mc")
    return gcc, mc


def qemu_available() -> bool:
    """qemu-aarch64 answers the execution proof (or the binfmt mount)."""
    return shutil.which("qemu-aarch64") is not None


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


@pytest.fixture(scope="module")
def exec_driver() -> Iterator[Path]:
    """The ELF builder: parse + emit + lay the static aarch64 image."""
    gcc, _mc = toolchain()
    assert gcc is not None
    with tempfile.TemporaryDirectory() as build_dir:
        d = Path(build_dir)
        binary = d / "aarch64_exec"
        cmd = [gcc, *C11_FLAGS, f"-I{ROOT / 'src'}",
               str(HERE / "rxf_c" / "aarch64_exec.c"), *map(str, UNITS), "-o", str(binary)]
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
    done = subprocess.run([qemu, str(elf)], capture_output=True, check=False)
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
            0xA9827BFD,  # stp x29, x30, [sp, #-32]!
            0x910003FD,  # mov x29, sp
            0xF9000BA0,  # str x0, [x29, #16]
            0xF9000FA1,  # str x1, [x29, #24]
            0xF9400BA0,  # ldr x0, [x29, #16]
            0xF81F8FE0,  # str x0, [sp, #-8]!
            0xF9400FA0,  # ldr x0, [x29, #24]
            0xF81F8FE0,  # str x0, [sp, #-8]!
            0xF84087E1,  # ldr x1, [sp], #8
            0xF84087E0,  # ldr x0, [sp], #8
            0x8B010000,  # add x0, x0, x1
            0xA8C17BFD,  # ldp x29, x30, [sp], #16 (the inline return)
            0xD65F03C0,  # ret
            0xA8C17BFD,  # the fall-through gate (the entry's tail)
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


# ---- the execution proofs (qemu) ----

EXEC_CASES = [
    ("uint64_t f(uint64_t a, uint64_t b) { return a + b; }", 3, 4, 7),
    ("uint64_t f(uint64_t a, uint64_t b) { return a - b; }", 10, 3, 7),
    ("uint64_t f(uint64_t a, uint64_t b) { return a * b; }", 6, 7, 42),
    ("uint64_t f(uint64_t a, uint64_t b) { return a / b; }", 42, 7, 6),
    ("uint64_t f(uint64_t a, uint64_t b) { return a % b; }", 47, 5, 2),
    (
        "uint64_t f(uint64_t n, uint64_t step) { uint64_t i = 0; uint64_t acc = 0;"
        + " while (i < n) { acc = acc + i; i = i + step; } return acc; }",
        10,
        1,
        45,
    ),
    ("uint64_t f(uint64_t a, uint64_t b) { return a + b * 2; }", 10, 3, 16),
    ("uint64_t f(uint64_t a, uint64_t b) { return (a + b) * 2; }", 3, 4, 14),
    ("uint64_t f(uint64_t a, uint64_t b) { if (a > b) { return 100; } else { return 200; } }", 9, 3, 100),
    ("uint64_t f(uint64_t a, uint64_t b) { if (a > b) { return 100; } else { return 200; } }", 3, 9, 200),
    ("uint64_t f(uint64_t a, uint64_t b) { return a < b; }", 3, 9, 1),
    ("uint64_t f(uint64_t a, uint64_t b) { return a < b; }", 9, 3, 0),
    ("uint64_t f(uint64_t a) { return -a; }", 5, 0, (2**64 - 5) & 0xFF),
    ("uint64_t f(uint64_t a) { return !a; }", 0, 0, 1),
    ("uint64_t f(uint64_t a, uint64_t b) { return a && b; }", 1, 1, 1),
    ("uint64_t f(uint64_t a, uint64_t b) { return a || b; }", 0, 1, 1),
]


@pytest.mark.skipif(not qemu_available(), reason="qemu-aarch64 is not installed")
def test_the_byte_loads_and_stores_run_under_qemu(exec_driver: Path) -> None:
    """The byte loads (ldrb) and stores (strb): the data page holds the
    pattern byte i = (i*7 + 3) & 0xFF; arg0 is its address."""
    pat = [(i * 7 + 3) & 0xFF for i in range(16)]
    cases = [
        # the loads: p[k] answers the pattern byte
        ("uint64_t f(uint64_t p, uint64_t n) { return p[5]; }", 0, pat[5]),
        ("uint64_t f(uint64_t p, uint64_t n) { return p[10]; }", 0, pat[10]),
        # the stores: p[k] = v; the load-back answers v
        ("uint64_t f(uint64_t p, uint64_t n) { p[5] = 200; return p[5]; }", 0, 200),
        ("uint64_t f(uint64_t p, uint64_t n) { p[5] = 200; return p[6]; }", 0, pat[6]),
        # a store through a LOCAL base
        (
            "uint64_t f(uint64_t p, uint64_t n) { uint64_t q = p; q[3] = 150; return q[3]; }",
            0,
            150,
        ),
        # the byte loop: sum p[0..9] — arg1 bounds it
        (
            "uint64_t f(uint64_t p, uint64_t n) { uint64_t i = 0; uint64_t acc = 0;"
            + " while (i < n) { acc = acc + p[i]; i = i + 1; } return acc; }",
            10,
            sum(pat[:10]) & 0xFF,
        ),
    ]
    data_addr = 0x405000  # the driver's data page (the R+W segment — aarch64_exec.c DATA_ADDR)
    with tempfile.TemporaryDirectory() as td:
        for text, arg1, want in cases:
            src = Path(td) / "byte.c"
            src.write_text(text)
            elf = Path(td) / "byte.elf"
            done = subprocess.run(
                [str(exec_driver), str(src), str(elf), str(data_addr), str(arg1)],
                capture_output=True, text=True, check=False,
            )
            assert done.returncode == 0, f"the driver failed on {text!r}:\n{done.stderr}"
            got = run_guest(elf)
            assert got == (want & 0xFF), f"{text!r}: got {got}, want {want & 0xFF}"


@pytest.mark.skipif(not qemu_available(), reason="qemu-aarch64 is not installed")
def test_the_shapes_run_under_qemu(exec_driver: Path) -> None:
    """The emitted bytes execute: the exit code is the answer."""
    with tempfile.TemporaryDirectory() as td:
        for text, a, b, want in EXEC_CASES:
            src = Path(td) / "case.c"
            src.write_text(text)
            elf = Path(td) / "case.elf"
            done = subprocess.run(
                [str(exec_driver), str(src), str(elf), str(a), str(b)],
                capture_output=True, text=True, check=False,
            )
            assert done.returncode == 0, f"the driver failed on {text!r}:\n{done.stderr}"
            got = run_guest(elf)
            assert got == (want & 0xFF), (
                f"{text!r}: got {got}, want {want & 0xFF}"
            )


@pytest.mark.skipif(not qemu_available(), reason="qemu-aarch64 is not installed")
def test_the_slot_call_and_the_alias_repointing(exec_driver: Path) -> None:
    """The slot call rides the bridge (the binary holds only the slot
    number); repointing the bridge's law changes the answer on the
    SAME function bytes — the alias-table law."""
    text = "uint64_t f(uint64_t a, uint64_t b) { return g(a) + g(b); }"
    with tempfile.TemporaryDirectory() as td:
        src = Path(td) / "call.c"
        src.write_text(text)
        # variant 0: the bridge answers slot*10 + a1 — g(3)=3, g(4)=4 -> 7
        elf0 = Path(td) / "call0.elf"
        done = subprocess.run(
            [str(exec_driver), str(src), str(elf0), "3", "4", "0", "0", "0"],
            capture_output=True, text=True, check=False,
        )
        assert done.returncode == 0, done.stderr
        assert run_guest(elf0) == 7, "the identity bridge answers 3+4"
        # variant 1: the bridge answers slot*10 + a1 + 100 — 103+104=207
        elf1 = Path(td) / "call1.elf"
        done = subprocess.run(
            [str(exec_driver), str(src), str(elf1), "3", "4", "0", "0", "1"],
            capture_output=True, text=True, check=False,
        )
        assert done.returncode == 0, done.stderr
        assert run_guest(elf1) == 207, "the repointed bridge answers 103+104"
        # the function bytes are IDENTICAL between the two ELFs
        fn0 = elf0.read_bytes()[0x1020:0x2000]
        fn1 = elf1.read_bytes()[0x1020:0x2000]
        assert fn0 == fn1, "the function bytes must not change across bridges"


def test_the_refusals(emitter: Path) -> None:
    """A call without a bridge is refused; an unknown arch refuses."""
    from pymergetic.rxf.intrinsic.compiler import arch_aarch64, arch_x86_64, emit

    assert emit(b"uint64_t f(uint64_t a) { return 42; }", arch_aarch64) is not None
    assert emit(b"uint64_t f(uint64_t a) { return 42; }", arch_x86_64) is not None
    assert emit(b"uint64_t f(uint64_t a) { return g(a); }", arch_aarch64) is None


# ---- the operator doors (round H1): the op cluster's 16 bodies  ----
# through the aarch64 cross-emit — the same texts the C seat's
# op_doors.c DOORS table holds (the door law: the unit text IS
# the door's body), emitted for arch 41 and executed under qemu.

OP_DOOR_CASES = [
    # the word doors: real operand values (door name, text, a, b, want)
    ("word_add", "uint64_t f(uint64_t a, uint64_t b) { return a + b; }", 21, 34, 55),
    ("word_sub", "uint64_t f(uint64_t a, uint64_t b) { return a - b; }", 100, 37, 63),
    ("word_mul", "uint64_t f(uint64_t a, uint64_t b) { return a * b; }", 6, 7, 42),
    ("word_div", "uint64_t f(uint64_t a, uint64_t b) { return a / b; }", 200, 25, 8),
    ("word_mod", "uint64_t f(uint64_t a, uint64_t b) { return a % b; }", 47, 5, 2),
    ("word_lt", "uint64_t f(uint64_t a, uint64_t b) { return a < b; }", 3, 9, 1),
    ("word_gt", "uint64_t f(uint64_t a, uint64_t b) { return a > b; }", 3, 9, 0),
    ("word_le", "uint64_t f(uint64_t a, uint64_t b) { return a <= b; }", 8, 8, 1),
    ("word_ge", "uint64_t f(uint64_t a, uint64_t b) { return a >= b; }", 7, 8, 0),
    ("word_eq", "uint64_t f(uint64_t a, uint64_t b) { return a == b; }", 4, 4, 1),
    ("word_ne", "uint64_t f(uint64_t a, uint64_t b) { return a != b; }", 4, 5, 1),
    ("word_not", "uint64_t f(uint64_t a) { return !a; }", 0, 0, 1),
    ("word_neg", "uint64_t f(uint64_t a) { return 0 - a; }", 5, 0, (2**64 - 5) & 0xFF),
    # the field doors: the pointer rides arg0 (the exec driver's data page),
    # the width arg1; the body's at[i] byte loads/stores are the compiler's
    # INDEX law — the SAME door bodies the C seat proves (field_get reads
    # the pattern's first width bytes little-endian, field_set writes them)
    (
        "field_get",
        (
            "uint64_t f(uint64_t at, uint64_t width) { uint64_t v = 0; uint64_t i = width;"
            " while (i > 0) { i = i - 1; v = v * 256 + at[i]; } return v; }"
        ),
        4,
        0,
        0,  # the answer: the pattern bytes 0..3 little-endian (patched below)
    ),
    (
        "field_set",
        (
            "uint64_t f(uint64_t at, uint64_t width, uint64_t v) { uint64_t i = 0;"
            " while (i < width) { at[i] = v % 256; v = v / 256; i = i + 1; } return v; }"
        ),
        4,
        0,
        0,  # the answer: v divided down by width bytes (0x332211 -> 0)
    ),
    ("value_copy", "uint64_t f(uint64_t v) { return v; }", 42, 0, 42),
]


def op_case_answer(name: str, a: int, b: int) -> int:
    """The semantic answer of an op door case, computed the way the
    door's own C law spells it (the python seat's own arithmetic —
    the same answers the runner's binary must produce)."""
    if name == "word_add":
        return (a + b) & 0xFF
    if name == "word_sub":
        return (a - b) & 0xFF
    if name == "word_mul":
        return (a * b) & 0xFF
    if name == "word_div":
        return (a // b) & 0xFF
    if name == "word_mod":
        return (a % b) & 0xFF
    if name == "word_lt":
        return int(a < b)
    if name == "word_gt":
        return int(a > b)
    if name == "word_le":
        return int(a <= b)
    if name == "word_ge":
        return int(a >= b)
    if name == "word_eq":
        return int(a == b)
    if name == "word_ne":
        return int(a != b)
    if name == "word_not":
        return int(a == 0)
    if name == "word_neg":
        return (2**64 - a) & 0xFF
    if name == "value_copy":
        return a & 0xFF
    if name == "field_get":
        # the data page pattern: byte i = (i*7 + 3) & 0xFF — the
        # width a bytes little-endian (a 4 here)
        v = 0
        for i in reversed(range(a)):
            v = v * 256 + ((i * 7 + 3) & 0xFF)
        return v & 0xFF
    if name == "field_set":
        # writes 0x332211 little-endian, answers v emptied by
        # width bytes: (0x332211 >> (8*a)) & 0xFF — with a=4: 0
        return (0x332211 >> (8 * a)) & 0xFF
    raise AssertionError(f"unknown op door {name}")


def test_the_op_doors_emit_for_aarch64(emitter: Path) -> None:
    """Every operator door's unit text parses and emits aarch64
    bytes that decode word for word (llvm-mc accepts every word)."""
    gcc, mc = toolchain()
    assert gcc is not None and mc is not None
    with tempfile.TemporaryDirectory() as td:
        for name, text, _a, _b, _want in OP_DOOR_CASES:
            blob = Path(td) / "door.bin"
            emit_module(gcc, emitter, text, blob)
            lines = mc_disassemble(mc, blob)
            inst_count = blob.read_bytes().__len__() // 4
            decoded = sum(1 for line in lines if ":" in line and "\t" in line)
            assert decoded >= inst_count, (
                f"op door {name}: only {decoded} of {inst_count} decode"
            )


@pytest.mark.skipif(not qemu_available(), reason="qemu-aarch64 is not installed")
def test_the_op_doors_run_under_qemu(exec_driver: Path) -> None:
    """The operator doors' binaries execute: each door's body,
    emitted for aarch64, answers its law under qemu. The field
    doors ride the data page (arg0 = its address, the pattern the
    byte-load proof uses); field_set writes then answers the
    divided-down word."""
    with tempfile.TemporaryDirectory() as td:
        for name, text, a, b, _want in OP_DOOR_CASES:
            src = Path(td) / "door.c"
            src.write_text(text)
            elf = Path(td) / "door.elf"
            data_addr = 0x405000  # the driver's data page (R+W)
            if name == "field_get":
                args = [str(data_addr), str(a)]
            elif name == "field_set":
                # the word 0x332211 into the width a bytes
                args = [str(data_addr), str(a), "0x332211"]
            else:
                args = [str(a), str(b)]
            done = subprocess.run(
                [str(exec_driver), str(src), str(elf), *args],
                capture_output=True,
                text=True,
                check=False,
            )
            assert done.returncode == 0, f"the driver failed on {name}:\n{done.stderr}"
            got = run_guest(elf)
            want = op_case_answer(name, a, b)
            assert got == (want & 0xFF), f"op door {name}: got {got}, want {want & 0xFF}"
