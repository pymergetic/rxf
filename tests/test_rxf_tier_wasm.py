"""The tier's wasm32 body under node: the execution proof of the
third arch (round W3 — the trilogy closed).

Two stages, the wasm seat's own law (tests/test_rxf_wasm.py's
node runner, the aarch64 twin's band law):

1. THE DRIVER: tests/rxf_c/tier_wasm.c builds the pow256 fold's
   band (the aarch64 twin's own shape, the third arch object 42
   "wasm32" joined), lays the op doors' bodies as wasm modules
   (emit.c's wasm32 arm — the same four the fold calls: word.sub,
   word.mul, word.gt, value.copy), forces the heat past the
   threshold and fires the PROMOTION DRIVER for the wasm32 arch
   (flow.promote — S6: the door resolves the id 42 to its
   object's NAME), then writes the proof's files: mod.wasm (the
   Binary's payload — the module the tier emit laid), band.bin
   (the band bytes, the parameter bound), door_<slot>.wasm.
2. THE EXECUTION: node instantiates the door modules first, then
   the promoted module with them as its import object, seeds the
   band bytes into the module's "mem" export at offset 0 and
   calls the export f with the five entry words (band_off 0,
   band_len, the ORIGIN Impl's offset — the Binary's code.
   edition.bind names it, the same law run.c's native_enter
   spells — arch 42, ctx 0). The answer must equal pow256(i) —
   the stream's own answer, byte-identically to the interpreter.

THE SEAT'S BIND LAW: the module's imports carry the CALL sites'
uniform arity (the stream's truth); the door modules' exports
carry the door bodies' own arity. The seat adapts — the
aarch64 guest bridge's own law: the host answers the door's law,
the extra argv words ride past.

The module's own law is proven on the way: the promote LAYS it
(the magic, the sections, the export "f"), the interpreter's
answer is proven by tests/test_rxf_tier.py's stream rollbacks,
and this file proves the module EXECUTES and answers.
"""

from __future__ import annotations

import shutil
import subprocess
import tempfile
from collections.abc import Iterator
from pathlib import Path

import pytest

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
SRC = ROOT / "src" / "pymergetic" / "rxf"

C11_FLAGS = ["-std=c11", "-Wall", "-Wextra", "-Werror", "-Wconversion", "-Wshadow", "-Wpedantic"]

UNITS = [
    SRC / "intrinsic" / "flow" / "lower.c",
    SRC / "intrinsic" / "flow" / "value.c",
    SRC / "intrinsic" / "flow" / "compose.c",
    SRC / "intrinsic" / "flow" / "step.c",
    SRC / "intrinsic" / "flow" / "run.c",
    SRC / "intrinsic" / "flow" / "print.c",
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
]

# the node driver: the seat's bind law spelled in JS (the file
# above documents it; the driver is the test's own harness)
JS_DRIVER = r"""
const fs = require("fs");

async function go() {
  const dir = process.argv[2];
  const implOff = BigInt(process.argv[3]);
  const band = fs.readFileSync(`${dir}/band.bin`);
  const modBytes = fs.readFileSync(`${dir}/mod.wasm`);
  /* the seat's bind law: the imports carry the call sites'
   * uniform arity; the door exports carry the door bodies'
   * own arity — the seat adapts (the aarch64 bridge's law) */
  const doors = {};
  const arities = { 1: 2, 2: 2, 6: 2, 15: 1 };
  for (const s of [1, 2, 6, 15]) {
    const b = fs.readFileSync(`${dir}/door_${s}.wasm`);
    const d = await WebAssembly.instantiate(b);
    const f = d.instance.exports.f;
    if (arities[s] === 1) {
      doors[`s${s}`] = (a) => f(a);
    } else {
      doors[`s${s}`] = (a, b2, c) => f(a, b2);
    }
  }
  const m = await WebAssembly.instantiate(modBytes, { doors });
  const mem = new Uint8Array(m.instance.exports.mem.buffer);
  mem.set(band, 0);
  const answer = m.instance.exports.f(0n, BigInt(band.length), implOff, 42n, 0n);
  console.log(answer.toString());
}

go().catch((e) => {
  console.error(e);
  process.exit(1);
});
"""


def node_available() -> bool:
    return shutil.which("node") is not None


