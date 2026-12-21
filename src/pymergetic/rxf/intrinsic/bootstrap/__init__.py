"""The seat & band build: seat, setup, pack, unpack.

Stage 4 (docs/specs/architecture/plan.md — Build order): the
bootstrap chain on a machine with nothing — loader bytes →
unpack → setup → init → the band lives
(docs/specs/architecture/intrinsics.md — Bootstrap & band
build). This package carries pack (lay a band behind seat bytes:
the image ships as [seat][band]), unpack (the scan that finds
the band inside loader bytes) and setup (world.offset, the index
pairs, freeze; the self-build half compiles the floor's
sources — setup_arch). The `seat` stub itself is a
Firmware face: its source ships as a band object
(`pymergetic.rxf.intrinsic.bootstrap.seat`), the few hundred
machine bytes in front are what the hardware executes first.

The python face exports what the binding of this package has and
nothing else (tests/test_rxf_scheme.py holds the law).
"""

from __future__ import annotations

import pymergetic.rxf.core as _extension

_bootstrap = _extension.intrinsic.bootstrap

pack = _bootstrap.pack
pack_seated = _bootstrap.pack_seated
setup = _bootstrap.setup
setup_arch = _bootstrap.setup_arch
unpack = _bootstrap.unpack

__all__ = [
    "pack",
    "pack_seated",
    "setup",
    "setup_arch",
    "unpack",
]
