"""The snippets of the object library as flat machine code: one blob per function.

`object/__impl__.c` wraps single functions of the library. Built freestanding, each wrapper is one section
of the object file, and that section's bytes are the function: no relocation, no data, no helper left. The
tests prove that, and the native step of the arena (`pymergetic.rxf.native`) puts the bytes into a band.
Both build them the same way, so the way is here.
"""

from __future__ import annotations

import platform
import re
import shutil
import subprocess
from pathlib import Path

SRC = Path(__file__).resolve().parent.parent / "src"
SNIPPETS = SRC / "pymergetic" / "rxf" / "object" / "__impl__.c"

PREFIX = "pymergetic_rxf_object_snippet_"

FLAGS = [
    "-std=c11",
    "-ffreestanding",
    "-fno-builtin",
    "-fno-stack-protector",
    "-fno-jump-tables",
    "-fno-asynchronous-unwind-tables",
    "-fno-unwind-tables",
    "-fcf-protection=none",
    "-fno-pic",
    "-fno-plt",
    "-ffunction-sections",
    "-Wall",
    "-Wextra",
    "-Werror",
    "-Wconversion",
    "-Wshadow",
    # no vector registers: a vectorised loop brings constants in a data section
    *(["-mgeneral-regs-only"] if platform.machine() in ("x86_64", "aarch64") else []),
]

# a switch can become a table of data, and neighbouring byte operations can be merged into one
# operation with a constant from memory: both compilers are told not to
EXTRA = {
    "gcc": [
        "-fno-tree-switch-conversion",
        "-fno-tree-vectorize",
        "-fno-tree-slp-vectorize",
    ],
    "clang": ["-fno-vectorize", "-fno-slp-vectorize"],
}

CONFIGS = [
    (compiler, optimisation)
    for compiler in ("gcc", "clang")
    if shutil.which(compiler)
    for optimisation in ("-O0", "-Os", "-O2", "-O3")
]

BINUTILS = all(shutil.which(tool) for tool in ("readelf", "objcopy", "size"))

# the sections of an object file that are no code and no data of the program
IGNORED = {
    ".comment",
    ".llvm_addrsig",
    ".symtab",
    ".strtab",
    ".shstrtab",
    ".note.GNU-stack",
    ".note.gnu.property",
}


def build(compiler: str, optimisation: str, out: Path) -> Path:
    """Compile `__impl__.c` freestanding into an object file in `out`."""
    obj = out / f"snippets-{compiler}{optimisation}.o"
    done = subprocess.run(
        [
            compiler,
            *FLAGS,
            *EXTRA[compiler],
            optimisation,
            f"-I{SRC}",
            "-c",
            str(SNIPPETS),
            "-o",
            str(obj),
        ],
        capture_output=True,
        text=True,
        check=False,
    )
    if done.returncode != 0:
        raise RuntimeError(done.stderr)
    return obj


def sections(obj: Path) -> dict[str, int]:
    """Name and size of every section of the object file that holds bytes."""
    text = subprocess.run(
        ["size", "-A", str(obj)], capture_output=True, text=True, check=True
    ).stdout
    found: dict[str, int] = {}
    for line in text.splitlines():
        match = re.match(r"^(\.\S+)\s+(\d+)\s+\d+\s*$", line)
        if match and int(match.group(2)) > 0 and match.group(1) not in IGNORED:
            found[match.group(1)] = int(match.group(2))
    return found


def blob(obj: Path, function: str, out: Path) -> bytes:
    """The machine code of one snippet: its section, as flat bytes."""
    flat = out / f"{function}.bin"
    subprocess.run(
        [
            "objcopy",
            "-O",
            "binary",
            f"--only-section=.text.{PREFIX}{function}",
            str(obj),
            str(flat),
        ],
        capture_output=True,
        text=True,
        check=True,
    )
    return flat.read_bytes()


def blobs(obj: Path, out: Path) -> dict[str, bytes]:
    """Every snippet of the object file by its name (without the prefix), in the order of the sections."""
    section = f".text.{PREFIX}"
    names = [name[len(section) :] for name in sections(obj) if name.startswith(section)]
    return {name: blob(obj, name, out) for name in names}
