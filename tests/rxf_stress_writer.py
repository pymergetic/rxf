"""A writer process for the stress test: it works on a band in shared memory next to other writers.

Run by tests/test_rxf_structure.py as `python rxf_stress_writer.py PATH NAME ROUNDS SEED`. It makes a module of its own
under the image, and then, round after round, makes children in it, hangs one under another, and releases them all.
A door that says `busy` is tried again (that is what the door means). At the end the module holds two children, and
the process prints `done` and how often it was told busy.
"""

from __future__ import annotations

import random
import sys
import time
from collections.abc import Callable
from typing import TypeVar

import build_ext

build_ext.build()

from pymergetic.rxf import Arena, BusyError, ids, shared

T = TypeVar("T")


def main(path: str, name: str, rounds: int, seed: int) -> int:
    rng = random.Random(seed)
    while True:  # the check of a band that others write waits for a quiet moment, and says busy when it gets none
        try:
            mapped = shared.attach(path, writable=True)
            break
        except BusyError:
            time.sleep(rng.random() * 0.002)
    arena: Arena = mapped.arena
    busy = 0

    def retry(door: Callable[[], T]) -> T:
        nonlocal busy
        while True:
            try:
                return door()
            except BusyError:
                busy += 1
                time.sleep(rng.random() * 0.0004)

    def make(parent: int, child: str) -> int:
        return retry(
            lambda: arena.make(parent=parent, type=ids.MODULE, name=child, hold=True)
        )

    home = make(ids.IMAGE, name)
    for round_ in range(rounds):
        made = [make(home, f"{name}_{round_}_{i}") for i in range(rng.randrange(2, 6))]
        outer, inner = made[0], made[1]
        retry(lambda o=outer, i=inner: arena.move(i, o))  # a module under a module
        retry(lambda i=inner: arena.release(i))
        for id_ in made:
            if id_ != inner:
                retry(lambda id_=id_: arena.release(id_))
        time.sleep(rng.random() * 0.0003)
    make(home, f"{name}_keep_0")
    make(home, f"{name}_keep_1")
    print("done", busy, flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])))
