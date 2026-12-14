"""pymergetic.rxf: byte-band object skeleton (OLD FORMAT until caps rewrite).

Live target docs: ``docs/specs/architecture/object/``. This package still
encodes hold/ring/context. Build the extension with ``tools/build_ext.py``.

Modules: ``arena``, ``object``, ``ids``, ``bootstrap``, ``schema``.
"""

from __future__ import annotations

try:
    from . import bootstrap, ids, object, schema
    from .arena import FIXED_IDS, Arena, Object
    from .object import (
        BusyError,
        ObjectError,
        StaleViewError,
        decode,
        encode,
        form_size,
        status_name,
        words,
    )
except ImportError as missing:  # pragma: no cover - extension not built
    raise ImportError(
        "pymergetic.rxf needs its extension module: python tools/build_ext.py (in packages/rxf)"
    ) from missing

__all__ = [
    "FIXED_IDS",
    "Arena",
    "BusyError",
    "Object",
    "ObjectError",
    "StaleViewError",
    "bootstrap",
    "decode",
    "encode",
    "form_size",
    "ids",
    "object",
    "schema",
    "status_name",
    "words",
]
