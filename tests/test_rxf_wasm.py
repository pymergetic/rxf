"""The wasm32 cross-emit: the compiler's second arch.

Round 5 (docs/specs/architecture/code.md — Compiler): the Binary
for wasm32 is a WASM MODULE — the PIC law by construction (no
absolute address, the linear memory base is the runtime's). The
proof: the door-body shapes compile to real modules and node
executes them — the sum loop, the if/else, the comparisons.
"""

from __future__ import annotations

import json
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

UNITS = [
    SRC / "intrinsic" / "compiler" / "lex.c",
    SRC / "intrinsic" / "compiler" / "parse.c",
    SRC / "intrinsic" / "compiler" / "emit.c",
    # S6: emit.c's name resolution reads through the core doors
    SRC / "intrinsic" / "core" / "bytes_get.c",
]


def run_wasm(text: str, args: list[int]) -> list[int]:
    """Emit the text as a wasm module, run it under node, answer the results."""
    raise NotImplementedError("the runner builds one module; see the test")


@pytest.mark.skipif(shutil.which("node") is None, reason="node is not installed")
def test_the_wasm32_seat() -> None:
    """The door-body shapes on wasm32: emit, run under node."""
    gcc = shutil.which("gcc")
    node = shutil.which("node")
    assert gcc is not None, "gcc is not installed"
    assert node is not None, "node is not installed"
    with tempfile.TemporaryDirectory() as build_dir:
        binary = Path(build_dir) / "wasm_emit"
        cmd = [
            gcc,
            *C11_FLAGS,
            f"-I{ROOT / 'src'}",
            str(HERE / "rxf_c" / "wasm_emit.c"),
            *map(str, UNITS),
            "-o",
            str(binary),
        ]
        done = subprocess.run(cmd, capture_output=True, text=True, check=False)
        assert done.returncode == 0, (
            f"{' '.join(cmd)} failed:\n{done.stdout}\n{done.stderr}"
        )

        module = Path(build_dir) / "mod.wasm"
        done = subprocess.run(
            [str(binary), str(module)], capture_output=True, text=True, check=False
        )
        assert done.returncode == 0, f"the emit failed:\n{done.stdout}\n{done.stderr}"

        # run under node: the module's export f
        js = (
            "const b = require('fs').readFileSync(process.argv[1]);"
            "WebAssembly.instantiate(b).then(r => {"
            "const f = r.instance.exports.f;"
            "console.log(JSON.stringify(["
            "f(10n,1n).toString(), f(10n,2n).toString(), f(0n,1n).toString()]"
            "));process.exit(0);}).catch(e => {console.error(e.message);process.exit(1);});"
        )
        done = subprocess.run(
            [node, "-e", js, str(module)],
            capture_output=True,
            text=True,
            timeout=10,
            check=False,
        )
        assert done.returncode == 0, f"node failed:\n{done.stdout}\n{done.stderr}"
        answers = json.loads(done.stdout.strip())
        # pick(10,1): 0+1+2+3 +100 +5+6+7+8+9 = 241; +1*2 = 243
        # pick(10,2): 0+2+100+6+8 = 116; +2*2 = 120
        # pick(0,1): 0; +2 = 2
        assert answers == ["143", "120", "2"], answers


