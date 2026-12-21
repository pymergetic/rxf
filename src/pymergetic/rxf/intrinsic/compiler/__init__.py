"""The compiler: compile, lex, parse, emit.

Stage 5 (docs/specs/architecture/plan.md — Build order): the
compiler of code.md, as intrinsics — its stages are Faces so
upgrades re-point one at a time. Round 1 carries the subset of
the snippet C (a function of u64 parameters with a return
expression of + - * over parameters, numbers and parens) and
emits **real x86_64 machine code** (SysV convention, PIC bytes —
the proof executes them). aarch64 and wasm32 are the cross-emit
rounds to come.

The python face exports what the binding of this package has and
nothing else (tests/test_rxf_scheme.py holds the law).
"""

from __future__ import annotations

import pymergetic.rxf.core as _extension

_compiler = _extension.intrinsic.compiler

arch_aarch64 = _compiler.arch_aarch64
arch_wasm32 = _compiler.arch_wasm32
arch_x86_64 = _compiler.arch_x86_64
compile = _compiler.compile
emit = _compiler.emit
parse = _compiler.parse

__all__ = [
    "arch_aarch64",
    "arch_wasm32",
    "arch_x86_64",
    "compile",
    "emit",
    "parse",
]
