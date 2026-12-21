"""The id & index machinery: next, build, lookup, drop.

Stage 3 (docs/specs/architecture/plan.md — Build order) carries
lookup (the id→offset fast door), next/mint (the id frontier,
``band.world.mint``) and build (collect the pairs of the band as
it stands — what save writes into the tables). drop (a table that
no longer pays) is Stage 6.

The python face exports what the binding of this package has and
nothing else (tests/test_rxf_scheme.py holds the law).
"""

from __future__ import annotations

import pymergetic.rxf.core as _extension

_index = _extension.intrinsic.index

build = _index.build
lookup = _index.lookup
mint = _index.mint
next = _index.next

__all__ = [
    "build",
    "lookup",
    "mint",
    "next",
]
