"""The composed-function runner: value, compose, step, run, lower, print, promote.

Round 11 (docs/specs/architecture/flow.md): everything above the
floor is composition — a composed function's body is call steps
in the payload of its Impl. This package carries the doors:

- value: box a u64 as an object (a variable IS an object)
- compose: lay a Face + Impl whose payload is a step stream
- step: execute one step, answer the next pc (the proof door);
  step_cached (round D6) rides the caller's cache — the same
  answers, the id resolutions consult-first (the find_cached
  precedent, the door keeps no state)
- run: the runner loop — one intrinsic, the steps are stackless;
  the live bind (round 12) resolves composed callees through the
  band (version.face.current), the continuation chain parks the
  caller's frame, answer_for keeps the non-operator slots
- run_of: the whole-program door (round 15) — run a lowered
  function's Impl from the band: its payload is the stream, its
  alias table resolves the operator slots to the op doors'
  binaries for the arch; round T1 adds the tier recognition: an
  Impl carrying a binary pair + tier.code.word 1 runs its
  promoted native body instead
- lower: the read door of the rxf language (round 13) — text to
  band objects, the tour subset; lays the alias pairs on the
  composed Impl (round 15)
- print: the print door (round 14) — the objects back to text,
  the canonical form; the round trip lives on the objects
- promote: the tier's promotion driver (round T1) — a hot
  composed Face (code.use.count past the threshold) emits its
  stream to x86_64 bytes, lays the native edition, moves current

The python face exports what the binding of this package has and
nothing else (tests/test_rxf_scheme.py holds the law).
"""

from __future__ import annotations

import pymergetic.rxf.core as _extension

_flow = _extension.intrinsic.flow

compose_make = _flow.compose_make
print = _flow.print
promote = _flow.promote
run = _flow.run
run_of = _flow.run_of
step = _flow.step
step_cached = _flow.step_cached
StepCache = _flow.StepCache
value_make = _flow.value_make
lower = _flow.lower

__all__ = [
    "StepCache",
    "compose_make",
    "lower",
    "print",
    "promote",
    "run",
    "run_of",
    "step",
    "step_cached",
    "value_make",
]