@pytest.mark.skipif(shutil.which("node") is None, reason="node is not installed")
def test_the_wasm_expression_shapes() -> None:
    """Every expression op of the subset compiles to wasm and answers."""
    gcc = shutil.which("gcc")
    node = shutil.which("node")
    assert gcc is not None, "gcc is not installed"
    assert node is not None, "node is not installed"
    cases = [
        ("uint64_t f(uint64_t a, uint64_t b) { return a + b; }", 7, 5, 12),
        ("uint64_t f(uint64_t a, uint64_t b) { return a - b; }", 9, 4, 5),
        ("uint64_t f(uint64_t a, uint64_t b) { return a * b; }", 6, 7, 42),
        ("uint64_t f(uint64_t a, uint64_t b) { return a / b; }", 47, 5, 9),
        ("uint64_t f(uint64_t a, uint64_t b) { return a % b; }", 47, 5, 2),
        ("uint64_t f(uint64_t a, uint64_t b) { return a < b; }", 3, 8, 1),
        ("uint64_t f(uint64_t a, uint64_t b) { return a > b; }", 3, 8, 0),
        ("uint64_t f(uint64_t a, uint64_t b) { return a <= b; }", 8, 8, 1),
        ("uint64_t f(uint64_t a, uint64_t b) { return a >= b; }", 8, 8, 1),
        ("uint64_t f(uint64_t a, uint64_t b) { return a == b; }", 4, 4, 1),
        ("uint64_t f(uint64_t a, uint64_t b) { return a != b; }", 4, 5, 1),
        ("uint64_t f(uint64_t a) { return -a; }", 5, 0, (1 << 64) - 5),
    ]
    with tempfile.TemporaryDirectory() as build_dir:
        # a tiny emitter driver: argv[2]=text file, argv[3]=out module
        driver = Path(build_dir) / "driver.c"
        driver.write_text(
            '#include "pymergetic/rxf/intrinsic/compiler/__init__.h"\n'
            '#include "pymergetic/rxf/intrinsic/compiler/emit.h"\n'
            '#include "pymergetic/rxf/intrinsic/compiler/parse.h"\n'
            "#include <stdio.h>\n"
            "#include <stdlib.h>\n"
            "#include <string.h>\n"
            "int main(int argc, char **argv) {\n"
            "  if (argc < 3) return 2;\n"
            '  FILE *t = fopen(argv[1], "rb");\n'
            "  static char text[4096];\n"
            "  size_t n = fread(text, 1, sizeof(text)-1, t);\n"
            "  text[n] = 0; fclose(t);\n"
            "  pymergetic_rxf_intrinsic_compiler_function_t fn;\n"
            "  if (pymergetic_rxf_intrinsic_compiler_parse((const uint8_t*)text, n, &fn) != 0) return 1;\n"
            "  pymergetic_rxf_intrinsic_compiler_emitted_t em;\n"
            "  if (pymergetic_rxf_intrinsic_compiler_emit(PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_WASM32, &fn, 0, 0, 0, 0, 0, &em) != 0) return 1;\n"
            '  FILE *o = fopen(argv[2], "wb");\n'
            "  fwrite(em.code, 1, em.code_len, o);\n"
            "  fclose(o);\n"
            "  return 0;\n"
            "}\n"
        )
        binary = Path(build_dir) / "driver"
        cmd = [
            gcc,
            *C11_FLAGS,
            f"-I{ROOT / 'src'}",
            str(driver),
            *map(str, UNITS),
            "-o",
            str(binary),
        ]
        done = subprocess.run(cmd, capture_output=True, text=True, check=False)
        assert done.returncode == 0, f"driver build failed:\n{done.stderr}"

        for text, a, b, want in cases:
            tf = Path(build_dir) / "case.c"
            tf.write_text(text)
            mod = Path(build_dir) / "case.wasm"
            done = subprocess.run(
                [str(binary), str(tf), str(mod)],
                capture_output=True,
                text=True,
                check=False,
            )
            assert done.returncode == 0, f"emit failed for {text!r}"
            js = (
                "const b = require('fs').readFileSync(process.argv[1]);"
                "WebAssembly.instantiate(b).then(r => {"
                f"console.log(r.instance.exports.f({a}n,{b}n).toString());"
                "process.exit(0);}).catch(e => {console.error(e.message);process.exit(1);});"
            )
            done = subprocess.run(
                [node, "-e", js, str(mod)],
                capture_output=True,
                text=True,
                timeout=10,
                check=False,
            )
            assert done.returncode == 0, f"node failed for {text!r}:\n{done.stderr}"
            got = int(done.stdout.strip()) % (1 << 64)
            want_mod = want % (1 << 64)
            assert got == want_mod, f"{text!r}: got {got}, want {want_mod}"


def test_the_wasm_refusals() -> None:
    """A calling unit on wasm32 is refused (the import round is later);
    aarch64 answers bytes (round 6 cross-emits) and refuses a call
    without a bridge like every seat."""
    from pymergetic.rxf.intrinsic.compiler import arch_aarch64, arch_wasm32, emit

    # a calling unit
    assert emit(b"uint64_t f(uint64_t a) { return g(a); }", arch_wasm32) is None
    assert emit(b"uint64_t f(uint64_t a) { return g(a); }", arch_aarch64) is None
    # the shapes answer bytes
    assert emit(b"uint64_t f(uint64_t a) { return a; }", arch_aarch64) is not None


# ---- the operator doors (round H1, W2): the op cluster's 16 ----
# doors through the wasm32 cross-emit — the same texts the C
# seat's DOORS table holds, the H1 aarch64 twin's matrix. The
# field doors joined the wasm32 floor in W2: the module grew its
# MEMORY section (one memory, min 1 page), the pointer parameter
# lowers to an i32 offset into linear memory, at[i] is
# i32.load8_u/i32.store8, and the driver seeds and reads the
# memory through the "mem" export — the aarch64 data-page
# pattern's wasm twin.

