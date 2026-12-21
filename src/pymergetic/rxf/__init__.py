"""pymergetic.rxf: the floor of the new architecture.

Design docs: ``docs/specs/architecture/`` — the seed tree, the code
story, the intrinsics list, the plan. This package is the band world:
types, the intrinsics floor, arch, tools.

``pymergetic.rxf._old`` holds the pre-caps implementation (arena,
object, ids, bootstrap, schema) until the new reader/writer passes the
tests; nothing here imports it.

Modules:
    types       the type faces — layout, no code
    intrinsic   the floor: core/index/band/alloc/edition/compiler/
                bootstrap/compress/run (one leaf per function)
    arch        the architecture objects (named leaves)
    tools       host utilities (reader, writer) — off-band

Build order and file law: ``docs/specs/architecture/plan.md``.
"""

from __future__ import annotations

__all__ = []
