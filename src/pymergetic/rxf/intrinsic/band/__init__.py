"""The band reader & writer: open, walk, write, save.

Stage 2 carried the reader half (open, walk); Stage 3
(docs/specs/architecture/plan.md — Build order) adds the writer:
write (lay a run of made objects onto fresh space, the writer's
primitive) and save (rebuild the index pairs from a walk, freeze
world.size — the image a restart can open).

The python face exports what the binding of this package has and
nothing else (tests/test_rxf_scheme.py holds the law).
"""

from __future__ import annotations

import pymergetic.rxf.core as _extension

_band = _extension.intrinsic.band

open = _band.open
save = _band.save
walk = _band.walk
write = _band.write

__all__ = [
    "open",
    "save",
    "walk",
    "write",
]
