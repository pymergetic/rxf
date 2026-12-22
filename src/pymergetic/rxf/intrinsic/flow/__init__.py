"""The composed-function runner: value, compose, step, run.

Round 11 (docs/specs/architecture/flow.md): everything above the
floor is composition — a composed function's body is call steps
in the payload of its Impl. This package carries the doors:

- value: box a u64 as an object (a variable IS an object)
- compose: lay a Face + Impl whose payload is a step stream
- step: execute one step, answer the next pc (the proof door)
- run: the runner loop — one intrinsic, the steps are stackless

The python face exports what the binding of this package has and
nothing else (tests/test_rxf_scheme.py holds the law).
"""

from __future__ import annotations

import pymergetic.rxf.core as _extension

_flow = _extension.intrinsic.flow

compose_make = _flow.compose_make
run = _flow.run
step = _flow.step
value_make = _flow.value_make
lower = _flow.lower

__all__ = [
    "compose_make",
    "lower",
    "run",
    "step",
    "value_make",
]
