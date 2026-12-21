"""pymergetic.rxf: the floor of the new architecture.

Design docs: ``docs/specs/architecture/`` — the seed tree, the code
story, the intrinsics list, the plan. This package is the band world:
types, the intrinsics floor, arch, tools.

Modules:
    types       the type faces — layout, no code (object.h, run.h)
    intrinsic   the floor: core/index/band/alloc/edition/compiler/
                bootstrap/compress/run (one leaf per function)
    arch        the architecture objects (named leaves)
    tools       host utilities (reader, writer) — off-band

The core doors (Stage 1) live in ``pymergetic.rxf.intrinsic.core``:
measure, word_get, word_set, len_get, bytes_get, bytes_set — the
object vocabulary, proved on C11, C++20, nanobind and python.

Build order and file law: ``docs/specs/architecture/plan.md``.
"""

from __future__ import annotations

__all__ = []