WASM_OP_CASES = [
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
    ("word_neg", "uint64_t f(uint64_t a) { return 0 - a; }", 5, 0, (1 << 64) - 5),
    (
        "field_get",
        (
            "uint64_t f(uint64_t at, uint64_t width) { uint64_t v = 0; uint64_t i = width;"
            " while (i > 0) { i = i - 1; v = v * 256 + at[i]; } return v; }"
        ),
        4,
        0,
        0,  # patched below: the pattern bytes 0..3 little-endian
    ),
    (
        "field_set",
        (
            "uint64_t f(uint64_t at, uint64_t width, uint64_t v) { uint64_t i = 0;"
            " while (i < width) { at[i] = v % 256; v = v / 256; i = i + 1; } return v; }"
        ),
        4,
        0,
        0,  # patched below: v divided down by width bytes
    ),
    ("value_copy", "uint64_t f(uint64_t v) { return v; }", 42, 0, 42),
]


def op_case_answer(name: str, a: int, b: int) -> int:
    """The semantic answer of an op door case, computed the way the
    door's own C law spells it (the python seat's own arithmetic —
    the same law the aarch64 twin's op_case_answer holds)."""
    if name == "field_get":
        # the data page pattern: byte i = (i*7 + 3) & 0xFF — the
        # width a bytes little-endian
        v = 0
        for i in reversed(range(a)):
            v = v * 256 + ((i * 7 + 3) & 0xFF)
        return v
    if name == "field_set":
        # writes 0x332211 little-endian into width a bytes, answers
        # v emptied by them: (0x332211 >> (8*a))
        return 0x332211 >> (8 * a)
    raise AssertionError(f"unknown memory door {name}")


@pytest.mark.skipif(shutil.which("node") is None, reason="node is not installed")
def test_the_wasm_op_doors() -> None:
    """All 16 operator doors compile to wasm modules and node
    executes them — the same texts the C seat's DOORS table
    holds, the same answers the aarch64 twin proves. The field
    doors ride the module's linear memory: the driver seeds the
    pattern bytes through the "mem" export before the call and
    reads them back after (the aarch64 data page's twin)."""
    gcc = shutil.which("gcc")
    node = shutil.which("node")
    assert gcc is not None, "gcc is not installed"
    assert node is not None, "node is not installed"
    with tempfile.TemporaryDirectory() as build_dir:
        driver = Path(build_dir) / "driver.c"
        driver.write_text(
            '#include "pymergetic/rxf/intrinsic/compiler/__init__.h"\n'
            '#include "pymergetic/rxf/intrinsic/compiler/emit.h"\n'
            '#include "pymergetic/rxf/intrinsic/compiler/parse.h"\n'
            "#include <stdio.h>\n"
            "#include <stdlib.h>\n"
            "#include <string.h>\n"
            "int main(int argc, char **argv) {\n"
            "  if (argc < 3) return 2;\n"
            '  FILE *t = fopen(argv[1], "rb");\n'
            "  static char text[4096];\n"
            "  size_t n = fread(text, 1, sizeof(text)-1, t);\n"
            "  text[n] = 0; fclose(t);\n"
            "  pymergetic_rxf_intrinsic_compiler_function_t fn;\n"
            "  if (pymergetic_rxf_intrinsic_compiler_parse((const uint8_t*)text, n, &fn) != 0) return 1;\n"
            "  pymergetic_rxf_intrinsic_compiler_emitted_t em;\n"
            "  if (pymergetic_rxf_intrinsic_compiler_emit(PYMERGETIC_RXF_INTRINSIC_COMPILER_EMIT_TARGET_WASM32, &fn, 0, 0, 0, 0, 0, &em) != 0) return 1;\n"
            '  FILE *o = fopen(argv[2], "wb");\n'
            "  fwrite(em.code, 1, em.code_len, o);\n"
            "  fclose(o);\n"
            "  return 0;\n"
            "}\n"
        )
        binary = Path(build_dir) / "driver"
        cmd = [
            gcc,
            *C11_FLAGS,
            f"-I{ROOT / 'src'}",
            str(driver),
            *map(str, UNITS),
            "-o",
            str(binary),
        ]
        done = subprocess.run(cmd, capture_output=True, text=True, check=False)
        assert done.returncode == 0, f"driver build failed:\n{done.stderr}"

        for name, text, a, b, want in WASM_OP_CASES:
            tf = Path(build_dir) / "door.c"
            tf.write_text(text)
            mod = Path(build_dir) / "door.wasm"
            done = subprocess.run(
                [str(binary), str(tf), str(mod)],
                capture_output=True,
                text=True,
                check=False,
            )
            assert done.returncode == 0, f"emit failed for op door {name}"
            if name == "field_get":
                # at = 0 (the memory base), width = a
                args = f"0n, {a}n"
                expected = op_case_answer(name, a, b)
            elif name == "field_set":
                # at = 0, width = a, the word 0x332211
                args = f"0n, {a}n, 0x332211n"
                expected = op_case_answer(name, a, b)
            else:
                args = f"{a}n, {b}n"
                expected = want
            # the node driver: seed the pattern bytes when the door
            # touches memory (the "mem" export), run the export, read
            # the bytes back for field_set's write proof
            seed = (
                "const pat = new Uint8Array(r.instance.exports.mem.buffer);"
                "for (let k = 0; k < 32; ++k) pat[k] = (k*7 + 3) & 0xff;"
                if name in ("field_get", "field_set")
                else ""
            )
            readback = (
                "+ '|' + Array.from(new Uint8Array(r.instance.exports.mem.buffer)"
                ".slice(0, 8)).map(x => x.toString(16)).join(',')"
                if name in ("field_get", "field_set")
                else ""
            )
            js = (
                "const b = require('fs').readFileSync(process.argv[1]);"
                "WebAssembly.instantiate(b).then(r => {"
                f"{seed}"
                f"console.log(r.instance.exports.f({args}).toString(){readback});"
                "process.exit(0);}).catch(e => {console.error(e.message);process.exit(1);});"
            )
            done = subprocess.run(
                [node, "-e", js, str(mod)],
                capture_output=True,
                text=True,
                timeout=10,
                check=False,
            )
            assert done.returncode == 0, (
                f"node failed for op door {name}:\n{done.stderr}"
            )
            answer = done.stdout.strip()
            if name in ("field_get", "field_set"):
                got_s, wrote_s = answer.split("|", 1)
                wrote = [int(x, 16) for x in wrote_s.split(",")]
                if name == "field_set":
                    # the write proof: the bytes hold the little-endian word
                    assert wrote[:4] == [0x11, 0x22, 0x33, 0x00], (
                        f"field_set wrote {wrote}"
                    )
                else:
                    # the load proof: the pattern bytes stand untouched
                    pat = [(k * 7 + 3) & 0xFF for k in range(8)]
                    assert wrote == pat, f"field_get left {wrote}"
            else:
                got_s = answer
            got = int(got_s) % (1 << 64)
            want_mod = expected % (1 << 64)
            assert got == want_mod, f"op door {name}: got {got}, want {want_mod}"