@pytest.fixture(scope="module")
def driver() -> Iterator[Path]:
    """The proof driver: lower + promote + write the module files."""
    gcc = shutil.which("gcc")
    assert gcc is not None, "gcc is not installed"
    with tempfile.TemporaryDirectory() as build_dir:
        d = Path(build_dir)
        binary = d / "tier_wasm"
        cmd = [
            gcc,
            *C11_FLAGS,
            f"-I{ROOT / 'src'}",
            str(HERE / "rxf_c" / "tier_wasm.c"),
            *map(str, UNITS),
            "-o",
            str(binary),
        ]
        done = subprocess.run(cmd, capture_output=True, text=True, check=False)
        assert done.returncode == 0, f"build failed:\n{done.stderr}"
        yield binary


def build_case(driver: Path, out: Path, i: int) -> tuple[Path, int]:
    """Run the driver for one i: answers (the case dir, impl_off)."""
    done = subprocess.run(
        [str(driver), str(out), str(i)], capture_output=True, text=True, check=False
    )
    assert done.returncode == 0, f"i={i}: the driver failed:\n{done.stderr}"
    # the driver's last line: "impl_off <n> band_len <n> module <n>"
    last = done.stdout.strip().splitlines()[-1]
    impl_off = int(last.split()[1])
    return out, impl_off


def run_module(case: Path, impl_off: int) -> int:
    """Run the promoted module under node: the answer word."""
    js = Path(str(case) + ".js")
    js.write_text(JS_DRIVER)
    done = subprocess.run(
        ["node", str(js), str(case), str(impl_off)],
        capture_output=True,
        text=True,
        timeout=30,
        check=False,
    )
    assert done.returncode == 0, f"node failed:\n{done.stdout}\n{done.stderr}"
    return int(done.stdout.strip())


@pytest.mark.skipif(not node_available(), reason="node is not installed")
def test_the_promoted_module_answers_pow256(driver: Path) -> None:
    """THE EXECUTION PROOF: the emitted wasm module runs the pow256
    fold under node and answers byte-identically to the stream's
    own answer — pow256(i) mod 2^64 for every probed i (the
    interpreter's last-word law, the same answers the aarch64
    twin proves under qemu)."""
    with tempfile.TemporaryDirectory() as td:
        for i in (0, 1, 2, 3, 5, 8):
            case = Path(td) / f"pow256_{i}"
            case.mkdir()
            case, impl_off = build_case(driver, case, i)
            got = run_module(case, impl_off)
            want = (256**i) % (2**64)
            assert got == want, f"pow256({i}): got {got}, want {want}"


@pytest.mark.skipif(not node_available(), reason="node is not installed")
def test_the_module_envelope(driver: Path) -> None:
    """The promoted Binary's payload IS a wasm module: the magic,
    the sections in order, the entry export named "f" and the
    memory exported "mem" (the seat seeds the band through it),
    the imports named "s<slot>" (the door bind)."""
    with tempfile.TemporaryDirectory() as td:
        case = Path(td) / "pow256_3"
        case.mkdir()
        case, _impl_off = build_case(driver, case, 3)
        module = (case / "mod.wasm").read_bytes()
        assert module[:8] == b"\x00asm\x01\x00\x00\x00", "the module magic"
        # the sections in order
        sections = []
        at = 8
        while at < len(module):
            section_id = module[at]
            size = 0
            shift = 0
            at += 1
            for _ in range(5):
                byte = module[at]
                at += 1
                size |= (byte & 0x7F) << shift
                shift += 7
                if byte & 0x80 == 0:
                    break
            sections.append((section_id, at, size))
            at += size
        ids = [s[0] for s in sections]
        assert ids == [1, 2, 3, 5, 7, 10], f"the section order: {ids}"
        # the exports: "f" (the entry) and "mem" (the band's seat)
        export_at = next(at for sid, at, _size in sections if sid == 7)
        assert b"f\x00" in module[export_at - 1 : export_at + 64], "the function export"
        assert b"mem\x02" in module[export_at - 1 : export_at + 64], "the memory export"
        # the imports: the module names its doors "s<slot>"
        import_at = next(at for sid, at, _size in sections if sid == 2)
        import_blob = module[import_at - 1 : import_at + 64]
        assert b"doors" in import_blob, "the import module name"
        for slot in (1, 2, 6, 15):
            assert f"s{slot}".encode() in import_blob, f"the door import s{slot}"
