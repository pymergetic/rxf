"""Build the sample band file the viewer opens — the honest way.

The report names the exact command:

    python tools/viewer/build_sample.py <out.band>
    python tools/viewer/serve.py <out.band>

The builder reuses the seed path the suite already proves
(``tests/test_rxf_seed_band.py``): the docs' tree
(docs/specs/architecture/seed.md — 365 objects), laid with the
python seat's writer face (``pymergetic.rxf.intrinsic.band``),
saved (the index pairs follow the walk), written to the path the
owner names. Off-band, reader-only: nothing here touches ``src/``.
"""

from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))

from pymergetic.rxf.intrinsic.band import save as band_save
from tests.test_rxf_seed_band import build_seed


def main(argv: list[str] | None = None) -> int:
    args = sys.argv[1:] if argv is None else argv
    if len(args) != 1:
        print("usage: python tools/viewer/build_sample.py <out.band>", file=sys.stderr)
        return 2
    out = Path(args[0])
    band, _offsets = build_seed()
    bb = bytearray(band)
    assert band_save(bb, len(bb)) is True, "the save freezes the seed"
    out.write_bytes(bb)
    print(f"the sample band: {out} ({len(bb)} bytes, 365 objects)", file=sys.stderr)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
