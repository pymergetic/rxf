"""The word-wise analyst: fill an arena with the objects of the start, read the
band back, and hold it to the laws of the byte band.

The laws live in `pymergetic.rxf.analyst`, the same code the tests use. This
tool is the eye on the band: the table of the objects, optionally every word
of every object, and the verdict.

Usage: python tools/band_analyst.py [--capacity N] [--words]
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "src"))

from pymergetic.rxf import Arena, analyst, fill  # noqa: E402


def main() -> int:
    parser = argparse.ArgumentParser(description="Fill an arena with the objects of the start and hold the band to its laws.")
    parser.add_argument("--capacity", type=int, default=1 << 20, help="bytes of the arena")
    parser.add_argument("--words", action="store_true", help="every object, word by word")
    args = parser.parse_args()

    arena = Arena(args.capacity)
    fill(arena)
    print("\n".join(analyst.table(arena)))
    if args.words:
        print()
        print("\n".join(analyst.dump(arena)))

    problems = analyst.check(arena)
    print()
    if problems:
        print("\n".join(problems))
        return 1
    print("ALL SOUND: the band walks end to end, every id is found, the circle and the "
          "rings close, nothing is an orphan.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
