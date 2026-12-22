"""pymergetic.rxf.docs — the docs tree, band objects (round D2).

The API narratives live here as ``.rx`` chapters (``docs/api/``):
each chapter lowers through ``flow.lower`` to a MODULE OBJECT in
the band's tree — its prose the payload of a ``doc`` child, its
sections ``note`` children, its cross-references IMPORT objects
referring to the REAL door Faces (never copies — the round-1
lowering law). The apidoc tool lowers the chapters onto the seed
band and regenerates the narrative pages FROM THE OBJECTS
(``tools/apidoc``); the test ``tests/test_rxf_apidoc.py`` pins
the sync, the C seat ``tests/rxf_c/docs_chapters.c`` proves the
chapters are objects on every seat.

This package is python-only (module-layout.md): it carries the
python faces of the docs tree, the chapters ride beside them as
``.rx`` sources — the file-is-the-path law: the chapter
``open_a_band`` is ``pymergetic/rxf/docs/api/open_a_band.rx``.
"""

from __future__ import annotations

__all__ = []
