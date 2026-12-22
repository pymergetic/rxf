"""pymergetic.rxf.docs.api — the API narrative chapters.

Six chapters (the D2 tree): ``open_a_band``, ``walk_objects``,
``lay_objects``, ``boot_chain``, ``run_composed``,
``lower_print`` — each a module object under this one when
lowered onto a band, each carrying its prose as a doc object,
its sections as note objects and its door cross-references as
import objects referring to the real Faces. The sources are the
``.rx`` files beside this face; the apidoc tool lowers them at
build (``python -m tools.apidoc``).
"""

from __future__ import annotations

__all__ = []
