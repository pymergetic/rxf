"""pymergetic.rxf.selfhost — the translator that translates the
translator (round 18, the ladder's docs/19 rung).

The rxf language's read and print doors stop being floor
intrinsics written in C and become composed programs ON the
band: ``lower.rx`` and ``print.rx`` — the translator's own
logic in the rxf language, lowered onto the band by the FLOOR C
door the first time (the last external use, language.md's
ladder), then re-lowered by THEMSELVES from then on.

The sources are the ``.rx`` files beside this face (the
file-is-the-path law): ``pymergetic.rxf.selfhost.lower`` and
``pymergetic.rxf.selfhost.print`` are the band modules the
texts lower under. This python-only module folder follows the
``docs`` precedent (module-layout.md): no C name, no binding —
the faces live on the band, lowered at test time.

THE HONEST CUT (language.md's cut law): the .rx translator
lowers the SUBSET it needs to prove itself — one-line
docstrings, ``##`` notes, the scalar import, consts, one
struct, defs with typed params, local decls, field paths,
if/else chains, refuse and return. The C door lowers
everything else until the next rung: "the C door lowers what
the .rx door cannot — the ladder names the next rung".
"""

from __future__ import annotations

__all__ = []
