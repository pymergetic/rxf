"""A second process that reads an arena in shared memory: it maps the file, attaches read-only, and lists it.

Run by tests/test_rxf_shared.py as `python rxf_shared_reader.py PATH`. It prints the world line and one line per
object, the same lines as `tests/rxf_c/shm_tool.c peek`, so that two languages can be held to one another.
"""

from __future__ import annotations

import sys

import build_ext

build_ext.build()

from pymergetic.rxf import shared


def main(path: str) -> int:
    seen = shared.attach(path)
    arena = seen.arena
    print("world", arena.frontier, arena.mint, arena.hole_count)
    for view in arena.objects():
        if view.id is None:
            continue
        name = (view.name or b"").decode()
        print(view.id, view.at, view.size, view.type or 0, name)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))