def test_the_wasm_memory_section() -> None:
    """The module grows a memory section (W2): one memory, min 1
    page, exported as "mem" — the bytes the field doors address."""
    from pymergetic.rxf.intrinsic.compiler import arch_wasm32, emit

    module = emit(b"uint64_t f(uint64_t a) { return a; }", arch_wasm32)
    assert module is not None, "the value shape still emits"
    assert module[:8] == b"\x00asm\x01\x00\x00\x00", "the module magic"
    # the memory section: id 5 between the function (3) and export (7)
    sections = {}
    at = 8
    while at < len(module):
        section_id = module[at]
        size = 0
        shift = 0
        idx = at + 1
        for _ in range(5):
            byte = module[idx]
            idx += 1
            size |= (byte & 0x7F) << shift
            shift += 7
            if byte & 0x80 == 0:
                break
        sections[section_id] = module[idx : idx + size]
        at = idx + size
    assert 5 in sections, "the memory section exists"
    # one memory: count 1, limits flag 0 (min only), min 1 page
    assert sections[5] == b"\x01\x00\x01", "one memory, min 1 page"
    # the export section holds "f" (func 0) and "mem" (memory 0)
    assert b"f\x00\x00" in sections[7], "the function export"
    assert b"mem\x02\x00" in sections[7], "the memory export"


def test_the_wasm_field_doors_run() -> None:
    """The field doors' bodies (the byte loads/stores through the
    INDEX/STORE laws) parse and EMIT wasm modules now — the
    memory section carries them, and the run proof above
    executes them under node (the aarch64 twin's pattern). The
    refusal of round 5 retired: all three cross seats hold the
    full door set."""
    from pymergetic.rxf.intrinsic.compiler import arch_wasm32, emit, parse

    field_get = (
        b"uint64_t f(uint64_t at, uint64_t width) { uint64_t v = 0; uint64_t i = width;"
        b" while (i > 0) { i = i - 1; v = v * 256 + at[i]; } return v; }"
    )
    field_set = (
        b"uint64_t f(uint64_t at, uint64_t width, uint64_t v) { uint64_t i = 0;"
        b" while (i < width) { at[i] = v % 256; v = v / 256; i = i + 1; } return v; }"
    )
    for text in (field_get, field_set):
        assert parse(text) is not None, "the field door body parses"
        assert emit(text, arch_wasm32) is not None, (
            "the memory section carries the door"
        )
