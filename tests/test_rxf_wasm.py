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
            "  if (pymergetic_rxf_intrinsic_compiler_emit(42u, &fn, 0, 0, 0, 0, 0, &em) != 0) return 1;\n"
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
