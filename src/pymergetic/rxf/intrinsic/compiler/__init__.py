"""The compiler: compile, lex, parse, emit.

Stage 5 (docs/specs/architecture/plan.md — Build order): the
compiler of code.md, as intrinsics — its stages are Faces so
upgrades re-point one at a time. Round 1 carries the subset of
the snippet C (a function of u64 parameters with a return
expression of + - * over parameters, numbers and parens) and
emits **real x86_64 machine code** (SysV convention, PIC bytes —
the proof executes them). aarch64 and wasm32 are the cross-emit
rounds to come.

ROUND S6 — THE EMIT READS THE NAME (code.md — Compiler: "It
resolves that id to the arch object, reads the name of that
object, and builds the Binary for that name"): the NAME is the
identity, the id a seed-build detail. The arch words stay the
seed band's own (40/41/42); the emit targets are the abstract
branches; emit_target_of_name is the ONE mapping.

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
emit_target_aarch64 = _compiler.emit_target_aarch64
emit_target_none = _compiler.emit_target_none
emit_target_of_name = _compiler.emit_target_of_name
emit_target_wasm32 = _compiler.emit_target_wasm32
emit_target_x86_64 = _compiler.emit_target_x86_64
parse = _compiler.parse

__all__ = [
    "arch_aarch64",
    "arch_wasm32",
    "arch_x86_64",
    "compile",
    "emit",
    "emit_target_aarch64",
    "emit_target_none",
    "emit_target_of_name",
    "emit_target_wasm32",
    "emit_target_x86_64",
    "parse",
]
