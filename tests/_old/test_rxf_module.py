"""The python module of the object model: its ids are the documented ones, its stub is its own.

The ids come from the C header (ids/__init__.h); the documentation lists them in
"Bootstrap objects". The stub (src/pymergetic/rxf/core/*.pyi) is generated from
the built module by nanobind's stubgen and committed, so pyright can read the
module: it must be what stubgen makes of the module as it is now.
"""

from __future__ import annotations

import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent

import build_ext

build_ext.build()

from pymergetic.rxf import ids

# "Bootstrap objects"
DOCUMENTED = {
    "ROOT": 0,
    "PYMERGETIC": 1,
    "RXF": 2,
    "TYPES": 3,
    "TYPE": 4,
    "MODULE": 5,
    "ROOT_TYPE": 6,
    "BORDER": 7,
    "UINT": 8,
    "U8": 9,
    "U16": 10,
    "U32": 11,
    "U64": 12,
    "INT": 13,
    "I8": 14,
    "I16": 15,
    "I32": 16,
    "I64": 17,
    "FLOAT": 18,
    "F32": 19,
    "F64": 20,
    "BOOL": 21,
    "BYTES": 22,
    "STRING": 23,
    "LIST": 24,
    "MAP": 25,
    "CLASS": 26,
    "FUNCTION": 27,
    "NONE": 28,
    "REF": 29,
    "STRUCT": 30,
    "METHOD": 31,
    "INTRINSIC": 32,
    "FIELD": 33,
    "IMAGE": 34,
    "CORE": 35,
    "ORIGINAL": 36,
    "CHANGED": 37,
    "STATE": 38,
    "REGISTERS": 39,
    "INDEX": 40,
    "TEMP": 41,
}


def test_the_ids_are_the_documented_ones() -> None:
    got = {name: getattr(ids, name) for name in dir(ids) if name.isupper()}
    assert got == DOCUMENTED


def test_the_stub_is_what_stubgen_makes_of_the_module(tmp_path: Path) -> None:
    done = subprocess.run(
        [
            sys.executable,
            "-m",
            "nanobind.stubgen",
            "-m",
            "pymergetic.rxf.core",
            "-r",
            "-O",
            str(tmp_path),
        ],
        capture_output=True,
        text=True,
        check=False,
    )
    assert done.returncode == 0, done.stderr
    committed = ROOT / "src" / "pymergetic" / "rxf" / "core"
    for name in ("__init__.pyi", "arena.pyi", "ids.pyi", "object.pyi"):
        made = tmp_path / "core" / name
        assert made.exists(), name
        assert (committed / name).read_text() == made.read_text(), (
            f"{name} is out of date: python -m nanobind.stubgen -m pymergetic.rxf.core -r -O src/pymergetic/rxf"
        )


def test_the_module_builds_only_when_a_source_is_newer() -> None:
    first = build_ext.build()
    assert not build_ext.is_stale()
    assert build_ext.build() == first


@pytest.mark.parametrize(
    "name", ["Arena", "Object", "ObjectError", "decode", "encode", "form_size", "words"]
)
def test_the_package_names_its_doors(name: str) -> None:
    from pymergetic import rxf

    assert name in rxf.__all__
    assert hasattr(rxf, name)
