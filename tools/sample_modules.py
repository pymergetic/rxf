"""The sample: an empty arena, then the objects fill it.

The fill reads like the tree it builds: the root first (open places it),
then pymergetic at the root, then rxf at pymergetic. Every later fill is
written in our own language - this face is the machine under it.

Run it from the package root:   .venv/bin/python tools/sample_modules.py
"""

from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))

from pymergetic.rxf import Arena, identity  # noqa: E402


def main() -> int:
    # THE BAND, EMPTY: 4 KiB of words, nothing in it. The root is not
    # there yet - an empty band has no first thing.
    arena = Arena(4096)
    print(f"empty band: root = {arena.root()}  frontier = {arena.frontier()}")

    # THE ROOT OBJECT: open() places it at byte 0 - the superblock with its
    # magic ("rxf0bj!"), the loop-of-one circle, the world (base, limit,
    # frontier, mint). The root is id 0; the mint says 1: the next is 1.
    arena.open()
    print(f"root placed: id {arena.root()}  magic 0x{arena.magic():X}"
          f"  frontier {arena.frontier()}")

    # THE FIRST MODULE: `import pymergetic` - a module object built at the
    # root. The tree grows: the ring takes the newborn, the circle threads it.
    pymergetic = arena.module(arena.root(), 0, 0)
    print(f"pymergetic built: id {pymergetic}")

    # THE SECOND MODULE: `import pymergetic.rxf` - a module object built at
    # PYMERGETIC. The dotted name is the path of parents up the tree.
    rxf = arena.module(pymergetic, 0, 0)
    print(f"rxf built: id {rxf}")

    # THE ASKS: every answer read from the filled band.
    print(f"\nroot {arena.root()}: first child {arena.first_child()},"
          f" holds {arena.module_count(arena.root())} module")
    print(f"pymergetic {pymergetic}: holds {arena.module_count(pymergetic)} module")
    print(f"places: pymergetic at byte {identity.place(arena, pymergetic)},"
          f" rxf at byte {identity.place(arena, rxf)}")

    # THE LAW CHECKS: the fill must hold.
    assert arena.root() == 0, "the root is id 0 once placed"
    assert pymergetic == 1 and rxf == 2, "ids are counters: 1, 2"
    assert arena.first_child() == pymergetic, "the root's only child is pymergetic"
    assert arena.module_count(arena.root()) == 1, "the root holds ONE module"
    assert arena.module_count(pymergetic) == 1, "pymergetic holds ONE module (rxf)"
    assert identity.place(arena, pymergetic) == 160, "behind the root (its span)"
    assert identity.place(arena, rxf) == 248, "behind pymergetic (its span)"
    print("\nall laws hold: the empty band, the root, pymergetic, rxf.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
