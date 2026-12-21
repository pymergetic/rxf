"""The band reader &amp; writer: band.open, band.walk, band.write, band.save.

Stage 2 (docs/specs/architecture/plan.md — Build order) carries the
reader half: open (check the magic, the frontier, the sections;
answer the world words) and walk (step object by object, the scan
under everything). The writer half (band.write, band.save) is
Stage 3.

The python face exports what the binding of this package has and
nothing else (tests/test_rxf_scheme.py holds the law).
"""

from __future__ import annotations

import pymergetic.rxf.core as _extension

_band = _extension.intrinsic.band

open = _band.open
walk = _band.walk

__all__ = [
    "open",
    "walk",
]
