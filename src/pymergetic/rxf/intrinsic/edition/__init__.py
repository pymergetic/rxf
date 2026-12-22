"""Version & editions: make, move, release.

Stage 6 (docs/specs/architecture/plan.md — the living band):
the edition machinery a band needs once it lives. Round 14
binds the python seat: the live-bind proofs (flow.md — the
composed target resolves through version.face.current, and a
later current move changes what the next call reaches) need
the faces on every seat.

The python face exports what the binding of this package has and
nothing else (tests/test_rxf_scheme.py holds the law).
"""

from __future__ import annotations

import pymergetic.rxf.core as _extension

_edition = _extension.intrinsic.edition

make = _edition.make
move = _edition.move
release = _edition.release

__all__ = [
    "make",
    "move",
    "release",
]
