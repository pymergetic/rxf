"""How many seeds the random tests of the object model run.

The default is quick. A night run asks for more: `RXF_SEEDS=300 pytest tests/test_rxf_*.py -n 88` runs every random
test with at least that many seeds (the seeds of the C fuzzer have their own variable, `RXF_FUZZ_SEEDS`).
"""

from __future__ import annotations

import os


def seeds(default: int) -> range:
    """The seeds of one random test: `default`, or the number that `RXF_SEEDS` asks for when that is more."""
    return range(max(default, int(os.environ.get("RXF_SEEDS", "0"))))
