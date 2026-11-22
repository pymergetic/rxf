"""A second process that holds the lock of an object in shared memory until it is told to let go.

Run by tests/test_rxf_lock.py as `python rxf_lock_holder.py PATH ID`: it attaches to the band, takes the lock of the
object, prints `held`, waits for a line on its standard input, gives the lock back, and prints `released`.
"""

from __future__ import annotations

import sys

import build_ext

build_ext.build()

from pymergetic.rxf import shared


def main(path: str, id: int) -> int:
    mapped = shared.attach(path, writable=True)
    view = mapped.arena.object(id)
    if view is None or not view.try_lock():
        print("refused", flush=True)
        return 1
    print("held", flush=True)
    sys.stdin.readline()
    view.unlock()
    print("released", flush=True)
    del view
    mapped.close()
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1], int(sys.argv[2])))
