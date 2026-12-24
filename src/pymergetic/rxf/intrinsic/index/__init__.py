"""The id & index machinery: next, build, chain, lookup, drop, the pool doors.

Stage 3 (docs/specs/architecture/plan.md — Build order) carries
lookup (the id→offset fast door), next/mint (the id frontier,
``band.world.mint``) and build (collect the pairs of the band as
it stands — what save writes into the tables). drop (a table that
no longer pays) is Stage 6. Round P2A joins the PLACEHOLDER MINT
(id-index.md — *The placeholder mint*): mint_pool (the draw from
a register's series), fill (the batch lay behind the temp
frontier), take (the consume path — the relocation). Round CH
joins the TRUTH CHAIN (the owner's law): chain (the walk of
identity.md with NO tables — the ultra-compact reader, the
lookup's miss fallback, and the repair's probe).

The python face exports what the binding of this package has and
nothing else (tests/test_rxf_scheme.py holds the law).
"""

from __future__ import annotations

import pymergetic.rxf.core as _extension

_index = _extension.intrinsic.index

build = _index.build
chain_lookup = _index.chain_lookup
chain_verify = _index.chain_verify
fill = _index.fill
lookup = _index.lookup
mint = _index.mint
mint_pool = _index.mint_pool
next = _index.next
take = _index.take

__all__ = [
    "build",
    "chain_lookup",
    "chain_verify",
    "fill",
    "lookup",
    "mint",
    "mint_pool",
    "next",
    "take",
]
