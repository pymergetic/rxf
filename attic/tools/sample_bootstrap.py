"""The sample: an empty arena, then the objects fill it.

An arena is plain space. The root is placed at its byte 0, and everything else
is made with `make`: this sample shows the empty arena, and then the start
(`pymergetic.rxf.fill`) as a tree.

Run it from the package root:   .venv/bin/python tools/sample_bootstrap.py
"""

from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))

from pymergetic.rxf import Arena, ObjectError, analyst, fill, ids  # noqa: E402


def tree(arena: Arena, holder: int, depth: int, lines: list[str]) -> None:
    """The children of a holder, indented by their depth."""
    for child in arena.children(holder):
        obj = arena.object(child)
        assert obj is not None
        name = obj["name"].decode("utf-8", errors="replace")
        lines.append(f"{child:>4}  {'  ' * depth}{name}")
        if "hold_head" in obj["words"]:
            tree(arena, child, depth + 1, lines)


def main() -> int:
    arena = Arena(1 << 20)
    print(f"empty arena: {arena.capacity()} bytes, nothing in it")
    try:
        arena.frontier()
    except ObjectError as error:
        print(f"  no root yet, so no world: {error}")

    # the fill places the root first, then the modules and the types, then the image
    fill(arena)
    print(f"filled: frontier {arena.frontier()}, the next id is {arena.mint()}")
    print()
    lines: list[str] = ["   0  (root)"]
    tree(arena, ids.ROOT, 1, lines)
    print("\n".join(lines))

    problems = analyst.check(arena)
    print()
    print("\n".join(problems) if problems else "all laws hold")
    return 1 if problems else 0


if __name__ == "__main__":
    raise SystemExit(main())
